// Check the STE's blitter drawing bit by bit, over every edge of the field.
#include "atlas16.hpp"
#include "beam.hpp"
#include "field.hpp"
#include "ste/blitter.hpp"
#include <initializer_list>
#include <stdio.h>
#include <string.h>
using namespace cow;
using Screen = Surface<16>;
static Canvas<16> canvas;
static Screen &surface = canvas;
// The blitter must not touch the words on either side of the screen.
static constexpr int guard = 16;
static uint16_t memory[Screen::words + 2 * guard], clean[Screen::words + 2 * guard];
static int checks, mistakes;

// The library's memcmp goes a byte at a time, which would make this take minutes.
static bool same(const uint16_t *a, const uint16_t *b, int words) {
    auto left = reinterpret_cast<const uint32_t *>(a), right = reinterpret_cast<const uint32_t *>(b);
    for (int n = words / 2; n; --n)
        if (*left++ != *right++)
            return false;
    return true;
}
static void expect(bool good) {
    ++checks;
    mistakes += !good;
}

// Draw at one place, compare the rows around it, then check that it is all put back.
static void checkAt(const Frame<16> &f, int x, int y, bool full, bool crowd) {
    constexpr int stride = Screen::stride, planes = Screen::planes;
    static uint16_t expected[36 * stride];
    const int left = x - f.originX, top = y - f.originY;
    const int rows = f.h + 4, size = rows * stride;
    const int from = most(least(top + hud - 2, screenHeight - rows), 0) * stride;
    memcpy(expected, clean + guard + from, 2 * size);
    const int words = f.w > 16 ? 2 : 1;
    for (int v = 0; v < f.h; ++v) {
        if (top + v < 0 || top + v >= height)
            continue;
        const uint16_t *masks = f.rows + v * words, *art = f.rows + (f.h + v * planes) * words;
        uint16_t *row = expected + (top + v + hud) * stride - from;
        // Each word of artwork lands in one or two groups of the screen.
        for (int i = 0; i < 2 * words; ++i) {
            const int strip = i / 2, group = (left >> 4) + strip + i % 2;
            if (group < 0 || group >= Screen::groups)
                continue;
            auto shifted = [&](uint16_t word) -> uint16_t {
                const uint32_t both = uint32_t(word) << 16 >> (left & 15);
                return i % 2 ? both : both >> 16;
            };
            const uint16_t mask = shifted(masks[strip]);
            for (int p = 0; p < planes; ++p) {
                uint16_t &word = row[group * planes + p];
                word = (word & ~mask) | (shifted(art[p * words + strip]) & mask);
            }
        }
    }
    // It must also cope when too many sprites have been drawn to remember more.
    if (full) {
        surface.blockCount = Screen::maxBlocks;
        for (auto &block : surface.blocks)
            block = {0, Screen::planes, 1};
    }
    if (crowd) {
        // Drawing it twice in one place looks the same as once.
        const Point spots[] = {{x, y}, {x, y}};
        surface.crowd(f, spots, 2);
    } else {
        surface.sprite(f, {x, y});
    }
    expect(same(expected, memory + guard + from, size));
    surface.restore();
    expect(same(clean + guard + from, memory + guard + from, size));
}

static void check(const Frame<16> &f, bool crowd = false) {
    for (int i = 0; i < guard; ++i)
        memory[i] = memory[guard + Screen::words + i] = 0xa5c3;
    canvas.init(memory + guard);
    canvas.lay(patchwork());
    surface.restore();
    memcpy(clean, memory, sizeof clean);
    for (int y : {-35, -5, 0, 77, height - 3, height + 20})
        for (int n = 0; n < 104; ++n)
            checkAt(f, n < 48 ? n - 36 : n < 64 ? 100 + n : width - 100 + n, y, n % 7 == 0, crowd);
    // Nothing else may have changed.
    expect(same(clean, memory, sizeof clean / 2));
}

static void checkBeams() {
    static uint16_t expected[Screen::words + 2 * guard];
    constexpr int size = Screen::words + 2 * guard;
    for (int n = 0; n < 160; ++n) {
        const TestBeam b(n);
        boxBeam(surface, b.from, b.to, Ink::White, Ink::Pink, b.glowing);
        memcpy(expected, memory, sizeof expected);
        surface.restore();
        surface.beam(Line(b.from, b.to), Ink::White, Ink::Pink, b.glowing);
        expect(same(expected, memory, size));
        expect(surface.firstDirty >= 0 && surface.lastDirty <= screenHeight);
        surface.restore();
        expect(same(clean, memory, size));
    }
}

int main() {
    using art = Art<16>;
    {
        Supervisor mode;
        check(*art::bolt.sample(0, 0));
        check(*art::shard.sample(0, 9));
        check(*art::dog.sample(1, 0));
        check(*art::zombie.sample(3, 0));
        check(*art::walk.sample(2, 1));
        check(*art::big_laser.sample(9, 0));
        check(*art::mandelbrot.sample(0, 0));
        for (int frame = 0; frame < 4; ++frame)
            check(*art::grinner.sample(0, 3 * frame), true);
        check(*art::bolt.sample(0, 0), true); // Fewer than eight rows
        checkBeams();
        expect(!tileMistakes<16>(4, 40));
    }
    FILE *log = fopen("EDGES.TXT", "w");
    if (!log)
        return 1;
    fprintf(log, "%d mistakes in %d checks\n", mistakes, checks);
    return fclose(log) || mistakes;
}
