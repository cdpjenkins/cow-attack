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
template <int Colours> struct Surface;

// One RGB565 word per pixel.
template <> struct Surface<65536> : Spans {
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
