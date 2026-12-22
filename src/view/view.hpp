#pragma once
#include "game/game.hpp"
#include "sprite.hpp"
namespace cow {
// RGB565. Each back buffer remembers which spans to restore on its next use.
struct Canvas {
    uint16_t *pixels;
    int prevScore, prevLives, prevEnemies, prevLost, prevSaved, prevLevel;
    int left[200], right[200];
    void init(uint16_t *buffer);
    void sprite(const Frame &frame, Point pos);
    void render(const Game &g);
    void box(int x, int y, int w, int h, int color);
    void text(int x, int y, const char *str, int color, int size = 1);
    void number(int x, int y, int value, int digits, int color);
};
} // namespace cow
