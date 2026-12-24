"""Draw the Mandelbrot monster's sprite sheet, assets/sprites/mandelbrot.png.

The builds do not run this. Column 0 to 5 cycle the colour bands outwards and
column 6 is the flash shown when the monster is hit.
"""
from pathlib import Path
import struct
import zlib

SIZE, FRAMES = 32, 6
# Pixels to units, and the field position of the origin of the complex plane.
STEP, CENTRE = 2.66 / SIZE, (24.6, 15.5)
INSIDE, RIM, HURT = (16, 8, 24), (255, 246, 223), (255, 128, 151)
BANDS = [(123, 56, 189), (206, 93, 255), (255, 150, 214), (255, 206, 57), (255, 113, 41), (189, 28, 74)]


def escape(x, y, limit=60):
    """Return the iteration at which the point escapes, or None inside the set."""
    c = complex((x - CENTRE[0]) * STEP, (y - CENTRE[1]) * STEP)
    z = 0
    for i in range(limit):
        z = z * z + c
        if abs(z) > 2:
            return i
    return None


def pixel(x, y, frame):
    n = escape(x, y)
    if n is None:
        return HURT if frame == FRAMES else INSIDE
    if n < 4:
        return None  # The pasture shows beyond the outermost band.
    if n > 9:
        return RIM
    return RIM if frame == FRAMES else BANDS[(n + frame) % len(BANDS)]


def write_rgba(path, rows):
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag+data))
    raw = b''.join(b'\0' + b''.join(bytes(4) if c is None else bytes([*c, 255]) for c in row)
                   for row in rows)
    path.write_bytes(b'\x89PNG\r\n\x1a\n'
                     + chunk(b'IHDR', struct.pack('>IIBBBBB', len(rows[0]), len(rows), 8, 6, 0, 0, 0))
                     + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


if __name__ == '__main__':
    write_rgba(Path(__file__).resolve().parents[1] / 'assets/sprites/mandelbrot.png',
               [[pixel(x, y, frame) for frame in range(FRAMES + 1) for x in range(SIZE)]
                for y in range(SIZE)])
