#pragma once
#include "game/game.hpp"
#include "sprite.hpp"
namespace cow {
constexpr int screenHeight = height + hud;

// Colours drawn by code. assets/sprites/inks.json gives their RGB values.
enum class Ink : uint8_t {
    Panel, Pasture, Blade, White, Gold, Mint, Coral, Pink, Violet, Shadow, Glow, Count
};

// Two neighbouring words of a screen or of artwork, which are only word-aligned.
typedef uint32_t __attribute__((may_alias, aligned(2))) Pair;

constexpr int least(int a, int b) { return a < b ? a : b; }
constexpr int most(int a, int b) { return a > b ? a : b; }

// Five rows of three bits for A-Z and 0-9, top left first. Zero for a blank.
int glyph(char c);

// The pixels from one point of the playfield to another, or to its edge.
// This is Bresenham's line algorithm, which needs no multiplication or division.
struct Line {
    int16_t x, y, sx, sy, dx, dy, error, left;
    Line(Point from, Point to)
        : x(from.x), y(from.y), sx(to.x > x ? 1 : -1), sy(to.y > y ? 1 : -1), dx((to.x - x) * sx),
          dy((to.y - y) * sy), error(dx - dy), left(most(dx, dy)) {}
    // Each step moves one pixel along the longer side.
    bool flat() const { return dx >= dy; }
    bool inside() const { return unsigned(x) < unsigned(width) && unsigned(y) < unsigned(height); }
    // Is there room for a pixel on every side?
    bool roomy() const { return x > 0 && y > 0 && x < width - 1 && y < height - 1; }
    bool step() {
        if (!left--)
            return false;
        const int16_t twice = 2 * error;
        if (twice > -dy) {
            error -= dy;
            x += sx;
        }
        if (twice < dx) {
            error += dx;
            y += sy;
        }
        return inside();
    }
};

// A surface knows how to draw in one screen format. Coordinates passed to
// sprite are relative to the playfield. All others include the HUD. Each back
// buffer remembers which parts to restore on its next use.
//
// The general case is the interleaved bitplane layout of the ST and Falcon.
// Each group of 16 pixels is one word per plane, lowest plane first.
template <int Colours> struct Surface {
    static_assert(Colours == 16 || Colours == 256);
    static constexpr int planes = Colours == 16 ? 4 : 8, groups = width / 16;
    static constexpr int stride = groups * planes, words = stride * screenHeight;
    static const uint32_t *palette(); // 0xRRGGBB for each colour index
    static uint16_t backdrop[words]; // The empty field, shared by every surface
    uint16_t *pixels;
    uint32_t dirty[screenHeight]; // One bit per group, leftmost lowest
#ifdef COW_STE
    int firstDirty, lastDirty; // The rows that may have any
    // Whole sprites are quicker to restore as blocks.
    struct Block {
        uint16_t offset; // Words from the top left of the screen
        uint8_t words, rows;
    };
    static constexpr int maxBlocks = 160;
    Block blocks[maxBlocks];
    int blockCount;
#endif
    bool hudTouched() const;
    void keepHud(); // Leave the HUD alone on the next restore
    void init(uint16_t *buffer);
    void sprite(const Frame<Colours> &frame, Point pos);
    // The same picture in many places
    void crowd(const Frame<Colours> &frame, const Point *spots, int count);
    // Get a picture ready for crowd, which takes an STE 10 ms the first time
    void prepare(const Frame<Colours> &frame);
    void box(int x, int y, int w, int h, Ink ink);
    void text(int x, int y, const char *str, Ink ink, int size = 1);
    // A digit in the status bar, over whatever was there. Call keepHud afterwards.
    void figure(int x, int y, int digit, Ink ink);
    // One pixel wide, or three with the glow
    void beam(Line line, Ink core, Ink halo, bool glowing);
    void restore(); // Put back the field beneath the last frame.

  protected:
    void touch(int from, int to, int top, int bottom);

  private:
#ifdef COW_STE
    void spritePart(const Frame<Colours> &frame, int x, int y);
    // A picture up to 8 pixels wide and high, shifted ready for each place in a group. Every
    // row has the pixels to keep and then the artwork, once for each group that it covers.
    struct Shifted {
        static constexpr int size = 8;
        const uint16_t *source;
        Pair narrow[size + 1][size][3], wide[16 - size - 1][size][6];
    };
    static const Shifted &shifted(const Frame<Colours> &frame);
#endif
    void fill(int group, int y, int h, uint16_t mask, unsigned colour);
};

// One RGB565 word per pixel.
template <> struct Surface<65536> {
    static constexpr int words = width * screenHeight;
    static const uint32_t *palette() { return nullptr; } // Pixels hold their own colour.
    static uint16_t backdrop[words]; // The empty field, shared by every surface
    uint16_t *pixels;
    // Everything drawn since the last restore. Too much means the whole screen.
    struct Area {
        int16_t left, right, top, bottom;
    };
    static constexpr int maxAreas = 256;
    Area areas[maxAreas];
    int areaCount;
    bool hudTouched() const;
    void keepHud(); // Leave the HUD alone on the next restore
    void init(uint16_t *buffer);
    void sprite(const Frame<65536> &frame, Point pos);
    void crowd(const Frame<65536> &frame, const Point *spots, int count);
    void prepare(const Frame<65536> &) {}
    void box(int x, int y, int w, int h, Ink ink);
    void text(int x, int y, const char *str, Ink ink, int size = 1);
    // A digit in the status bar, over whatever was there. Call keepHud afterwards.
    void figure(int x, int y, int digit, Ink ink);
    // One pixel wide, or three with the glow
    void beam(Line line, Ink core, Ink halo, bool glowing);
    void restore(); // Put back the field beneath the last frame.

  protected:
    void touch(int from, int to, int top, int bottom);
};

template <int Colours> struct Canvas : Surface<Colours> {
    // What the status bar shows on this page
    int prevScore, prevLives, prevEnemies, prevLost, prevSaved, prevLevel, prevExposed;
    Field shown; // The tiles on this page
    Phrase spoken; // And what the AI says at the bottom
    void init(uint16_t *buffer);
    void render(const Game &g);
    // Change the tiles that differ, before the next restore. Pages that take turns
    // to be drawn on must be given the same field. Stop when the limit is reached,
    // and carry on next time.
    void lay(const Field &field, int limit = tileCount);
    static constexpr int tilesPerFrame = 2 * tileColumns;
    using Surface<Colours>::sprite;

  private:
    using Surface<Colours>::box, Surface<Colours>::text;
    void tile(int column, int row, Tile kind);
    void speak(Phrase phrase);
    void border(int x, int y, int w, int h);
    void number(int x, int y, int value, int digits, Ink ink);
    void status(const Game &g);
    void counter(int x, int value, int before, int digits, Ink ink);
    void bar(int x, int y, int w, int value, int full, Ink ink);
    void drawSnake(const Foe &foe);
    void drawCan(const Foe &foe);
    void drawZombie(const Foe &foe);
    void drawRat(const Foe &foe);
    void drawGrenade(const Foe &foe);
    void drawBeam(const Beam &beam);
    void slab(int x, int y, int w, int h, Ink ink);
    void drawSaucer(const Foe &foe);
    void drawBullet(Point p);
};
} // namespace cow
