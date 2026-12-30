"""Make the starting point for the 16-colour artwork from the RGBA sheets.

The builds do not run this. The sheets in assets/sprites/16 are source artwork
to be retouched by hand, so existing files are kept unless --force is given.
Name sheets to convert only those, for example: tools/reduce.py --force dog.png
"""
import json
from pathlib import Path
import struct
import sys
import zlib

import sprites

# Palette index for each RGB565 colour. See assets/sprites/16/palette.json.
COMMON = {
    0x30e5: 0, 0x1125: 0, 0x20e5: 0, 0x2066: 0, 0x1107: 0,  # Outlines
    0x71a6: 4, 0x8a08: 4, 0x9225: 4, 0xbae6: 5, 0xe489: 6, 0xe448: 6,  # Hide
    0xfe2e: 6, 0xff97: 8, 0xf531: 12,
    0xffbb: 8, 0xffdb: 8, 0xfffb: 8, 0xdfff: 8, 0xff0c: 9,
    0x6206: 4, 0xc679: 7, 0x9b08: 5, 0xfe67: 9, 0xfb85: 6, 0x93ae: 7,  # Shared by the later artwork
    0xf9a9: 11, 0xfa2c: 11, 0xfbab: 6, 0x27df: 14, 0x1477: 7,
}
POP = {0x1107: 0, 0x428e: 7, 0x8d17: 7, 0xd8aa: 11, 0xfb12: 12}  # Cans of fizzy pop
ZOMBIE = {0x95c6: 15, 0xbeca: 9, 0x63e5: 3, 0x3aa4: 3, 0x428e: 7, 0x8d17: 8, 0xd8aa: 11}
RAT = {0xc679: 8, 0x5aeb: 1, 0xfc12: 12, 0xfcba: 12, 0xffde: 8}
GLASS = {0x110b: 1, 0x3b98: 7, 0x3ebe: 14, 0xd8eb: 11, 0xfa2d: 11, 0xfcba: 12}
ROBOT = {0x8c95: 7, 0xd6bc: 8, 0x4a8c: 1, 0x73d2: 7, 0x1083: 0, 0x2125: 0,
         0xf9c6: 11, 0xffff: 8, 0xfe48: 9, 0x7711: 10, 0xfd14: 12, 0xfc46: 6}
SLOP = {0x6a24: 4, 0xab87: 5, 0x4142: 4, 0xb687: 15, 0xf78b: 9, 0xffff: 8, 0xf9c6: 11, 0xfc46: 6}
SHEETS = {
    'bolt.png': {}, 'calf.png': {}, 'cow.png': {}, 'crosshair.png': {0xffde: 8},
    'death.png': {}, 'explosion.png': {},
    'flash.png': {}, 'stampeder.png': {},
    'cow_big.png': {}, 'plasma_big.png': {0x428e: 7, 0x8d17: 8},
    'laser_big.png': {0xd8aa: 11, 0x96df: 7, 0xfb12: 12},
    'can.png': POP, 'fizz.png': POP, 'crushed.png': POP, 'foam.png': POP,
    'zombie.png': ZOMBIE, 'zombie_calf.png': ZOMBIE, 'grave.png': ZOMBIE, 'splat.png': ZOMBIE,
    'coil.png': {0x95c6: 15, 0xbeca: 15, 0x63e5: 3, 0x3aa4: 3, 0xf752: 8, 0xfd48: 9},
    'dog.png': {0x6206: 4, 0x4986: 4, 0x9b08: 5, 0xc679: 7, 0x93ae: 7, 0xfc12: 12},
    'fixture.png': {0xf800: 11, 0: 0, 0x07e0: 10, 0x001f: 1},
    'grass.png': {0x56a7: 10, 0xbfc8: 15, 0x1428: 3, 0xffcf: 9},
    'hit.png': {0xfbab: 11},
    'laser.png': {0xd8aa: 11, 0x96df: 7, 0xfb12: 12},
    'loss.png': {0xfaac: 11, 0xca8a: 11, 0xa26a: 4, 0x726a: 4, 0x428a: 3},
    'plasma.png': {0x428e: 7, 0x8d17: 8},
    'rescue.png': {0xfe2e: 9},
    'rustler.png': {0xc41f: 13, 0x71d7: 1, 0xfe7f: 12},
    'mandelbrot.png': {0x1043: 0, 0x79d7: 1, 0xcaff: 13, 0xfcba: 12, 0xb8e9: 4, 0xfc12: 12},
    'triangle.png': GLASS, 'fragment.png': GLASS, 'shard.png': GLASS, 'shatter.png': GLASS,
    'boom.png': {}, 'sheep.png': {}, 'shrapnel.png': {},
    'strong.png': {}, 'tea.png': {0x3c19: 7},
    'rat.png': RAT, 'rat_big.png': RAT, 'rat_giant.png': RAT,
    'ai.png': ROBOT, 'grenade.png': SLOP, 'slop.png': SLOP, 'slop_burst.png': SLOP,
    'smoke.png': {0x9cd5: 7, 0x632f: 1},
    'tiles.png': {0x126b: 2, 0x1acb: 3, 0x0968: 0, 0x3c8a: 3, 0x95c6: 15, 0x9d35: 7, 0xa523: 15,
                  0xa3a6: 5, 0xa34f: 5, 0x7328: 4, 0x2b13: 3, 0x2309: 3, 0x7986: 4, 0x3bcd: 3},
    'snake.png': {0x95c6: 15, 0xbeca: 15, 0x63e5: 3, 0xf752: 8},
}


def write_png(path, rows, palette):
    """Write an indexed PNG with one extra, fully transparent entry."""
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag+data))
    clear = len(palette)
    raw = b''.join(b'\0' + bytes(clear if c is None else c for c in row) for row in rows)
    colours = b''.join(c.to_bytes(3, 'big') for c in palette) + bytes(3)
    path.write_bytes(b'\x89PNG\r\n\x1a\n'
                     + chunk(b'IHDR', struct.pack('>IIBBBBB', len(rows[0]), len(rows), 8, 3, 0, 0, 0))
                     + chunk(b'PLTE', colours) + chunk(b'tRNS', b'\xff' * clear + b'\0')
                     + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def main(args):
    folder = Path(__file__).resolve().parents[1] / 'assets/sprites'
    palette, _ = sprites.read_palette(folder / '16/palette.json')
    force = '--force' in args
    chosen = [a for a in args if a != '--force'] or list(SHEETS)
    for name in chosen:
        target = folder / '16' / name
        if target.exists() and not force:
            print(f'{name}: kept')
            continue
        colours = {**COMMON, **SHEETS[name]}
        rows = [[None if c is None else colours[c] for c in row]
                for row in sprites.read_png(folder / name)]
        write_png(target, rows, palette)
        print(f'{name}: written')


if __name__ == '__main__':
    main(sys.argv[1:])
