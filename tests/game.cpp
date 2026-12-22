#include "view/view.hpp"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
using namespace cow;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x);                            \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while (0)
static Game playing() {
    Game g;
    g.tick({.enter = true});
    return g;
}
static void checkWarnings() {
    Game g;
    g.level = 1;
    g.load();
    CHECK(!g.targetCalf(g.foes[0]));
    CHECK(g.targetCalf(g.foes[2]) == &g.calves[2]);
    CHECK(g.targetCalf(g.foes[3]) == &g.calves[3]);
    auto &rustler = g.foes[2];
    rustler.pos = at(160, 60);
    g.calves[2].alive = g.calves[3].alive = false;
    CHECK(g.targetCalf(rustler) == &g.calves[0]);
    g.calves[0].alive = false;
    CHECK(g.targetCalf(rustler) == &g.calves[1]);
    rustler.alive = false;
    CHECK(!g.targetCalf(rustler));
    rustler.alive = true;
    g.calves[1].alive = false;
    CHECK(!g.targetCalf(rustler));
}

static void checkMarkers() {
    Game g = playing();
    g.foes[0].pos = g.calves[0].pos;
    g.calves[1].pos = g.player;
    g.tick({});
    CHECK(g.effects[0].ticks && !g.effects[0].saved);
    CHECK(g.effects[1].ticks && g.effects[1].saved);
    for (auto &f : g.foes)
        f.alive = false;
    g.calves[2].pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Clear && g.effects[2].ticks);
    for (int i = 0; i < 15; ++i)
        g.tick({});
    for (const auto &effect : g.effects)
        CHECK(!effect.ticks);
    CHECK(g.phase == Phase::Clear && g.saved == 2 && g.lost == 1 && g.score == 500);
}

static void checkFinalObjectives() {
    for (bool rescueFirst : {false, true}) {
        Game g = playing();
        for (int i = 0; i < 2; ++i) {
            g.calves[i].pos = g.player;
            g.foes[i].alive = false;
        }
        g.foes[2].pos = at(178, 92);
        if (rescueFirst)
            g.calves[2].pos = g.player;
        g.tick({.fire = !rescueFirst});
        g.tick({});
        CHECK(g.phase == Phase::Playing);
        CHECK(g.enemies() == int(rescueFirst) && g.exposed() == int(!rescueFirst));
        if (!rescueFirst)
            g.calves[2].pos = g.player;
        g.tick({.fire = rescueFirst});
        g.tick({});
        CHECK(g.phase == Phase::Clear && g.score == 1850 && g.lives == 3);
    }
}

int main() {
    checkFinalObjectives();
    checkWarnings();
    checkMarkers();
    Game g = playing();
    g.tick({.dx = 1, .dy = 1, .aim = at(0, 0), .fire = true});
    CHECK(g.player.x > 160 * scale && g.shots[0].velocity.x < 0);
    CHECK(g.calves[0].pos.x != 90 * scale || g.calves[0].pos.y != 80 * scale);
    auto p = g.calves[0].pos;
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.lives == 2 && g.phase == Phase::Ready);
    g.tick({.enter = true});
    g.tick({});
    CHECK(g.calves[0].pos.x == p.x && g.calves[0].pos.y == p.y);
    g = playing();
    g.foes[0].pos = g.player;
    g.tick({.fire = true});
    CHECK(g.lives == 3 && g.enemies() == 2 && g.score == 100);
    g = playing();
    g.calves[0].pos = at(168, 92);
    g.foes[0].rustler = true;
    g.foes[0].pos = at(176, 92);
    g.tick({});
    CHECK(g.saved == 1 && g.lost == 0);
    g = playing();
    for (int i = 0; i < 3; ++i)
        g.foes[i].pos = g.calves[i].pos;
    g.tick({});
    CHECK(g.lost == 3 && !g.exposed() && g.lives == 3);
    for (auto &f : g.foes)
        f.alive = false;
    g.tick({});
    CHECK(g.phase == Phase::Clear && g.score == 0);
    g = playing();
    for (auto &f : g.foes)
        f.alive = false;
    g.tick({});
    CHECK(g.phase == Phase::Playing);
    for (auto &c : g.calves)
        c.pos = g.player;
    g.tick({});
    g.tick({});
    CHECK(g.score == 1750 && g.phase == Phase::Clear);
    g.tick({.enter = true});
    CHECK(g.level == 1 && g.exposed() == 4 && g.enemies() == 4);
    g.tick({.enter = true});
    g.calves[0].pos = g.player;
    g.tick({});
    CHECK(g.score == 2000 && g.foes[2].velocity.x > 0);
    for (int i = 0; i < 3; ++i) {
        g.foes[0].pos = g.player;
        g.tick({});
        CHECK(g.score == 1750 && g.exposed() == 4);
        if (i < 2)
            g.tick({.enter = true});
    }
    CHECK(g.phase == Phase::Over);
    g.tick({.enter = true});
    CHECK(g.level == 0 && g.lives == 3 && !g.score);
    g.level = 1;
    g.load();
    g.tick({.enter = true});
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Victory && g.score == 2000);
    g.tick({.enter = true});
    CHECK(g.level == 0 && g.phase == Phase::Ready);
    g = playing();
    for (auto &f : g.foes)
        f.alive = false;
    static uint16_t pixels[64000];
    Canvas canvas;
    canvas.init(pixels);
    for (int i = 0; i < 5000; ++i) {
        g.tick({});
        CHECK(g.saved + g.lost + g.exposed() == 3);
        for (auto &c : g.calves)
            if (c.alive)
                CHECK(c.pos.x >= 4 * scale && c.pos.x <= 316 * scale && c.pos.y >= 4 * scale &&
                      c.pos.y <= 180 * scale);
        if (!(i % 25))
            canvas.render(g);
    }
}
