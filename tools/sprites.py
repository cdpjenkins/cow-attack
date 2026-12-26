"""Compile PNG sprite sheets into C++ tables for one colour depth."""
from functools import partial
import json
from pathlib import Path
import re
import struct
import sys
import zlib

TILES = 'tiles.png'
TILE = 16  # Pixels along each side


def rgb565(r, g, b):
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3


def read_png(path, colour=rgb565):
    """Return rows of colour(r, g, b), or None for transparent pixels."""
    data = path.read_bytes()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError(f'{path}: invalid PNG signature')
    offset = 8
    compressed = bytearray()
    palette, alphas = b'', b''
    while True:
        n, tag = struct.unpack_from('>I4s', data, offset)
        chunk = data[offset+8:offset+8+n]
        if zlib.crc32(tag + chunk) != struct.unpack_from('>I', data, offset+8+n)[0]:
            raise ValueError(f'{path}: bad checksum')
        offset += 12 + n
        if tag == b'IHDR':
            w, h, bits, kind = struct.unpack('>IIBB', chunk[:10])
            indexed = kind == 3
            if chunk[10:] != bytes(3) or not (indexed or (bits, kind) == (8, 6)):
                raise ValueError(f'{path}: expected non-interlaced RGBA8 or indexed colour')
        elif tag == b'PLTE':
            palette = chunk
        elif tag == b'tRNS':
            alphas = chunk
        elif tag == b'IDAT':
            compressed.extend(chunk)
        elif tag == b'IEND':
            break
    step = 1 if indexed else 4
    stride = ((w * bits + 7) // 8 if indexed else w * 4) + 1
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
            a = row[i-step] if i >= step else 0
            b = above[i]
            c = above[i-step] if i >= step else 0
            if mode == 4:
                p = a + b - c
                predictor = min((a, b, c), key=lambda v: abs(p-v))
            elif mode <= 3:
                predictor = (0, a, b, (a+b)//2)[mode]
            else:
                raise ValueError(f'{path}: invalid PNG filter')
            row[i] = (value + predictor) & 255
        above = row
        if indexed:
            pixels = []
            for x in range(w):
                i = row[x * bits // 8] >> (8 - bits - x * bits % 8) & ((1 << bits) - 1)
                pixels.append((*palette[3*i:3*i+3], alphas[i] if i < len(alphas) else 255))
        else:
            pixels = struct.iter_unpack('4B', row)
        result = []
        for r, g, b, alpha in pixels:
            if alpha not in (0, 255):
                raise ValueError(f'{path}: partial alpha')
            result.append(colour(r, g, b) if alpha else None)
        rows.append(result)
    return rows


def read_palette(path):
    """Return the 16 STE colours as 0xRRGGBB and the index of each ink."""
    source = json.loads(path.read_text())
    colours = [int(''.join(c * 2 for c in value[1:]), 16) for value in source['colours']
               if re.fullmatch('#[0-9a-f]{3}', value)]
    if len(colours) != 16 or len(set(colours)) != 16:
        raise ValueError(f'{path}: expected 16 different colours like #1af')
    if not all(0 <= i < 16 for i in source['inks'].values()):
        raise ValueError(f'{path}: ink outside the palette')
    return colours, source['inks']


def read_indexed(path, palette):
    """Match pixels by colour, so an editor may reorder the palette it saves."""
    def index(r, g, b):
        c = r << 16 | g << 8 | b
        if c not in palette:
            raise ValueError(f'{path}: #{c:06x} is not in the 16-colour palette')
        return palette.index(c)
    return read_png(path, index)


def cut_clips(path, spec, pixels):
    """Yield (name, directions, clip, frames) after applying mirrored rows.

    Each frame is (rows of pixels, [originX, originY, anchorX, anchorY]).
    """
    w, h = spec['size']
    if not (0 < w <= 255 and 0 < h <= 255):
        raise ValueError(f'{path}: invalid dimensions')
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
        frames = []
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
                bitmap = [line[col*w:(col+1)*w][::-1 if mirror else 1]
                          for line in pixels[row*h:(row+1)*h]]
                frames.append((bitmap, [ox, oy, ax, ay]))
        yield name, len(directions), clip, frames


def array(kind, name, values):
    return f'inline constexpr {kind} {name}[] = {{' + ','.join(values) + '};'


def encode_runs(name, spec, frames, out):
    """Store opaque runs, or a dense colour-key bitmap if the sheet asks for it."""
    w, h = spec['size']
    keyed = spec.get('keyed', False)
    entries, runs, colours = [], [], []
    for bitmap, placement in frames:
        ri, ci = len(runs), len(colours)
        key = 0
        if keyed:
            dense = sum(bitmap, [])
            used = set(dense)
            while key in used:
                key += 1
            colours.extend(key if c is None else c for c in dense)
        else:
            for y, line in enumerate(bitmap):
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
        run_ptr = 'nullptr' if keyed else f'{name}_runs+{ri}'
        place = ','.join(map(str, placement + [w, h]))
        entries.append(f'{{{{{place}}},{run_ptr},{name}_pixels+{ci},{len(runs)-ri},{key}}}')
    if not keyed:
        out.append(array('Run', f'{name}_runs', runs or ['{}']))
    out.append(array('uint16_t', f'{name}_pixels', map(hex, colours) if colours else ['0']))
    return entries, len(runs)*3 + len(colours)*2


def trim(bitmap, placement):
    """Leave out empty rows at the top and bottom, but keep both points at or below the top."""
    ox, oy, ax, ay = placement
    used = [y for y, line in enumerate(bitmap) if any(c is not None for c in line)] or [0]
    top = min(used[0], oy, ay)
    return bitmap[top:used[-1]+1], [ox, oy-top, ax, ay-top]


def encode_planes(planes, name, spec, frames, out):
    """Store 16-pixel strips, each with a mask and one word per bitplane for every row."""
    w = spec['size'][0]
    if w > 32:
        raise ValueError(f'{name}: bitplane sprites are limited to 32 pixels wide')
    entries, words = [], []
    for bitmap, placement in frames:
        bitmap, placement = trim(bitmap, placement)
        place = ','.join(map(str, placement + [w, len(bitmap)]))
        entries.append(f'{{{{{place}}},{name}_rows+{len(words)}}}')
        for line in (line[left:left+16] for left in range(0, w, 16) for line in bitmap):
            words.append(sum(0x8000 >> x for x, c in enumerate(line) if c is not None))
            for p in range(planes):
                words.append(sum(0x8000 >> x for x, c in enumerate(line)
                                 if c is not None and c >> p & 1))
    out.append(array('uint16_t', f'{name}_rows', map(hex, words)))
    return entries, len(words)*2


def encode_end_masks(planes, name, spec, frames, out):
    """Store what the STE's blitter reads: every row's mask, then every row one plane at a time."""
    w, h = spec['size']
    if w > 32 or h > 32:
        raise ValueError(f'{name}: STE sprites are limited to 32 by 32 pixels')
    entries, words = [], []
    for bitmap, placement in frames:
        bitmap, placement = trim(bitmap, placement)
        place = ','.join(map(str, placement + [w, len(bitmap)]))
        entries.append(f'{{{{{place}}},{name}_rows+{len(words)}}}')

        def pack(line, chosen):
            return [sum(0x8000 >> x for x, c in enumerate(line[left:left+16]) if chosen(c))
                    for left in range(0, w, 16)]
        for line in bitmap:
            words += pack(line, lambda c: c is not None)
        for line in bitmap:
            for p in range(planes):
                words += pack(line, lambda c: c is not None and c >> p & 1)
    out.append(array('uint16_t', f'{name}_rows', map(hex, words)))
    return entries, len(words)*2


def cut_tiles(path, pixels):
    """Split one row of square tiles, which cover the field and so have no gaps."""
    if len(pixels) != TILE or len(pixels[0]) % TILE:
        raise ValueError(f'{path}: expected one row of {TILE} by {TILE} tiles')
    if any(c is None for row in pixels for c in row):
        raise ValueError(f'{path}: tiles cannot be transparent')
    return [[row[left:left+TILE] for row in pixels] for left in range(0, len(pixels[0]), TILE)]


def encode_tiles(depth, tiles):
    """Store each tile row by row, in the same format as the screen."""
    if depth == 65536:
        return [c for tile in tiles for row in tile for c in row]
    planes = {16: 4, 256: 8}[depth]
    return [sum(0x8000 >> x for x, c in enumerate(row) if c >> p & 1)
            for tile in tiles for row in tile for p in range(planes)]


def exact_palette(sheets, inks):
    """Give every RGB565 colour in the game an index. Black comes first for the border."""
    used = {c for sheet in sheets for row in sheet for c in row if c is not None}
    colours = [0] + sorted((used | set(inks.values())) - {0})
    if len(colours) > 256:
        raise ValueError(f'The artwork uses {len(colours)} colours, but the limit is 256')
    return colours


def rgb888(c):
    """Widen RGB565 through the Falcon's six bits per component."""
    r, g, b = c >> 11, c >> 5 & 63, c & 31
    return sum((v << 2 | v >> 4) << shift
               for v, shift in [(r << 1 | r >> 4, 16), (g, 8), (b << 1 | b >> 4, 0)])


def compile_atlas(depth, folder, target, end_masks=False):
    manifest = json.loads((folder / 'manifest.json').read_text())
    names = json.loads((folder / 'inks.json').read_text())
    inks = {name: int(value, 16) for name, value in names.items()}
    tables = []
    if depth == 16:
        rgb, indices = read_palette(folder / '16/palette.json')
        inks = {name: indices[name] for name in names}
        sheets = {name: read_indexed(folder / '16' / name, rgb) for name in [*manifest, TILES]}
        encode = partial(encode_end_masks if end_masks else encode_planes, 4)
    else:
        sheets = {name: read_png(folder / name) for name in [*manifest, TILES]}
        encode = encode_runs
    if depth == 256:
        encode = partial(encode_planes, 8)
        colours = exact_palette(sheets.values(), inks)
        index = {c: i for i, c in enumerate(colours)}
        sheets = {name: [[index.get(c) for c in row] for row in sheet]
                  for name, sheet in sheets.items()}
        inks = {name: index[c] for name, c in inks.items()}
        rgb = [rgb888(c) for c in colours]
        print(f'{target.name}: {len(colours)} colours')
    if depth != 65536:
        tables = [f'    static constexpr uint32_t palette[{depth}] = {{'
                  + ','.join(map(hex, rgb)) + '};']
    data, clips, total = [], [], 0
    tiles = cut_tiles(TILES, sheets[TILES])
    ground = encode_tiles(depth, tiles)
    for filename, spec in manifest.items():
        for name, directions, clip, frames in cut_clips(filename, spec, sheets[filename]):
            entries, size = encode(name, spec, frames, data)
            data.append(array(f'Frame<{depth}>', f'{name}_frames', entries))
            _, count, ticks, loop = clip
            clips.append(f'    static constexpr Clip<Frame<{depth}>> {name}{{data{depth}::{name}_frames,'
                         f'{directions},{count},{ticks},{str(loop).lower()}}};')
            total += size
    out = ['#pragma once', '#include "view/view.hpp"', f'namespace cow::data{depth} {{', *data, '}',
           'namespace cow {']
    # The C++ enum and inks.json must agree on names and order.
    out += [f'static_assert(int(Ink::{name}) == {i});' for i, name in enumerate(inks)]
    out += [f'static_assert(int(Ink::Count) == {len(inks)});',
            f'static_assert(int(Tile::Count) == {len(tiles)});', f'template <> struct Art<{depth}> {{',
            '    static constexpr uint16_t inks[] = {' + ','.join(map(hex, inks.values())) + '};',
            '    ' + array('uint16_t', 'tiles', map(hex, ground)).replace('inline', 'static'),
            *tables, *clips, '};', '}', '']
    target.write_text('\n'.join(out))
    print(f'{target.name}: {total} bytes of sprite data, {2 * len(ground)} of tiles')


if __name__ == '__main__':
    compile_atlas(int(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]),
                  '--end-masks' in sys.argv[4:])
