#pragma once
#include "game/game.hpp"
#include "sprite.hpp"
namespace cow {
constexpr int screenHeight = height + hud;

// Colours drawn by code. assets/sprites/inks.json gives their RGB values.
enum class Ink : uint8_t {
    Panel, Pasture, Blade, White, Gold, Mint, Coral, Pink, Violet, Shadow, Glow, Count
};

constexpr int least(int a, int b) { return a < b ? a : b; }
constexpr int most(int a, int b) { return a > b ? a : b; }

// Five rows of three bits for A-Z and 0-9, top left first. Zero for a blank.
int glyph(char c);

// Each back buffer remembers which spans to restore on its next use.
struct Spans {
    uint16_t *pixels;
    int left[screenHeight], right[screenHeight];
    void touch(int row, int from, int to) {
        if (from < left[row])
            left[row] = from;
        if (to > right[row])
            right[row] = to;
    }
    void clean(int row) {
        left[row] = width;
        right[row] = 0;
    }
};

// A surface knows how to draw in one screen format. Coordinates passed to
// sprite are relative to the playfield. All others include the HUD.
//
// The general case is the interleaved bitplane layout of the ST and Falcon.
// Each group of 16 pixels is one word per plane, lowest plane first.
template <int Colours> struct Surface : Spans {
    static_assert(Colours == 16 || Colours == 256);
    static constexpr int planes = Colours == 16 ? 4 : 8, groups = width / 16;
    static constexpr int stride = groups * planes, words = stride * screenHeight;
    static const uint32_t *palette(); // 0xRRGGBB for each colour index
    void init(uint16_t *buffer);
    void sprite(const Frame<Colours> &frame, Point pos);
    void box(int x, int y, int w, int h, Ink ink);
    void text(int x, int y, const char *str, Ink ink, int size = 1);
    void restore(); // Put back the pasture beneath the last frame.

  private:
    void fill(int group, int y, int h, uint16_t mask, unsigned colour);
};

// One RGB565 word per pixel.
template <> struct Surface<65536> : Spans {
    static constexpr int words = width * screenHeight;
    void init(uint16_t *buffer);
    void sprite(const Frame<65536> &frame, Point pos);
    void box(int x, int y, int w, int h, Ink ink);
    void text(int x, int y, const char *str, Ink ink, int size = 1);
    void restore(); // Put back the pasture beneath the last frame.
};

template <int Colours> struct Canvas : Surface<Colours> {
    int prevScore, prevLives, prevEnemies, prevLost, prevSaved, prevLevel;
    void init(uint16_t *buffer);
    void render(const Game &g);
    using Surface<Colours>::sprite;

  private:
    using Surface<Colours>::left, Surface<Colours>::right, Surface<Colours>::clean;
    using Surface<Colours>::box, Surface<Colours>::text;
    void number(int x, int y, int value, int digits, Ink ink);
    void drawSnake(const Foe &foe);
    void drawBeam(const Beam &beam);
};
} // namespace cow
