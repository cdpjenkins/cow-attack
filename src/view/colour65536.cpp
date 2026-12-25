#include "atlas65536.hpp"
#include "render.hpp"

namespace cow {
static uint16_t value(Ink ink) { return Art<65536>::inks[int(ink)]; }

void Surface<65536>::init(uint16_t *buffer) {
    pixels = buffer;
    for (int y = 0; y < screenHeight; ++y) {
        left[y] = 0;
        right[y] = width;
    }
}
void Surface<65536>::box(int x, int y, int w, int h, Ink ink) {
    int a = most(x, 0), b = least(x + w, width);
    if (a >= b)
        return;
    uint16_t color = value(ink);
    for (int j = most(0, y); j < least(screenHeight, y + h); ++j) {
        touch(j, a, b);
        auto p = pixels + j * width;
        for (int i = a; i < b; ++i)
            p[i] = color;
    }
}
void Surface<65536>::text(int x, int y, const char *str, Ink ink, int size) {
    for (; *str; ++str, x += size * 4) {
        int bits = glyph(*str);
        for (int b = 0; b < 15; ++b)
            if (bits & (1 << (14 - b)))
                box(x + b % 3 * size, y + b / 3 * size, size, size, ink);
    }
}
// Write two pixels at a time. The Falcon spends longer on the loop than on the
// memory, so unroll it.
static void fill(uint16_t *to, int count, uint16_t colour) {
    const uint32_t both = uint32_t(colour) << 16 | colour;
    auto pair = reinterpret_cast<Pair *>(to);
    for (; count >= 16; count -= 16, pair += 8) {
        pair[0] = both;
        pair[1] = both;
        pair[2] = both;
        pair[3] = both;
        pair[4] = both;
        pair[5] = both;
        pair[6] = both;
        pair[7] = both;
    }
    for (; count >= 2; count -= 2)
        *pair++ = both;
    if (count)
        *reinterpret_cast<uint16_t *>(pair) = colour;
}
void Surface<65536>::restore() {
    const uint16_t panel = value(Ink::Panel), grass = value(Ink::Pasture),
                   light = value(Ink::Blade), rail = value(Ink::Mint);
    for (int y = 0; y < screenHeight; ++y) {
        if (left[y] >= right[y])
            continue;
        auto p = pixels + y * width;
        const bool line = y == hud || y == screenHeight - 1;
        fill(p + left[y], right[y] - left[y], y < hud ? panel : line ? rail : grass);
        if (y >= 24 && !line) {
            int row = (y - 24) % 21;
            if (row < 4) {
                int offset = 10 + ((y - row + 2) % 5) * 6;
                for (int x = offset; x < 318; x += 38) {
                    if (row <= 2 && x + 3 >= left[y] && x + 3 < right[y])
                        p[x + 3] = light;
                    if (row >= 2)
                        for (int i = x; i < x + 2; ++i)
                            if (i >= left[y] && i < right[y])
                                p[i] = light;
                }
            }
        }
        if (y > hud && !line) {
            if (left[y] == 0)
                p[0] = light;
            if (right[y] == width)
                p[319] = light;
        }
        clean(y);
    }
}

// Coordinates are relative to the playfield, excluding the HUD. Runs consume
// consecutive source pixels even when a row or part of a run is clipped.
void Surface<65536>::sprite(const Frame<65536> &frame, Point pos) {
    int x = pos.x - frame.originX, y = pos.y - frame.originY;
    const uint16_t *source = frame.pixels;
    if (!frame.runs) {
        int a = x < 0 ? 0 : x;
        int b = x + frame.w > width ? width : x + frame.w;
        if (a >= b)
            return;
        for (int j = y < 0 ? -y : 0; j < frame.h && y + j < height; ++j) {
            int row = y + j + hud;
            touch(row, a, b);
            auto data = source + j * frame.w + (a - x);
            auto dest = pixels + row * width + a;
            for (int k = 0; k < b - a; ++k)
                if (data[k] != frame.key)
                    dest[k] = data[k];
        }
        return;
    }
    for (unsigned i = 0; i < frame.count; ++i) {
        const Run &run = frame.runs[i];
        int row = y + run.y;
        int a = x + run.x, b = a + run.count;
        auto data = source;
        source += run.count;
        if (row < 0 || row >= height || b <= 0 || a >= width)
            continue;
        if (a < 0) {
            data -= a;
            a = 0;
        }
        if (b > width)
            b = width;
        row += hud;
        touch(row, a, b);
        auto dest = pixels + row * width + a;
        for (int j = a; j < b; ++j)
            *dest++ = *data++;
    }
}
template struct Canvas<65536>;
} // namespace cow
