#include "atlas65536.hpp"
#include "render.hpp"
#include <utility>

namespace cow {
static uint16_t value(Ink ink) { return Art<65536>::inks[int(ink)]; }

// The grass repeats every 21 rows. Its four rows with tufts in them start at one
// of five places, so keep a copy of each. Other rows are a single colour.
constexpr int tuftRows = 4, tuftShifts = 5, tuftGap = 21, firstTuft = 24;
static uint16_t tufts[tuftShifts][tuftRows][width];
static struct {
    const uint16_t *pattern; // Null for a single colour
    uint16_t colour;
    int16_t end; // The first row below that differs
} backdrop[screenHeight];

void Surface<65536>::init(uint16_t *buffer) {
    pixels = buffer;
    for (int shift = 0; shift < tuftShifts; ++shift)
        for (int row = 0; row < tuftRows; ++row)
            for (int x = 0; x < width; ++x)
                tufts[shift][row][x] = value(pastureAt(x, firstTuft + shift * tuftGap + row));
    for (int y = screenHeight - 1; y >= 0; --y) {
        const int row = (y - firstTuft) % tuftGap;
        const bool tufted = y >= firstTuft && row < tuftRows && y < screenHeight - 1;
        backdrop[y] = {tufted ? tufts[(y - firstTuft) / tuftGap % tuftShifts][row] : nullptr,
                       value(pastureAt(1, y)), int16_t(y + 1)};
        if (!tufted && y < screenHeight - 1 && !backdrop[y + 1].pattern &&
            backdrop[y + 1].colour == backdrop[y].colour)
            backdrop[y].end = backdrop[y + 1].end;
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

// Fill a column of the given number of pixel pairs across. Most areas are only
// a few pairs wide, so the Falcon spends longer on each row's bookkeeping than on
// its pixels. A loop for each width leaves almost none.
template <int... Pairs>
static void fillColumn(Pair *to, int rows, uint32_t both, std::integer_sequence<int, Pairs...>) {
    for (; rows; --rows, to += width / 2)
        ((to[Pairs] = both), ...);
}
template <int Pairs> static void column(Pair *to, int rows, uint32_t both) {
    fillColumn(to, rows, both, std::make_integer_sequence<int, Pairs>());
}
constexpr int widest = 16;
template <int... Less>
static void fill(Pair *to, int pairs, int rows, uint32_t both, std::integer_sequence<int, Less...>) {
    static constexpr void (*columns[])(Pair *, int, uint32_t) = {column<Less + 1>...};
    for (; pairs > widest; pairs -= widest, to += widest)
        columns[widest - 1](to, rows, both);
    columns[pairs - 1](to, rows, both);
}
void Surface<65536>::restore() {
    const uint16_t light = value(Ink::Blade);
    for (int i = 0; i < areaCount; ++i) {
        const Area &area = areas[i];
        // Widen it to whole pairs.
        const int first = area.left >> 1, pairs = ((area.right + 1) >> 1) - first;
        auto to = reinterpret_cast<Pair *>(pixels + area.top * width) + first;
        for (int y = area.top, next; y < area.bottom; to += (next - y) * (width / 2), y = next) {
            const auto &band = backdrop[y];
            next = least(band.end, area.bottom);
            if (band.pattern) {
                auto from = reinterpret_cast<const Pair *>(band.pattern) + first;
                for (int n = 0; n < pairs; ++n)
                    to[n] = from[n];
            } else {
                fill(to, pairs, next - y, uint32_t(band.colour) << 16 | band.colour,
                     std::make_integer_sequence<int, widest>());
            }
        }
        // The light edges of the pasture
        const int top = most(area.top, hud + 1), bottom = least(area.bottom, screenHeight - 1);
        if (!first)
            for (int y = top; y < bottom; ++y)
                pixels[y * width] = light;
        if (area.right >= width - 1)
            for (int y = top; y < bottom; ++y)
                pixels[y * width + width - 1] = light;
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
