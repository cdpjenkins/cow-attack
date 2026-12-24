"""Draw the Sierpinski triangles, in triangle.png, fragment.png, shard.png and shatter.png.

The builds do not run this. Every size is made of the same 8 x 8 shard, so a
triangle looks unchanged at the moment it falls apart. Columns 0 to 3 move the
glint across the glass and column 4 is the flash shown when it is hit.
"""
from math import cos, hypot, pi, sin
from pathlib import Path

from mandelbrot import write_rgba

SHARD, FRAMES = 8, 4
DEEP, SHADE, BODY, GLINT = (16, 32, 90), (57, 113, 198), (57, 215, 247), (222, 255, 255)
HURT = {DEEP: (222, 28, 90), SHADE: (255, 69, 107), BODY: (255, 150, 214), GLINT: GLINT}


def inside(x, y, size):
    """Pascal's triangle modulo 2, with cells of 2 x 2 pixels, gives the outline and the holes."""
    row, column = y // 2, (x - size // 2 + 1 + y // 2) // 2
    return 0 <= column <= row and not column & (row - column)


def glass(x, y, frame):
    """Colour a pixel by its place in its own shard."""
    left, right = 3 - y // 2, 4 + y // 2
    if not left <= x <= right:
        return None
    if y in (4, 5) and x in (3, 4):
        colour = DEEP  # The smallest hole
    elif y == 7 or x == right:
        colour = SHADE
    elif x == left or (x + y + 8 - 2 * frame % 8) % 8 < 2:
        colour = GLINT
    else:
        colour = BODY
    return HURT[colour] if frame == FRAMES else colour


def triangle(size, frame):
    rows = [[None] * size for _ in range(size)]
    for top in range(0, size, SHARD):
        for left in range(0, size, SHARD // 2):
            # A shard belongs wherever its apex and both lower corners are solid.
            if left + SHARD > size or not all(inside(left + x, top + y, size)
                                              for x, y in ((3, 0), (0, 7), (7, 7))):
                continue
            for y in range(SHARD):
                for x in range(SHARD):
                    rows[top + y][left + x] = glass(x, y, frame) or rows[top + y][left + x]
    return rows


def shatter(frame):
    """Slivers of glass fly outwards, spinning and shrinking."""
    rows = [[None] * 16 for _ in range(16)]
    for sliver in range(9):
        angle = 2 * pi * sliver / 9 + .3
        reach = (1.5, 3.4, 4.9, 5.9, 6.6, 7)[frame] * (1 if sliver % 2 else .72)
        x, y = 7.5 + cos(angle) * reach, 7.5 + sin(angle) * reach
        spin, length = angle + sliver + frame * .8, (2.6, 2.4, 2, 1.6, 1.1, .6)[frame]
        for j in range(16):
            for i in range(16):
                along = (i - x) * cos(spin) + (j - y) * sin(spin)
                across = (j - y) * cos(spin) - (i - x) * sin(spin)
                if abs(along) <= length and abs(across) <= .75:
                    rows[j][i] = (GLINT if along < -length / 4 else BODY if sliver % 3 else SHADE)
    if frame < 2:
        for j in range(16):
            for i in range(16):
                if hypot(i - 7.5, j - 7.5) < 3 - frame:
                    rows[j][i] = GLINT
    return rows


def sheet(cells):
    return [sum(line, []) for line in zip(*cells)]


if __name__ == '__main__':
    folder = Path(__file__).resolve().parents[1] / 'assets/sprites'
    for name, size in (('triangle', 32), ('fragment', 16), ('shard', 8)):
        write_rgba(folder / f'{name}.png', sheet([triangle(size, f) for f in range(FRAMES + 1)]))
    write_rgba(folder / 'shatter.png', sheet([shatter(f) for f in range(6)]))
