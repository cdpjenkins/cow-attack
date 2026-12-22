"""Compile non-interlaced RGBA8 PNG sheets into portable RGB565 runs."""
import json
from pathlib import Path
import re
import struct
import sys
import zlib


def read_png(path):
    data = path.read_bytes()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError(f'{path}: invalid PNG signature')
    offset = 8
    compressed = bytearray()
    while True:
        n, tag = struct.unpack_from('>I4s', data, offset)
        chunk = data[offset+8:offset+8+n]
        if zlib.crc32(tag + chunk) != struct.unpack_from('>I', data, offset+8+n)[0]:
            raise ValueError(f'{path}: bad checksum')
        offset += 12 + n
        if tag == b'IHDR':
            w, h = struct.unpack('>II', chunk[:8])
            if chunk[8:] != bytes([8, 6, 0, 0, 0]):
                raise ValueError(f'{path}: expected non-interlaced RGBA8')
        elif tag == b'IDAT':
            compressed.extend(chunk)
        elif tag == b'IEND':
            break
    stride = w * 4 + 1
    raw = zlib.decompress(compressed)
    if len(raw) != stride * h:
        raise ValueError(f'{path}: invalid row length')
    rows = []
    above = bytearray(stride-1)
    for start in range(0, len(raw), stride):
        mode = raw[start]
        row = bytearray(raw[start+1:start+stride])
        # Reverse PNG filtering before interpreting alpha or quantising RGB.
        for i, value in enumerate(row):
            a = row[i-4] if i >= 4 else 0
            b = above[i]
            c = above[i-4] if i >= 4 else 0
            if mode == 4:
                p = a + b - c
                predictor = min((a, b, c), key=lambda v: abs(p-v))
            elif mode <= 3:
                predictor = (0, a, b, (a+b)//2)[mode]
            else:
                raise ValueError(f'{path}: invalid PNG filter')
            row[i] = (value + predictor) & 255
        above = row
        result = []
        for r, g, b, alpha in struct.iter_unpack('4B', row):
            if alpha not in (0, 255):
                raise ValueError(f'{path}: partial alpha')
            result.append(((r >> 3) << 11 | (g >> 2) << 5 | b >> 3) if alpha else None)
        rows.append(result)
    return rows


def compile_sheet(path, spec, out):
    pixels = read_png(path)
    w, h = spec['size']
    if not (0 < w <= 255 and 0 < h <= 255):
        raise ValueError(f'{path}: invalid dimensions')
    keyed = spec.get('keyed', False)
    rows, cols = len(pixels)//h, len(pixels[0])//w
    if not (rows*h == len(pixels)
            and cols*w == len(pixels[0])):
        raise ValueError(f'{path}: invalid frame size')
    directions = spec.get('directions', list(range(rows)))
    anchors = spec.get('anchors', [spec['origin']] * rows)
    for name, clip in spec['clips'].items():
        if not re.fullmatch('[a-z][a-z0-9_]*', name):
            raise ValueError(f'Bad clip name {name}')
        first, count, ticks, loop = clip
        if not (0 <= first < first+count <= cols and 0 < ticks <= 65535
                and type(loop) is bool and directions):
            raise ValueError(f'{name}: invalid clip')
        frames, runs, colours = [], [], []
        for entry in directions:
            # Negative entries encode a mirrored row as -(index + 1).
            mirror = entry < 0
            row = -entry-1 if mirror else entry
            if row >= rows:
                raise ValueError(f'{name}: missing direction')
            for col in range(first, first+count):
                anchor = anchors[row]
                if isinstance(anchor[0], list):
                    anchor = anchor[col]
                ox, oy = spec['origin']
                ax, ay = anchor
                if not (0 <= ox < w and 0 <= oy < h and 0 <= ax < w and 0 <= ay < h):
                    raise ValueError(f'{name}: anchor outside frame')
                if mirror:
                    ox, ax = w-1-ox, w-1-ax
                ri, ci = len(runs), len(colours)
                bitmap = []
                for y in range(h):
                    line = pixels[row*h+y][col*w:(col+1)*w]
                    if mirror:
                        line.reverse()
                    if keyed:
                        bitmap.extend(line)
                        continue
                    x = 0
                    while x < w:
                        if line[x] is None:
                            x += 1
                            continue
                        start = x
                        while x < w and line[x] is not None:
                            colours.append(line[x])
                            x += 1
                        runs.append(f'{{{start},{y},{x-start}}}')
                key = 0
                if keyed:
                    used = set(bitmap)
                    while key in used:
                        key += 1
                    colours.extend(key if c is None else c for c in bitmap)
                run_ptr = 'nullptr' if keyed else f'{name}_runs+{ri}'
                frames.append(f'{{{run_ptr},{name}_pixels+{ci},{len(runs)-ri},'
                              f'{ox},{oy},{ax},{ay},{w},{h},{key}}}')
        if not keyed:
            out.append(f'inline constexpr Run {name}_runs[] = {{' + (','.join(runs) or '{}') + '};')
        out.append(f'inline constexpr uint16_t {name}_pixels[] = {{' +
                   (','.join(map(hex, colours)) or '0') + '};')
        out.append(f'inline constexpr Frame {name}_frames[] = {{' + ',\n'.join(frames) + '};')
        out.append(f'inline constexpr Clip {name} = {{{name}_frames,{len(directions)},'
                   f'{count},{ticks},{str(loop).lower()}}};')
        print(f'{name}: {len(frames)} frames, {len(runs)*3+len(colours)*2} bytes of runs + pixels')


def compile_manifest(source, target):
    out = ['#pragma once', '#include "view/sprite.hpp"', 'namespace cow::art {']
    for filename, spec in json.loads(source.read_text()).items():
        compile_sheet(source.parent / filename, spec, out)
    target.write_text('\n'.join(out + ['}', '']))


if __name__ == '__main__':
    compile_manifest(Path(sys.argv[1]), Path(sys.argv[2]))
