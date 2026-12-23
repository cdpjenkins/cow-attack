// Write selected scenes in big-endian RGB565 on both targets for direct comparison.
#include "view/view.hpp"
#include <cstdio>
#include <cstdlib>
using namespace cow;

static Canvas<65536> canvas;
static uint16_t pixels[width * (height + hud)];
static void record(FILE *out, const Game &game) {
    canvas.render(game);
    uint8_t row[width * 2];
    for (int y = 0; y < height + hud; ++y) {
        for (int x = 0; x < width; ++x) {
            uint16_t p = pixels[y * width + x];
            row[2 * x] = p >> 8;
            row[2 * x + 1] = p & 255;
        }
        if (std::fwrite(row, 1, sizeof row, out) != sizeof row)
            std::exit(1);
    }
}

int main() {
    FILE *out = std::fopen("FRAMES.BIN", "wb");
    if (!out)
        return 1;
    canvas.init(pixels);
    Game g(7);
    record(out, g);
    g.level = 1;
    g.load();
    record(out, g);
    g.tick({.enter = true});
    for (int i = 0; i < 11; ++i)
        g.tick({.dx = -1, .dy = 1, .aim = at(305, 152), .fire = true});
    record(out, g);
    g.foes[0].pos = g.player + at(15, 0);
    g.cooldown = 0;
    g.calves[0].pos = g.player + at(-8, 0);
    g.calves[1].pos = g.foes[3].pos;
    g.tick({.aim = at(305, 152), .fire = true});
    record(out, g);
    for (int i = 0; i < 5; ++i)
        g.tick({});
    record(out, g);
    g.foes[1].pos = g.player;
    g.tick({});
    record(out, g);
    for (int i = 0; i < 9; ++i)
        g.tick({});
    record(out, g);
    g.tick({.enter = true});
    record(out, g);
    g.level = 2;
    g.load();
    record(out, g);
    g.tick({.enter = true});
    for (int i = 0; i < 12; ++i)
        g.tick({.dy = 1});
    record(out, g);
    g.level = 3;
    g.load();
    record(out, g);
    g.tick({.enter = true});
    for (int i = 1; i <= 21; ++i) {
        g.tick({.dy = i > 1 && i <= 11 ? -1 : 0});
        if (i == 10 || i == 16 || i == 21)
            record(out, g);
    }
    g.level = 4;
    g.load();
    record(out, g);
    g.tick({.enter = true});
    for (int i = 1; i <= 34; ++i) {
        g.tick({.dx = -1});
        if (i == 20 || i == 34)
            record(out, g);
    }
    g = Game(7);
    g.level = 1;
    g.load();
    g.tick({.enter = true});
    for (int i = 0; i < 9; ++i)
        g.tick({.dx = 1});
    record(out, g);
    g.tick({.aim = at(300, 32), .fire = true});
    record(out, g);
    g.tick({.cycle = true});
    record(out, g);
    return std::fclose(out) == 0 ? 0 : 1;
}
