// Check the bitplane renderers against a plain pixel-by-pixel model and
// against the true-colour renderer.
#include "atlas16.hpp"
#include "atlas256.hpp"
#include "beam.hpp"
#include "field.hpp"
#include "scenes.hpp"
#include "view/decode.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
using namespace cow;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            std::fprintf(stderr, "Colour check line %d: %s\n", __LINE__, #x);                      \
            std::abort();                                                                          \
        }                                                                                          \
    } while (0)

constexpr int area = width * screenHeight;

template <int Colours> struct Planar {
    using art = Art<Colours>;
    static constexpr int planes = Surface<Colours>::planes, words = Surface<Colours>::words;
    static inline Canvas<Colours> canvas[3];
    static inline uint16_t screen[3][words];
    static inline uint8_t before[area], after[area];

    // Compare every pixel with the artwork, for each shift and screen edge.
    static void checkSprite(const Frame<Colours> &f) {
        auto &c = canvas[0];
        for (int y : {-20, -5, 0, 77, height - 3, height + 20})
            for (int n = 0; n < 108; ++n) {
                int x = n < 52 ? n - 36 : n < 68 ? 100 + n : width - 104 + n;
                c.init(screen[0]);
                for (int i = 0; i < words; ++i)
                    screen[0][i] = i * 40503u >> 3;
                decode<Colours>(screen[0], before);
                c.sprite(f, {x, y});
                decode<Colours>(screen[0], after);
                for (int j = 0; j < screenHeight; ++j)
                    for (int i = 0; i < width; ++i) {
                        int u = i - x + f.originX, v = j - hud - y + f.originY;
                        int expected = before[j * width + i];
                        if (j >= hud && u >= 0 && u < f.w && v >= 0 && v < f.h) {
                            auto row = f.rows + (u / 16 * f.h + v) * (planes + 1);
                            int bit = 15 - u % 16;
                            if (row[0] >> bit & 1) {
                                expected = 0;
                                for (int p = 0; p < planes; ++p)
                                    expected |= (row[p + 1] >> bit & 1) << p;
                            }
                        }
                        CHECK(after[j * width + i] == expected);
                    }
            }
    }
    static void checkBox() {
        auto &c = canvas[0];
        std::srand(1);
        for (int n = 0; n < 500; ++n) {
            int x = std::rand() % 360 - 20, y = std::rand() % 240 - 20;
            int w = std::rand() % (n % 2 ? 60 : 5), h = std::rand() % 12;
            Ink ink = Ink(n % int(Ink::Count));
            c.init(screen[0]);
            for (int i = 0; i < words; ++i)
                screen[0][i] = i * 40503u >> 3;
            decode<Colours>(screen[0], before);
            c.Surface<Colours>::box(x, y, w, h, ink);
            decode<Colours>(screen[0], after);
            for (int j = 0; j < screenHeight; ++j)
                for (int i = 0; i < width; ++i) {
                    bool inside = i >= x && i < x + w && j >= y && j < y + h;
                    CHECK(after[j * width + i] ==
                          (inside ? art::inks[int(ink)] : before[j * width + i]));
                }
        }
    }
    static void checkBeam() {
        static uint16_t clean[words];
        for (int i = 0; i < 2; ++i) {
            canvas[i].init(screen[i]);
            canvas[i].lay(patchwork());
            canvas[i].restore();
        }
        Surface<Colours> &quick = canvas[0], &slow = canvas[1];
        std::memcpy(clean, screen[0], sizeof clean);
        for (int n = 0; n < 5000; ++n) {
            const TestBeam b(n);
            quick.beam(Line(b.from, b.to), Ink::White, Ink::Pink, b.glowing);
            boxBeam(slow, b.from, b.to, Ink::White, Ink::Pink, b.glowing);
            CHECK(!std::memcmp(screen[0], screen[1], sizeof clean));
            quick.restore();
            slow.restore();
            CHECK(!std::memcmp(screen[0], clean, sizeof clean));
        }
    }
    // Two alternating buffers must match one that is always redrawn in full.
    static void checkBuffers() {
        for (int level = 0; level < Game::levelCount(); ++level) {
            Game game(7);
            game.level = level;
            game.load();
            canvas[0].init(screen[0]);
            canvas[1].init(screen[1]);
            for (int i = 0; i < 200; ++i) {
                game.tick({.dx = i % 60 < 30 ? 1 : -1, .dy = i % 80 < 40 ? -1 : 1,
                           .aim = at(i * 7 % width, i * 5 % height), .fire = true,
                           .enter = i % 40 == 5});
                canvas[i % 2].render(game);
                canvas[2].init(screen[2]);
                canvas[2].render(game);
                CHECK(!std::memcmp(screen[i % 2], screen[2], sizeof screen[2]));
            }
        }
    }
    static void check() {
        checkSprite(*art::walk.sample(2, 1));
        checkSprite(*art::big_walk.sample(5, 1));
        checkSprite(*art::big_laser.sample(9, 0));
        checkSprite(*art::dog.sample(1, 0));
        checkSprite(*art::mandelbrot.sample(0, 0));
        checkSprite(*art::triangle.sample(0, 0));
        checkSprite(*art::fragment.sample(0, 5));
        checkSprite(*art::shard.sample(0, 9));
        checkSprite(*art::calf.sample(5, 0));
        checkSprite(*art::zombie.sample(3, 0));
        checkSprite(*art::zombie_calf.sample(6, 0));
        checkSprite(*art::can_launched.sample(7, 0));
        checkSprite(*art::bolt.sample(0, 0));
        checkSprite(*art::fixture.sample(1, 0));
        // Noise covers every column of wide artwork, including a partial strip.
        for (int w : {17, 27, 32}) {
            static uint16_t noise[2 * 21 * (planes + 1)];
            for (int i = 0; i < 2 * 21 * (planes + 1); ++i) {
                noise[i] = (i + 1) * 40503u >> 5;
                if (i >= 21 * (planes + 1)) // Nothing lies beyond the right edge.
                    noise[i] &= 0xffff << (32 - w);
            }
            checkSprite({{13, 10, 0, 0, uint8_t(w), 21}, noise});
        }
        checkBox();
        checkBeam();
        CHECK(!tileMistakes<Colours>());
        checkBuffers();
    }
};

// The 256-colour palette holds every colour in the game, so nothing may change.
static void checkExactColours() {
    static Canvas<65536> reference;
    static Canvas<256> canvas;
    static uint16_t expected[area], screen[Surface<256>::words];
    static uint8_t indices[area];
    reference.init(expected);
    canvas.init(screen);
    auto palette = Surface<256>::palette();
    showScenes([&](const Game &game) {
        reference.render(game);
        canvas.render(game);
        decode<256>(screen, indices);
        for (int i = 0; i < area; ++i) {
            uint32_t c = palette[indices[i]];
            CHECK(expected[i] == ((c >> 19 & 31) << 11 | (c >> 10 & 63) << 5 | (c >> 3 & 31)));
        }
    });
}

int main() {
    CHECK(Surface<256>::words * sizeof(uint16_t) == 64000);
    CHECK(Surface<16>::words * sizeof(uint16_t) == 32000);
    CHECK(Surface<256>::palette()[0] == 0);
    CHECK(Surface<16>::palette()[0] == 0);
    checkExactColours();
    Planar<256>::check();
    Planar<16>::check();
}
