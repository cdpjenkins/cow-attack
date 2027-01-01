#include "atlas65536.hpp"
#include "game/level.hpp"
#include "field.hpp"
#include "view/actors.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
using namespace cow;
using art = Art<65536>;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            std::fprintf(stderr, "Sprite check line %d: %s\n", __LINE__, #x);                      \
            std::abort();                                                                          \
        }                                                                                          \
    } while (0)

static uint16_t screen[3][width * (hud + height)];
static Canvas<65536> canvas[3];

static void checkBlit() {
    const auto &f = *art::fixture.sample(0, 0);
    CHECK(f.count == 3 && art::fixture.sample(0, 1) == &f && art::fixture.sample(0, 4) == &f);
    CHECK(art::fixture.sample(0, 2) != &f && !art::fixture.sample(2, 0));
    CHECK(art::once.sample(0, 1) && !art::once.sample(0, 2));
    auto mirror = art::fixture.sample(1, 0);
    CHECK(mirror->originX == 2 && mirror->anchorX == 1);
    for (int y : {-2, 0, 10, height - 1, height + 2})
        for (int x : {-3, 0, 10, width - 1, width + 2}) {
            auto &c = canvas[0];
            c.init(screen[0]);
            std::memset(screen[0], 0x55, sizeof screen[0]);
            c.sprite(f, {x, y});
            const int expected[3][4] = {
                {63488, -1, 0, 2016}, {-1, -1, -1, -1}, {2016, 31, 63488, 63488}};
            for (int j = -hud; j < height; ++j)
                for (int i = 0; i < width; ++i) {
                    int a = i - x + 1, b = j - y + 1;
                    int color = j >= 0 && a >= 0 && a < 4 && b >= 0 && b < 3 ? expected[b][a] : -1;
                    CHECK(screen[0][(j + hud) * width + i] == (color < 0 ? 0x5555 : color));
                }
        }
}
// The status bar only draws what has changed. It must match one drawn from scratch.
static void checkStatus() {
    std::srand(2);
    static Game game(7);
    game.phase = Phase::Playing;
    canvas[0].init(screen[0]);
    for (int n = 0; n < 5000; ++n) {
        switch (std::rand() % 6) {
        case 0:
            game.score = std::rand() % 2 ? game.score + 50 : std::rand() % 100000;
            break;
        case 1:
            game.lives = std::rand() % 10;
            break;
        case 2:
            game.saved = std::rand() % 9;
            break;
        case 3:
            game.lost = std::rand() % 9;
            break;
        case 4: {
            const int foes = std::rand() % 2 ? std::rand() % 4 : std::rand() % (maxFoes + 1);
            for (int i = 0; i < maxFoes; ++i)
                game.foes[i].alive = i < foes;
            break;
        }
        case 5:
            // The number in danger only changes along with one of the others.
            game.lost = (game.lost + 1) % 9;
            for (int i = 0, calves = std::rand() % 4; i < maxCalves; ++i)
                game.calves[i].alive = i < calves;
            break;
        }
        if (n % 100 == 0)
            game.level = std::rand() % Game::levelCount();
        canvas[0].render(game);
        canvas[1].init(screen[1]);
        canvas[1].render(game);
        CHECK(!std::memcmp(screen[0], screen[1], width * hud * sizeof(uint16_t)));
    }
}
// Whatever is drawn, restoring must leave a clean field.
static void checkRestore() {
    for (int i = 0; i < 2; ++i) {
        canvas[i].init(screen[i]);
        canvas[i].lay(patchwork());
        canvas[i].restore();
    }
    std::srand(1);
    for (int n = 0; n < 2000; ++n) {
        // Sometimes draw more than it can remember.
        for (int i = n % 100 ? std::rand() % 12 : 300; i > 0; --i) {
            Point pos{std::rand() % 380 - 30, std::rand() % 240 - 30};
            switch (std::rand() % 4) {
            case 0:
                canvas[0].sprite(*art::triangle.sample(0, i), pos);
                break;
            case 1:
                canvas[0].sprite(*art::calf.sample(i % 8, 0), pos);
                break;
            case 2:
                canvas[0].sprite(*art::zombie.sample(i % 8, i), pos);
                break;
            default:
                canvas[0].Surface<65536>::box(pos.x, pos.y, std::rand() % 60, std::rand() % 12,
                                              Ink::Gold);
            }
        }
        canvas[0].restore();
        CHECK(!std::memcmp(screen[0], screen[1], sizeof screen[0]));
        CHECK(!canvas[0].areaCount);
    }
    // The lines around the field, its edges and the grass
    auto pixel = [](int x, int y) { return screen[0][y * width + x]; };
    CHECK(pixel(9, 16) == 0x67f5 && pixel(319, 199) == 0x67f5 && pixel(0, 15) == 0x08eb);
    CHECK(pixel(0, 17) == 0x1acb && pixel(319, 198) == 0x1acb && pixel(1, 17) == 0x126b);
    CHECK(!fieldMistakes<65536>(screen[0], patchwork()));
    CHECK(!tileMistakes<65536>());
}
static void checkBuffers() {
    Game game;
    for (int i = 0; i < 2; ++i)
        canvas[i].init(screen[i]);
    for (int i = 0; i < 80; ++i) {
        game.tick({.dx = 1, .dy = -1, .aim = at(i * 4, i * 2), .fire = true, .enter = i == 0});
        int page = i % 2;
        canvas[2].init(screen[2]);
        for (int n : {page, 2}) {
            canvas[n].render(game);
            canvas[n].sprite(*art::fixture.sample(i % 2, i), {i * 4, i * 2});
            canvas[n].sprite(*art::fixture.sample(0, 0), {i * 4 + 1, i * 2});
        }
        CHECK(!std::memcmp(screen[page], screen[2], sizeof screen[2]));
    }
}
static void checkDirections() {
    auto &c = canvas[0];
    c.init(screen[0]);
    Point centre{100, 100};
    for (int d = 0; d < 8; ++d) {
        auto body = art::walk.sample(d, 0), big = art::big_walk.sample(d, 0);
        CHECK(body && big && big->w == 24 && big->h == 24);
        for (int angle = 0; angle < 32; ++angle) {
            double radians = angle * 3.141592653589793 / 16;
            Point aim{int(2048 * std::sin(radians)), int(-2048 * std::cos(radians))};
            CHECK(heading(aim, 32) == angle);
            if (angle % 4 == 0)
                CHECK(heading(aim, 8) == angle / 4);
            Point tip = drawRider(c, centre, *body, art::plasma, aim);
            CHECK(screen[0][(tip.y + hud) * width + tip.x] == 0xdfff);
            tip = drawRider(c, centre, *big, art::big_plasma, aim);
            CHECK(screen[0][(tip.y + hud) * width + tip.x] == 0xdfff);
            tip = drawRider(c, centre, *big, art::big_laser, aim);
            CHECK(screen[0][(tip.y + hud) * width + tip.x] == 0xfb12);
        }
    }
    // A different pivot and muzzle must work without changing the body.
    Frame<65536> frames[8];
    for (auto &frame : frames)
        frame = *art::fixture.sample(0, 0);
    Clip<Frame<65536>> other{frames, 8, 1, 1, true};
    auto body = art::idle.sample(4, 0);
    auto tip = drawRider(c, centre, *body, other, {1, 0});
    CHECK(tip.x == 101 && tip.y == 98);
    Game game;
    game.tick({.enter = true});
    game.tick({.dx = -1, .dy = -1});
    CHECK(game.walking && heading(game.facing, 8) == 7);
    game.tick({});
    CHECK(!game.walking && heading(game.facing, 8) == 7);
}
static void checkHerd() {
    for (int level = 0; level < 3; ++level) {
        Game g(7);
        g.level = level;
        g.load();
        auto &c = canvas[0];
        c.init(screen[0]);
        c.render(g);
        // Each Rustler's warning must survive the Ready panel.
        if (level == levelNamed("Split Herd"))
            for (int i : {2, 3}) {
                Point p = g.targetCalf(g.foes[i])->pos.pixels();
                CHECK(screen[0][(p.y + hud - 13) * width + p.x] == 0xcaff);
            }
        if (level == levelNamed("Off the Lead")) {
            for (const auto &dog : g.foes) {
                if (!dog.alive)
                    continue;
                const auto *target = g.targetCalf(dog);
                CHECK(target);
                auto p = target->pos.pixels();
                CHECK(screen[0][(p.y + hud - 13) * width + p.x] == 0xfe67);
            }
        }
        g.tick({.enter = true});
        for (auto &calf : g.calves)
            calf.pos = g.player;
        g.tick({});
        c.render(g);
        CHECK(g.saved == 3 + level && !g.exposed());
        for (auto &f : g.foes)
            CHECK(!g.targetCalf(f));
        canvas[1].init(screen[1]);
        canvas[1].render(g);
        CHECK(!std::memcmp(screen[0], screen[1], sizeof screen[0]));
    }
}
// He is big for as long as the tea lasts, flickers while changing size and
// blinks while nothing can hurt him.
static void checkSize() {
    Game g;
    g.tick({.enter = true});
    auto pixels = [&] {
        Game bare = g;
        // Hide Mr Cow and the bar beneath him, but keep everything else.
        bare.phase = Phase::Playing;
        bare.tea = 0;
        bare.resized = UINT32_MAX;
        bare.safe = 1;
        Game shown = g;
        canvas[0].init(screen[0]);
        canvas[1].init(screen[1]);
        canvas[0].render(shown);
        canvas[1].render(bare);
        Point p = g.player.pixels();
        int n = 0;
        for (int y = p.y - 12; y < p.y + 12; ++y)
            for (int x = p.x - 12; x < p.x + 12; ++x)
                n += screen[0][(y + hud) * width + x] != screen[1][(y + hud) * width + x];
        return n;
    };
    const int small = pixels();
    g.tea = teaTicks;
    const int large = pixels();
    CHECK(small > 100 && large > 2 * small - 40);
    int changes = 0;
    for (unsigned age = 0; age < resizeTicks; ++age) {
        g.resized = age;
        changes += pixels() < large;
    }
    CHECK(changes == int(resizeTicks) / 2);
    g.tea = 0;
    g.resized = resizeTicks;
    int hidden = 0;
    for (g.safe = 1; g.safe <= 12; ++g.safe)
        hidden += !pixels();
    CHECK(hidden == 6);
    // He must not vanish if the field is cleared in the middle of a blink.
    g.safe = 1;
    g.phase = Phase::Clear;
    canvas[0].init(screen[0]);
    canvas[1].init(screen[1]);
    canvas[0].render(g);
    g.safe = 0;
    canvas[1].render(g);
    CHECK(!std::memcmp(screen[0], screen[1], sizeof screen[0]));
}
static void checkEffects() {
    Game g;
    g.tick({.enter = true});
    g.foes[0].pos = g.player;
    g.tick({.fire = true});
    CHECK(g.blasts[0].age == 0 && !g.foes[0].alive && g.flashAge == 0);
    // Isolate the blast from the cow and compare against a frame without it.
    g.blasts[0].pos = at(52, 92);
    Game plain = g;
    plain.blasts[0] = {};
    canvas[0].init(screen[0]);
    canvas[1].init(screen[1]);
    for (int i = 0; i < 12; ++i) {
        canvas[0].render(g);
        canvas[1].render(plain);
        CHECK(std::memcmp(screen[0], screen[1], sizeof screen[0]) != 0);
        plain.tick({});
        CHECK(art::explosion.sample(0, g.blasts[0].age));
        g.tick({});
    }
    CHECK(!art::explosion.sample(0, g.blasts[0].age));
    canvas[0].render(g);
    canvas[1].render(plain);
    CHECK(!std::memcmp(screen[0], screen[1], sizeof screen[0]));
    g.player = at(22, 22);
    g.foes[1].pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Ready && !g.death.age && g.death.pos.x == 22 * scale);
    CHECK(g.blasts[0].age == UINT32_MAX && g.flashAge == UINT32_MAX);
    canvas[0].init(screen[0]);
    for (int i = 0; i < 18; ++i) {
        canvas[0].render(g);
        canvas[1].init(screen[1]);
        canvas[1].render(g);
        CHECK(!std::memcmp(screen[0], screen[1], sizeof screen[0]));
        g.tick({});
    }
    g.tick({.enter = true});
    g.foes[1].pos = g.player;
    g.tick({});
    g.tick({.enter = true});
    CHECK(g.phase == Phase::Playing && g.death.age == UINT32_MAX);
}

// A triangle must look the same as the pieces that take its place.
static void checkPieces() {
    const Point centre{100, 100};
    for (unsigned age = 0; age < 32; ++age)
        for (int offset : {8, 4}) {
            for (int i = 0; i < 2; ++i) {
                canvas[i].init(screen[i]);
                std::memset(screen[i], 0x55, sizeof screen[i]);
            }
            const auto &whole = offset == 8 ? art::triangle : art::fragment;
            const auto &piece = offset == 8 ? art::fragment : art::shard;
            canvas[0].sprite(*whole.sample(0, age), centre);
            for (Point d : {Point{0, -offset}, Point{-offset, offset}, Point{offset, offset}})
                canvas[1].sprite(*piece.sample(0, age), centre + d);
            CHECK(!std::memcmp(screen[0], screen[1], sizeof screen[0]));
        }
}

static void checkKeyed() {
    auto &c = canvas[0];
    c.init(screen[0]);
    auto &bolt = *art::bolt.sample(0, 0);
    CHECK(!bolt.runs);
    std::memset(screen[0], 0x55, sizeof screen[0]);
    for (int x : {0, width - 1})
        for (int y : {0, height - 1})
            c.sprite(bolt, {x, y});
    CHECK(screen[0][hud * width] == 0xdfff);
    CHECK(screen[0][hud * width + width + 1] == 0x5555);
    for (int i = 0; i < hud * width; ++i)
        CHECK(screen[0][i] == 0x5555);
}
int main() {
    checkKeyed();
    checkPieces();
    checkSize();
    checkEffects();
    checkHerd();
    checkDirections();
    checkBlit();
    checkStatus();
    checkRestore();
    checkBuffers();
}
