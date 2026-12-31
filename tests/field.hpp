#pragma once
#include "view/view.hpp"
#include <string.h>

namespace cow {
// Every kind of tile in a pattern with no regular columns or rows. Each version
// differs from the next in every tile.
inline Field patchwork(int version = 0) {
    Field field;
    for (int i = 0; i < tileCount; ++i)
        field.tiles[i] = Tile((i + i / tileColumns * 2 + version) % int(Tile::Count));
    return field;
}

template <int Colours> int pixelAt(const uint16_t *screen, int x, int y) {
    constexpr int stride = Surface<Colours>::words / screenHeight;
    if constexpr (Colours == 65536) {
        return screen[y * stride + x];
    } else {
        constexpr int planes = Surface<Colours>::planes;
        int colour = 0;
        for (int p = 0; p < planes; ++p)
            colour |= (screen[y * stride + x / 16 * planes + p] >> (15 - x % 16) & 1) << p;
        return colour;
    }
}

// Compare the empty field with the artwork, one pixel at a time.
template <int Colours> int fieldMistakes(const uint16_t *screen, const Field &field) {
    using art = Art<Colours>;
    constexpr int across = Surface<Colours>::words / screenHeight / tileColumns;
    int mistakes = 0;
    for (int y = 0; y < screenHeight; ++y)
        for (int x = 0; x < width; ++x) {
            const int v = y - hud;
            int expected;
            if (v < 0) {
                expected = art::inks[int(Ink::Panel)];
            } else if (v == 0 || v == height - 1) {
                expected = art::inks[int(Ink::Mint)];
            } else if (x == 0 || x == width - 1) {
                expected = art::inks[int(Ink::Blade)];
            } else {
                const Tile kind = field.tiles[v / tileSize * tileColumns + x / tileSize];
                const uint16_t *row = art::tiles + (int(kind) * tileSize + v % tileSize) * across;
                if constexpr (Colours == 65536) {
                    expected = row[x % tileSize];
                } else {
                    expected = 0;
                    for (int p = 0; p < across; ++p)
                        expected |= (row[p] >> (15 - x % tileSize) & 1) << p;
                }
            }
            mistakes += pixelAt<Colours>(screen, x, y) != expected;
        }
    return mistakes;
}

// Lay fields on two pages in turn, then change tiles during play. An STE is too
// slow for the usual number of each.
template <int Colours> int tileMistakes(int fields = 12, int frames = 300) {
    static Canvas<Colours> pages[2], fresh;
    static uint16_t screens[2][Surface<Colours>::words], expected[Surface<Colours>::words];
    int mistakes = 0;
    for (int i = 0; i < 2; ++i)
        pages[i].init(screens[i]);
    for (int i = 0; i < fields; ++i) {
        const Field field = patchwork(i / 2);
        pages[i % 2].lay(field);
        pages[i % 2].restore();
        mistakes += fieldMistakes<Colours>(screens[i % 2], field);
    }
    static Game game;
    game = Game(7);
    game.tick({.enter = true});
    uint32_t seed = 1;
    int unsettled = 0, compared = 0;
    for (int i = 0; i < frames; ++i) {
        game.tick({.dx = i % 60 < 30 ? 1 : -1, .dy = i % 80 < 40 ? -1 : 1,
                   .aim = at(i * 7 % width, i * 5 % height), .fire = true, .enter = i % 40 == 5});
        // Sometimes none, sometimes several, and once in a while all of them
        for (int n = i % 4; n; --n) {
            seed = seed * 1664525 + 1013904223;
            Tile &tile = game.field.tiles[(seed >> 16) % tileCount];
            tile = Tile((int(tile) + 1) % int(Tile::Count));
        }
        if (i % 50 == 30)
            game.field = patchwork(i / 50);
        pages[i % 2].render(game);
        // A whole new field takes a few frames to appear.
        const bool settled = !memcmp(&pages[i % 2].shown, &game.field, sizeof game.field);
        unsettled = settled ? 0 : unsettled + 1;
        mistakes += unsettled > 2 * (tileCount / pages[0].tilesPerFrame);
        if (unsettled)
            continue;
        fresh.init(expected);
        fresh.render(game);
        mistakes += memcmp(screens[i % 2], expected, sizeof expected) != 0;
        ++compared;
    }
    // Laying two whole fields can take half of the shortest run.
    mistakes += compared < frames / 3;
    return mistakes;
}
} // namespace cow
