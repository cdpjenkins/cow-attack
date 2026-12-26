#include "atlas65536.hpp"
#include "render.hpp"
#include <utility>

namespace cow {
static uint16_t value(Ink ink) { return Art<65536>::inks[int(ink)]; }

// The empty field, copied back wherever the last frame drew something.
static uint16_t backdrop[Surface<65536>::words];

void Surface<65536>::init(uint16_t *buffer) {
    pixels = buffer;
    static bool painted = false;
    if (!painted) {
        painted = true;
        uint16_t *out = backdrop;
        for (int y = 0; y < screenHeight; ++y)
            for (int x = 0; x < width; ++x)
                *out++ = value(pastureAt(x, y));
    }
    areas[0] = {0, width, 0, screenHeight};
    areaCount = 1;
}
void Surface<65536>::touch(int from, int to, int top, int bottom) {
    if (areaCount == maxAreas) {
        areas[0] = {0, width, 0, screenHeight};
        areaCount = 1;
    }
    areas[areaCount++] = {int16_t(from), int16_t(to), int16_t(top), int16_t(bottom)};
}
bool Surface<65536>::hudTouched() const {
    for (int i = 0; i < areaCount; ++i)
        if (areas[i].top < hud)
            return true;
    return false;
}
void Surface<65536>::keepHud() {
    int kept = 0;
    for (int i = 0; i < areaCount; ++i) {
        Area area = areas[i];
        if (area.top < hud)
            area.top = hud;
        if (area.top < area.bottom)
            areas[kept++] = area;
    }
    areaCount = kept;
}
void Surface<65536>::box(int x, int y, int w, int h, Ink ink) {
    int a = most(x, 0), b = least(x + w, width);
    if (a >= b)
        return;
    uint16_t color = value(ink);
    const int top = most(0, y), bottom = least(screenHeight, y + h);
    if (top >= bottom)
        return;
    touch(a, b, top, bottom);
    for (int j = top; j < bottom; ++j) {
        auto p = pixels + j * width;
        for (int i = a; i < b; ++i)
            p[i] = color;
    }
}
// Text must lie entirely on the screen. Record it as one area.
void Surface<65536>::text(int x, int y, const char *str, Ink ink, int size) {
    const uint16_t colour = value(ink);
    const int start = x;
    for (; *str; ++str, x += size * 4) {
        int bits = glyph(*str);
        for (int b = 0; b < 15; ++b)
            if (bits & (1 << (14 - b))) {
                auto dest = pixels + (y + b / 3 * size) * width + x + b % 3 * size;
                for (int j = 0; j < size; ++j, dest += width)
                    for (int i = 0; i < size; ++i)
                        dest[i] = colour;
            }
    }
    if (x > start)
        touch(start, x - size, y, y + 5 * size);
}

void Surface<65536>::beam(Line line, Ink core, Ink halo, bool glowing) {
    if (!line.inside())
        return;
    do {
        const int x = line.x, y = line.y + hud;
        if (glowing && line.roomy()) {
            if (line.flat())
                box(x, y - 1, 1, 3, halo);
            else
                box(x - 1, y, 3, 1, halo);
        }
        box(x, y, 1, 1, core);
    } while (line.step());
}

// Copy a column of the given number of pixel pairs across. Most areas are only
// a few pairs wide, so the Falcon spends longer on each row's bookkeeping than on
// its pixels. A loop for each width leaves almost none.
template <int... Pairs>
static void copyColumn(Pair *to, const Pair *from, int rows, std::integer_sequence<int, Pairs...>) {
    for (; rows; --rows, to += width / 2, from += width / 2)
        ((to[Pairs] = from[Pairs]), ...);
}
template <int Pairs> static void column(Pair *to, const Pair *from, int rows) {
    copyColumn(to, from, rows, std::make_integer_sequence<int, Pairs>());
}
constexpr int widest = 16;
template <int... Less>
static void copy(Pair *to, const Pair *from, int pairs, int rows,
                 std::integer_sequence<int, Less...>) {
    static constexpr void (*columns[])(Pair *, const Pair *, int) = {column<Less + 1>...};
    for (; pairs > widest; pairs -= widest, to += widest, from += widest)
        columns[widest - 1](to, from, rows);
    columns[pairs - 1](to, from, rows);
}
void Surface<65536>::restore() {
    for (int i = 0; i < areaCount; ++i) {
        const Area &area = areas[i];
        // Widen it to whole pairs.
        const int first = area.left >> 1, pairs = ((area.right + 1) >> 1) - first;
        const int start = area.top * width;
        copy(reinterpret_cast<Pair *>(pixels + start) + first,
             reinterpret_cast<const Pair *>(backdrop + start) + first, pairs,
             area.bottom - area.top, std::make_integer_sequence<int, widest>());
    }
    areaCount = 0;
}

// Coordinates are relative to the playfield, excluding the HUD. Runs consume
// consecutive source pixels even when a row or part of a run is clipped.
void Surface<65536>::sprite(const Frame<65536> &frame, Point pos) {
    int x = pos.x - frame.originX, y = pos.y - frame.originY;
    const uint16_t *source = frame.pixels;
    const int left = most(x, 0), right = least(x + frame.w, width);
    const int top = most(y, 0), bottom = least(y + frame.h, height);
    if (left >= right || top >= bottom)
        return;
    touch(left, right, top + hud, bottom + hud);
    if (!frame.runs) {
        const int a = left, b = right;
        for (int j = top - y; j < bottom - y; ++j) {
            int row = y + j + hud;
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
        auto dest = pixels + row * width + a;
        for (int j = a; j < b; ++j)
            *dest++ = *data++;
    }
}
template struct Canvas<65536>;
} // namespace cow
