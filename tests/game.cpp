#include "game/level.hpp"
#include "game/movement.hpp"
#include "view/view.hpp"
#include <cstdio>
#include <cstring>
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
// Whether something of this radius is clear of the hedges.
static bool within(Point p, int radius) {
    return p.x >= (16 + radius) * scale && p.x <= (304 - radius) * scale &&
           p.y >= (16 + radius) * scale && p.y <= (176 - radius) * scale;
}
static Game playing() {
    Game g;
    g.tick({.enter = true});
    return g;
}
static void checkWarnings() {
    Game g;
    g.level = levelNamed("Split Herd");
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

// Shots keep their 200 pixels per second however close the crosshair is.
static void checkPointBlankAim() {
    constexpr int step = 200 * scale / hz;
    for (Point offset : {Point{16, 16}, Point{32, 16}, Point{-48, 16}, Point{0, -16},
                         Point{256, 256}, Point{at(150, 80)}}) {
        Game g = playing();
        Point p = g.player;
        g.tick({.aim = p + offset, .fire = true});
        auto [x, y] = g.shots[0].velocity;
        CHECK(g.shots[0].active);
        // Integer rounding may miss the exact speed by a fraction of a percent.
        long long error = x * x + y * y - step * step;
        CHECK(std::llabs(error) * 1000 <= step * step * 4LL);
        // Point towards the crosshair: matching signs and parallel within 1%.
        CHECK((x > 0) == (offset.x > 0) && (x < 0) == (offset.x < 0));
        CHECK((y > 0) == (offset.y > 0) && (y < 0) == (offset.y < 0));
        long long cross = 1LL * x * offset.y - 1LL * y * offset.x;
        long long bound = 1LL * (std::abs(x) + std::abs(y)) * (std::abs(offset.x) + std::abs(offset.y));
        CHECK(std::llabs(cross) * 100 <= bound);
    }
}

static void checkShotRange() {
    constexpr int ticks = plasmaRange * hz / plasmaSpeed;
    for (Point aim : {at(310, 92), at(245, 177)}) {
        Game g = playing();
        for (auto &f : g.foes)
            f.alive = false;
        Point start = g.player;
        g.tick({.aim = aim, .fire = true});
        for (int i = 1; i < ticks; ++i) {
            CHECK(g.shots[0].active);
            g.tick({.dx = -1});
        }
        CHECK(!g.shots[0].active);
        Point d = g.shots[0].pos - start;
        long long squared = 1LL * d.x * d.x + 1LL * d.y * d.y;
        CHECK(std::llabs(squared - 1LL * plasmaRange * plasmaRange * scale * scale) <
              2LL * plasmaRange * scale * scale);
    }
    // A resting snake and the shot have a combined contact radius of seven pixels.
    for (int gap : {7, 8}) {
        Game g = playing();
        auto &target = g.foes[0];
        target.type = FoeType::Snake;
        target.snake.state = SnakeState::Eating;
        target.pos = g.player + at(plasmaRange + gap, 0);
        g.tick({.aim = target.pos, .fire = true});
        for (int i = 1; i < ticks - 1; ++i)
            g.tick({});
        CHECK(target.alive);
        g.tick({});
        CHECK(target.alive == (gap == 8));
        CHECK(!g.shots[0].active);
    }
}

static void checkDogs() {
    Game g;
    g.level = levelNamed("Off the Lead");
    g.load();
    for (const auto &foe : g.foes)
        CHECK(!foe.alive || foe.type == FoeType::Dog);
    g.tick({.enter = true});
    auto &dog = g.foes[0];
    g.foes[1].alive = g.foes[2].alive = false;
    dog.pos = at(100, 92);
    g.calves[0].pos = at(136, 92);
    CHECK(g.targetCalf(dog) == &g.calves[0]);
    g.tick({});
    CHECK(!dog.fleeing && dog.velocity.x > 350 && dog.gait == 1);
    dog.pos = at(112, 92);
    g.tick({});
    CHECK(dog.fleeing && dog.velocity.x == -65 * scale / hz && !g.targetCalf(dog) && dog.gait == 3);
    dog.pos = at(88, 92);
    g.tick({});
    CHECK(dog.fleeing);
    g.tick({});
    CHECK(!dog.fleeing && g.targetCalf(dog));
    dog.pos = g.calves[2].pos;
    g.tick({});
    CHECK(g.lost == 1 && !g.calves[2].alive && dog.alive);
    for (auto &calf : g.calves)
        calf.alive = false;
    dog.pos = at(24, 24);
    g.tick({});
    CHECK(dog.wanderTicks > 0 && !dog.fleeing);
    for (int i = 0; i < 600; ++i) {
        g.tick({});
        CHECK(within(dog.pos, 6));
    }
    dog.pos = at(200, 92);
    g.tick({});
    CHECK(dog.fleeing && dog.velocity.x > 0);
    dog.pos = at(172, 92);
    g.tick({});
    CHECK(g.lives == 2 && g.phase == Phase::Ready && g.level == 2);
    CHECK(!dog.fleeing && !dog.wanderTicks && g.enemies() == 3);
    g.tick({.enter = true});
    dog.pos = g.player;
    g.tick({.fire = true});
    CHECK(g.score == 150 && !dog.alive && g.lives == 2);
}

static void testGrass() {
    Game g;
    g.level = levelNamed("Lunch Break");
    g.load();
    g.tick({.enter = true});
    g.player = g.grass.pos + at(11, 0);
    Game start = g;
    g.tick({.fire = true});
    CHECK(!g.grass.available && g.grazing == hz && !g.shots[0].active);
    Point stopped = g.player;
    for (int i = 1; i < hz; ++i) {
        g.tick({.dx = 1, .dy = -1, .fire = true});
        CHECK(g.grazing == hz - i && g.lives == 3 && !g.walking && !g.shots[0].active);
        CHECK(g.player.x == stopped.x && g.player.y == stopped.y);
    }
    Game interrupted = start;
    for (int i = 0; i < hz - 1; ++i)
        interrupted.tick({});
    interrupted.foes[0].pos = stopped;
    // Contact just before finishing costs a life and consumes the grass.
    CHECK(interrupted.grazing == 2);
    interrupted.tick({});
    CHECK(interrupted.phase == Phase::Ready && interrupted.lives == 2);
    CHECK(!interrupted.grass.available && !interrupted.grazing);
    g.tick({.dx = 1, .fire = true});
    CHECK(g.lives == 4 && !g.grazing && g.player.x > stopped.x && g.shots[0].active);
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Ready && g.lives == 3 && !g.grass.available);

    g = start;
    g.lives = maxLives;
    g.tick({.dx = -1, .fire = true});
    CHECK(g.grass.available && !g.grazing && g.walking && g.shots[0].active);
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Ready && g.grass.available && g.lives == maxLives - 1);
}
static void checkWeapons() {
    Game g = playing();
    g.tick({.cycle = true});
    CHECK(g.arsenal.selected == Weapon::Plasma && !g.pickup.available());
    for (const char *name : {"Split Herd", "Off the Lead", "Lunch Break"}) {
        g.level = levelNamed(name);
        g.load();
        CHECK(g.pickup.available() && g.pickup.weapon == Weapon::Laser);
    }
    g.tick({.enter = true});
    g.player = g.pickup.pos;
    g.tick({});
    CHECK(!g.pickup.available() && g.arsenal.selected == Weapon::Laser);
    g.tick({.aim = at(319, 92), .fire = true, .cycle = true});
    CHECK(g.arsenal.selected == Weapon::Plasma && g.shots[0].active);
    g.tick({.fire = true, .cycle = true});
    CHECK(g.arsenal.selected == Weapon::Laser && g.shots[0].active && !g.beam.ticks);
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Ready && g.arsenal.selected == Weapon::Laser);
    CHECK(!g.pickup.available() && !g.shots[0].active);
    g.tick({.enter = true});
    g.player = at(100, 92);
    auto snake = [&](int slot, int x, int y) {
        auto &f = g.foes[slot];
        f = {g.player + at(x, y), {}, FoeType::Snake, true};
        f.snake.state = SnakeState::Eating;
    };
    snake(0, 30, 0);
    snake(1, 70, 0);
    snake(2, laserRange, 0);
    snake(3, laserRange + 8, 0);
    snake(4, 50, 8);
    g.calves[0].pos = g.player + at(16, 0);
    g.tick({.aim = at(310, 92), .fire = true});
    CHECK(g.enemies() == 2 && g.score == 600 && g.calves[0].alive);
    CHECK(g.foes[3].alive && g.foes[4].alive && (g.sounds & LaserPulse));
    CHECK(g.beam.end.x == g.player.x + laserRange * scale);
    snake(4, 50, 0);
    g.tick({.fire = true});
    CHECK(g.beam.ticks && g.foes[4].alive && !(g.sounds & LaserPulse));
    g.phase = Phase::Over;
    g.tick({.enter = true});
    CHECK(g.arsenal.selected == Weapon::Plasma && !g.arsenal.owned[int(Weapon::Laser)]);
}

static void checkTea() {
    Game g = playing();
    g.cup = {g.player + at(14, 0), true};
    g.tick({.dx = 1});
    CHECK(!g.cup.available && g.tea == teaTicks && (g.sounds & Slurp));
    // Tea starts working on the next step and lasts eight seconds.
    for (auto &f : g.foes)
        f.alive = false;
    int x = g.player.x;
    g.tick({.dx = -1});
    CHECK(x - g.player.x == 104 * scale / hz);
    for (int i = 1; i < teaTicks; ++i)
        g.tick({});
    CHECK(!g.tea);
    x = g.player.x;
    g.tick({.dx = 1});
    CHECK(g.player.x - x == 80 * scale / hz);

    // Plasma does one point of damage and the laser two. Tea doubles both.
    for (Weapon weapon : {Weapon::Plasma, Weapon::Laser})
        for (bool strong : {false, true}) {
            g = playing();
            g.arsenal.selected = weapon;
            g.tea = strong ? teaTicks : 0;
            auto &f = g.foes[0];
            g.foes[1].alive = g.foes[2].alive = false;
            f = {g.player + at(40, 0), {}, FoeType::Snake, true};
            f.snake.state = SnakeState::Eating;
            f.health = 5;
            g.tick({.aim = at(300, 92), .fire = true});
            for (int i = 0; i < 4; ++i) {
                CHECK(f.health == 5 || f.hurt < 5);
                g.tick({.aim = at(300, 92)});
            }
            int harm = (weapon == Weapon::Laser ? 2 : 1) * (strong ? 2 : 1);
            CHECK(f.alive && f.health == 5 - harm && !g.score && !g.shots[0].active);
            f.health = harm;
            g.cooldown = 0;
            g.tick({.aim = at(300, 92), .fire = true});
            for (int i = 0; i < 4; ++i)
                g.tick({.aim = at(300, 92)});
            CHECK(!f.alive && g.score == 200);
        }

    // A shot keeps the strength it was fired with.
    g = playing();
    g.tea = 2;
    g.tick({.fire = true});
    g.tick({});
    CHECK(!g.tea && g.shots[0].strong);

    // Drinking makes him bigger until the tea runs out.
    g = playing();
    CHECK(g.girth() == 6 && g.resized == UINT32_MAX);
    g.cup = {g.player, true};
    g.tick({});
    CHECK(g.girth() == 8 && !g.resized && (g.sounds & Grow));
    g.foes[0].alive = g.foes[1].alive = g.foes[2].alive = false;
    for (int i = 1; i < teaTicks; ++i) {
        g.tick({.dx = -1});
        CHECK(g.girth() == 8 && !(g.sounds & Shrink));
    }
    CHECK(g.player.x == 24 * scale);
    g.tick({.dx = -1});
    CHECK(g.girth() == 6 && !g.resized && g.sounds == Shrink && !g.safe && g.lives == 3);

    // His larger body touches things sooner.
    for (bool big : {false, true}) {
        g = playing();
        g.tea = big ? teaTicks : 0;
        g.calves[0] = {g.player + at(11, 0), {}, 50, true};
        g.tick({});
        CHECK(g.saved == big);
    }

    // Growing beside a hedge moves him clear of it at once.
    {
        Game g;
        g.tick({.enter = true});
        for (auto &foe : g.foes)
            foe.alive = false;
        g.player = clear(at(0, 92), 6);
        g.cup = {g.player, true};
        g.tick({});
        CHECK(g.tea && !blockedAcross(g.player.x, g.girth()));
    }
    // The first hit costs the tea, not a life. He then has a second to escape.
    for (bool shrapnel : {false, true}) {
        g = playing();
        g.foes[1].alive = g.foes[2].alive = false;
        g.tea = 50;
        if (shrapnel) {
            g.foes[0].alive = false;
            g.shrapnel[0] = {g.player, {}, 40};
        } else
            g.foes[0].pos = g.player;
        g.tick({});
        CHECK(g.phase == Phase::Playing && g.lives == 3 && !g.tea && g.girth() == 6);
        CHECK(!g.resized && (g.sounds & (Wound | Shrink)) == (Wound | Shrink));
        for (int i = 1; i < safeTicks; ++i) {
            g.tick({});
            CHECK(g.lives == 3 && g.phase == Phase::Playing);
        }
        g.tick({});
        CHECK(g.lives == 2 && g.phase == Phase::Ready && !g.safe && g.resized == UINT32_MAX);
    }

    // Without tea, a hit is still fatal.
    g = playing();
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Ready && g.lives == 2);
}

// One sheep at the given offset from Mr Cow, about to be shot dead.
static Game sheepAt(Point offset, int health = 1) {
    Game g = playing();
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.pos = at(20, 20);
    g.foes[0] = {g.player + offset, {}, FoeType::Sheep, true};
    g.foes[0].health = health;
    g.shots[0] = {g.foes[0].pos, at(1, 0), true};
    return g;
}
static int flying(const Game &g) {
    int n = 0;
    for (auto &piece : g.shrapnel)
        n += piece.ticksLeft > 0;
    return n;
}
static void checkSheep() {
    // Three hits to kill, and each one shows.
    Game g = sheepAt(at(100, 0), 3);
    for (int left : {2, 1, 0}) {
        g.shots[0] = {g.foes[0].pos, at(1, 0), true};
        g.tick({});
        CHECK(g.foes[0].alive == (left > 0) && g.score == (left ? 0 : 150));
        CHECK(!left || (g.foes[0].health == left && !g.foes[0].hurt && !flying(g)));
    }
    CHECK(flying(g) == shrapnelPieces);
    // Every piece covers the full range, then vanishes.
    Point centre = g.blasts[0].pos;
    for (int i = 1; i < shrapnelRange * hz / shrapnelSpeed; ++i) {
        CHECK(g.phase == Phase::Playing);
        g.tick({});
    }
    CHECK(flying(g) == shrapnelPieces);
    for (int i = 0; i < shrapnelPieces; ++i) {
        CHECK(touches(centre, g.shrapnel[i].pos, shrapnelRange));
        CHECK(!touches(centre, g.shrapnel[i].pos, shrapnelRange - 1));
    }
    g.tick({});
    CHECK(!flying(g));

    // It kills Mr Cow in range, spares him beyond it and misses between pieces.
    for (int gap : {40, 60}) {
        g = sheepAt(at(gap, 0));
        for (int i = 0; i < 12; ++i)
            g.tick({});
        CHECK(g.lives == (gap == 40 ? 2 : 3));
        CHECK(g.phase == (gap == 40 ? Phase::Ready : Phase::Playing) && !flying(g));
    }
    g = sheepAt(at(38, 16));
    for (int i = 0; i < 12; ++i)
        g.tick({});
    CHECK(g.lives == 3);

    // One piece kills one calf. A rescue on the same tick wins.
    g = sheepAt(at(100, 0));
    g.calves[0].pos = g.foes[0].pos + at(20, 0);
    g.calves[1].pos = g.foes[0].pos + at(32, 0);
    for (int i = 0; i < 12; ++i)
        g.tick({});
    CHECK(g.lost == 1 && g.exposed() == 2 && g.score == 150);
    g = sheepAt(at(100, 0));
    g.foes[0].alive = g.shots[0].active = false;
    g.calves[0].pos = g.player + at(9, 0);
    g.shrapnel[0] = {g.calves[0].pos + at(4, 0), {}, 2};
    g.tick({});
    CHECK(g.saved == 1 && !g.lost && g.lives == 3);

    // It kills ordinary foes and sets off other sheep.
    g = sheepAt(at(100, 0));
    g.foes[1] = {g.foes[0].pos + at(0, 40), {}, FoeType::Rustler, true};
    g.foes[2] = {g.foes[0].pos + at(24, 0), {}, FoeType::Sheep, true};
    g.foes[2].health = fullHealth(FoeType::Sheep);
    int most = 0;
    for (int i = 0; i < 24; ++i) {
        g.tick({});
        most = flying(g) > most ? flying(g) : most;
    }
    CHECK(!g.enemies() && g.score == 400 && most > shrapnelPieces);

    // The field is not clear until everything has landed.
    g = sheepAt(at(100, 0));
    for (auto &c : g.calves)
        c.alive = false;
    g.tick({});
    while (flying(g)) {
        CHECK(g.phase == Phase::Playing && !g.enemies());
        g.tick({});
    }
    CHECK(g.phase == Phase::Clear);
}

// One can at the given offset, hit from the left if it is to be shaken.
static Game canAt(Point offset, bool hit = true) {
    Game g = sheepAt(offset);
    g.foes[0] = {g.player + offset, {}, FoeType::Can, true};
    g.shots[0].active = hit;
    return g;
}
static void checkCan() {
    // It rolls in a straight line and turns back at the hedge.
    Game g = canAt(at(60, 40), false);
    auto &can = g.foes[0];
    can.velocity = at(1, 0);
    int turns = 0;
    for (int i = 0; i < 240; ++i) {
        int before = can.velocity.x;
        g.tick({});
        turns += before != can.velocity.x;
        CHECK(can.pos.y == (92 + 40) * scale && within(can.pos, 6));
        CHECK(!(g.sounds & Clank));
    }
    CHECK(turns == 1 && can.alive && can.can.state == CanState::Rolling);

    // A hit shakes it. It rattles on the spot, then flies away from the shot.
    g = canAt(at(40, 40));
    g.tick({});
    Point start = can.pos;
    CHECK(can.alive && can.can.state == CanState::Shaken && !g.score && (g.sounds & Rattle));
    for (unsigned i = 1; i < shakeTicks; ++i) {
        // More hits change nothing.
        g.shots[0] = {can.pos, at(0, 1), true};
        g.tick({});
        CHECK(can.can.state == CanState::Shaken && can.pos.x == start.x && can.pos.y == start.y);
    }
    g.tick({});
    CHECK(can.can.state == CanState::Launched && (g.sounds & Fizz));
    CHECK(can.pos.x - start.x == 160 * scale / hz && can.pos.y == start.y);
    // It clanks off the hedge and comes back, then runs out of fizz.
    int clanks = 0;
    for (unsigned i = 1; i < launchTicks; ++i) {
        g.tick({});
        clanks += (g.sounds & Clank) != 0;
        CHECK(can.alive && g.lives == 3);
    }
    CHECK(clanks == 1 && can.velocity.x < 0);
    g.tick({});
    CHECK(!can.alive && g.score == 150 && !g.blasts[0].age && !(g.sounds & Explosion));

    // It knocks out ordinary foes and shakes up another can the same way.
    g = canAt(at(20, 60));
    g.foes[1] = {can.pos + at(40, 0), {}, FoeType::Rustler, true};
    g.foes[2] = {can.pos + at(70, 0), {}, FoeType::Can, true};
    for (auto &c : g.calves)
        c.pos = at(20, 20);
    for (int i = 0; i < 30; ++i)
        g.tick({});
    CHECK(can.alive && !g.foes[1].alive && g.score == 100);
    CHECK(g.foes[2].alive && g.foes[2].can.state != CanState::Rolling && g.foes[2].velocity.x > 0);

    // It bursts against the monster and does it serious harm, once.
    g = canAt(at(20, 60));
    g.foes[1] = {can.pos + at(60, 0), {}, FoeType::Mandelbrot, true};
    g.foes[1].health = fullHealth(FoeType::Mandelbrot);
    for (int i = 0; i < 40; ++i)
        g.tick({});
    CHECK(!can.alive && g.foes[1].alive && g.foes[1].health == 16 && g.score == 150);

    // Foam shields it from the next few shots, but later ones burst it.
    for (int wait : {5, 15}) {
        g = canAt(at(40, 40));
        for (unsigned i = 0; i <= shakeTicks + wait; ++i)
            g.tick({});
        g.shots[0] = {can.pos, at(1, 0), true};
        g.tick({});
        CHECK(can.alive == (wait == 5) && g.score == (wait == 5 ? 0 : 150));
    }

    // It is deadly to Mr Cow and to calves in every state.
    for (auto state : {CanState::Rolling, CanState::Shaken, CanState::Launched}) {
        g = canAt(at(5, 0), false);
        can.can.state = state;
        g.tick({});
        CHECK(g.lives == 2 && g.phase == Phase::Ready);
        g = canAt(at(60, 0), false);
        can.can.state = state;
        g.calves[0].pos = can.pos;
        g.tick({});
        CHECK(g.lost == 1 && g.lives == 3);
    }

    // The field is not clear while one is still flying.
    g = canAt(at(40, 60));
    for (auto &c : g.calves)
        c.alive = false;
    for (unsigned i = 0; i < shakeTicks + launchTicks; ++i) {
        g.tick({});
        CHECK(g.phase == Phase::Playing);
    }
    g.tick({});
    CHECK(g.phase == Phase::Clear && g.score >= 150);
}

static Game zombieAt(Point offset, FoeType type = FoeType::Zombie) {
    Game g = sheepAt(offset);
    g.foes[0] = {g.player + offset, {}, type, true};
    g.foes[0].health = fullHealth(type);
    g.shots[0].active = false;
    return g;
}
static void checkZombies() {
    // It shambles after Mr Cow, more slowly than any other pursuer.
    Game g = zombieAt(at(100, 0));
    auto &zombie = g.foes[0];
    for (int i = 0; i < hz; ++i)
        g.tick({});
    int step = g.player.x + 100 * scale - zombie.pos.x;
    CHECK(step > 10 * scale && step < 12 * scale);

    // The first shot shoves it back and the second kills it.
    g = zombieAt(at(60, 0));
    g.shots[0] = {zombie.pos, at(6, 0), true};
    int x = zombie.pos.x;
    g.tick({});
    CHECK(zombie.alive && zombie.health == 1 && zombie.pos.x > x + 4 * scale && !g.score);
    CHECK(g.sounds & Wound);
    x = zombie.pos.x;
    for (int i = 0; i < 4; ++i)
        g.tick({});
    CHECK(zombie.pos.x == x);
    g.shots[0] = {zombie.pos, at(6, 0), true};
    g.tick({});
    CHECK(!zombie.alive && g.score == 50 && (g.sounds & Squelch));
    // One laser pulse is enough.
    g = zombieAt(at(60, 0));
    g.arsenal.selected = Weapon::Laser;
    g.tick({.aim = at(300, 92), .fire = true});
    CHECK(!zombie.alive);

    // Touching one is fatal, unless it is still in the ground.
    for (int rising : {0, 10}) {
        g = zombieAt({});
        zombie.rising = rising;
        g.shots[0] = {zombie.pos, at(1, 0), rising > 0};
        g.calves[0] = {zombie.pos + at(11, 0), {}, 50, true};
        g.tick({});
        CHECK(g.lives == (rising ? 3 : 2));
        CHECK(!rising || (zombie.alive && zombie.health == 2 && g.shots[0].active && !g.lost));
    }

    // A bitten calf climbs back out as a zombie. It counts as lost once.
    g = zombieAt(at(100, 0));
    g.calves[0].pos = zombie.pos;
    g.tick({});
    CHECK(g.lost == 1 && g.enemies() == 2 && (g.sounds & Bleat) && (g.sounds & Earth));
    const Foe *turned = nullptr;
    for (auto &f : g.foes)
        if (f.alive && f.type == FoeType::ZombieCalf)
            turned = &f;
    CHECK(turned && turned->rising && !turned->solid());
    for (int i = 0; i < riseTicks; ++i)
        g.tick({});
    CHECK(turned->solid());
    x = turned->pos.x;
    for (int i = 0; i < hz; ++i)
        g.tick({});
    CHECK(x - turned->pos.x > 18 * scale);
    // Other foes do not turn calves.
    g = zombieAt(at(100, 0), FoeType::Stampeder);
    g.calves[0].pos = zombie.pos;
    g.tick({});
    CHECK(g.lost == 1 && g.enemies() == 1);

    // Waves come up clear of Mr Cow and the calves until the ground is empty.
    for (uint32_t seed = 1; seed <= 40; ++seed) {
        g = Game(seed);
        g.level = levelNamed("Night of the Grazing Dead");
        g.load();
        CHECK(g.buried == 30 && g.enemies() == 31);
        g.tick({.enter = true});
        g.foes[0].alive = false;
        int risen = 0, crowd = 0;
        for (int i = 0; i < 40 * hz && g.phase == Phase::Playing; ++i) {
            int before = g.buried;
            g.player = at(160, 92);
            g.tick({});
            g.safe = 2; // Keep Mr Cow alive
            CHECK(g.saved + g.lost + g.exposed() == 4);
            risen += before - g.buried;
            int zombies = 0;
            for (auto &f : g.foes) {
                if (!f.alive || f.type != FoeType::Zombie)
                    continue;
                ++zombies;
                CHECK(within(f.pos, 6));
                if (f.rising >= riseTicks - 1)
                    CHECK(!touches(f.pos, g.player, 69));
            }
            crowd = zombies > crowd ? zombies : crowd;
            CHECK(zombies <= maxCrowd);
            // Clear a few from time to time to make room.
            if (i % (6 * hz) == 5 * hz)
                for (auto &f : g.foes)
                    if (f.type == FoeType::Zombie)
                        f.alive = false;
        }
        CHECK(risen == 30 && !g.buried && crowd >= 10);
    }

    // The field is not clear while any are still in the ground.
    g = zombieAt(at(100, 0));
    zombie.alive = false;
    g.buried = 1;
    g.player = at(160, 92);
    for (auto &c : g.calves)
        c.alive = false;
    g.tick({});
    CHECK(g.phase == Phase::Playing && g.enemies() == 1);
    // Dying puts them all back.
    g = Game(3);
    g.level = levelNamed("Night of the Grazing Dead");
    g.load();
    g.tick({.enter = true});
    g.tick({});
    CHECK(g.buried == 26);
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Ready && g.buried == 30 && g.enemies() == 31);
}

static int count(const Game &g, FoeType type) {
    int n = 0;
    for (auto &f : g.foes)
        n += f.alive && f.type == type;
    return n;
}
static Game ratAt(Point pos, FoeType type) {
    Game g = zombieAt(pos - playing().player, type);
    g.calves[0].pos = at(300, 20); // Out of the way
    return g;
}
static Tile &tileOf(Game &g, int cheese) { return g.field.tiles[g.cheeses[cheese].tile]; }
static void checkRats() {
    const FoeType sizes[] = {FoeType::Rat, FoeType::BigRat, FoeType::GiantRat};
    // Bigger rats take more shots, and are worth less.
    const int health[] = {1, 3, 6}, worth[] = {200, 100, 50};
    for (int i = 0; i < 3; ++i) {
        Game g = ratAt(at(100, 92), sizes[i]);
        CHECK(fullHealth(sizes[i]) == health[i]);
        for (int n = 1; n <= health[i]; ++n) {
            CHECK(g.foes[0].alive);
            g.foes[0].pos = at(100, 92);
            g.shots[0] = {at(100, 92), at(1, 0), true};
            g.tick({});
        }
        CHECK(!g.foes[0].alive && g.score == worth[i] && g.enemies() == 0);
        // Mr Cow must not touch one of any size.
        g = ratAt(at(160, 92), sizes[i]);
        g.tick({});
        CHECK(g.lives == 2);
        // Only a giant hurts calves.
        g = ratAt(at(60, 60), sizes[i]);
        g.calves[0].pos = g.foes[0].pos;
        for (int n = 0; n < 5; ++n)
            g.tick({});
        CHECK(g.lost == (i == 2) && g.enemies() == 1);
    }

    // It finds cheese, eats it in three bites while standing still, and grows.
    Game g = ratAt(at(60, 60), FoeType::Rat);
    auto &rat = g.foes[0];
    g.serve({5, 5});
    CHECK(g.cheeses[0].pos.x == 88 * scale && g.cheeses[0].pos.y == 88 * scale);
    CHECK(tileOf(g, 0) == Tile::Cheese);
    int ticks = 0;
    while (!rat.rat.eating && ticks++ < 2 * hz)
        g.tick({});
    CHECK(rat.rat.eating && (g.sounds & Chewing) && !touches(rat.pos, g.cheeses[0].pos, 5));
    const Point place = rat.pos;
    Tile last = tileOf(g, 0);
    ticks = 0;
    while (rat.type == FoeType::Rat && ticks++ < 2 * hz) {
        g.tick({});
        CHECK(int(tileOf(g, 0)) - int(last) <= 1);
        last = tileOf(g, 0);
        CHECK(rat.pos.x == place.x && rat.pos.y == place.y);
    }
    CHECK(ticks == 3 * biteTicks - 1 && last == Tile::Crumbs);
    CHECK(rat.type == FoeType::BigRat && rat.health == 3 && !rat.grown && (g.sounds & Squeak));
    // Another meal makes a giant. Growing heals it, wherever it eats.
    g.serve({2, 2});
    rat.pos = at(24, 40);
    rat.health = 1;
    for (ticks = 0; rat.type == FoeType::BigRat && ticks < 2 * hz; ++ticks)
        g.tick({});
    CHECK(rat.type == FoeType::GiantRat && rat.health == 6 && (g.sounds & Squeal));
    CHECK(within(rat.pos, 10));
    // It leaves cheese alone and heads for Mr Cow at a steady pace.
    g.serve({3, 2});
    g.calves[1].pos = g.calves[2].pos = at(300, 20);
    for (int n = 0; n < 2; ++n) {
        const int before = root(square(g.player - rat.pos));
        for (int i = 0; i < hz; ++i)
            g.tick({});
        const int gained = before - root(square(g.player - rat.pos));
        CHECK(gained > 23 * 16 && gained < 25 * 16);
    }
    CHECK(tileOf(g, 2) == Tile::Cheese && rat.grown == 2 * hz);

    // Cheese that is too far away goes unnoticed.
    g = ratAt(at(60, 60), FoeType::Rat);
    g.serve({7, 6});
    for (int i = 0; i < 4; ++i)
        g.tick({});
    CHECK(rat.rat.cheese < 0);

    // Shoot a rat and the next one finishes its cheese.
    g = ratAt(at(88, 76), FoeType::BigRat);
    g.serve({5, 5});
    while (tileOf(g, 0) != Tile::BittenCheese)
        g.tick({});
    rat.alive = false;
    g.foes[1] = {at(88, 81), {}, FoeType::Rat, true};
    g.foes[1].rat.cheese = 0; // It has already smelt it.
    for (ticks = 0; g.foes[1].type == FoeType::Rat && ticks < 2 * hz; ++ticks)
        g.tick({});
    CHECK(g.foes[1].type == FoeType::BigRat && ticks == 2 * biteTicks);
    // Two rats share a piece but only one grows. The other goes back to wandering.
    g = ratAt(at(88, 81), FoeType::Rat);
    g.foes[1] = {at(88, 95), {}, FoeType::Rat, true};
    g.serve({5, 5});
    for (int i = 0; i < 3 * biteTicks; ++i)
        g.tick({});
    CHECK(count(g, FoeType::Rat) == 1 && count(g, FoeType::BigRat) == 1);
    CHECK(tileOf(g, 0) == Tile::Crumbs);
    for (int i = 0; i < 2; ++i)
        CHECK(g.foes[i].rat.cheese < 0);
    const Point spot = g.foes[0].pos;
    g.tick({});
    CHECK(square(g.foes[0].pos - spot));

    // Rats never leave the field, however they turn.
    for (uint32_t seed = 1; seed <= 20; ++seed) {
        g = ratAt(at(40, 40), seed % 2 ? FoeType::Rat : FoeType::BigRat);
        g.random = seed;
        for (int i = 0; i < 30 * hz && rat.alive && g.lives == 3; ++i) {
            g.player = at(300, 160);
            g.tick({});
            CHECK(within(rat.pos, radius(rat.type)));
        }
    }
    // Shrapnel hurts them too, and losing a life clears the field of leftovers.
    g = ratAt(at(60, 60), FoeType::BigRat);
    g.shrapnel[0] = {at(60, 60), {}, 5};
    g.tick({});
    CHECK(!rat.alive);
    g.serve({5, 5});
    g.foes[1] = {g.player, {}, FoeType::Rat, true};
    g.tick({});
    CHECK(g.lives == 2 && !g.cheeseCount);
    for (Tile tile : g.field.tiles)
        CHECK(!edible(tile));

    // The Big Cheese: left alone, the rats always eat everything and at least one
    // becomes a giant. Losing a life brings back the cheese.
    for (uint32_t seed = 1; seed <= 40; ++seed) {
        g = Game(seed);
        g.level = levelNamed("The Big Cheese");
        g.load();
        CHECK(count(g, FoeType::Rat) == 4 && count(g, FoeType::Rustler) == 2);
        CHECK(g.cheeseCount == 5 && g.exposed() == 4 && g.enemies() == 6);
        g.tick({.enter = true});
        for (int i = 0; i < 90 * hz; ++i) {
            g.safe = safeTicks;
            g.tick({});
        }
        int left = 0;
        for (int i = 0; i < 5; ++i)
            left += edible(tileOf(g, i));
        const int giants = count(g, FoeType::GiantRat);
        CHECK(!left && (giants == 1 || giants == 2));
        g.safe = 0;
        g.foes[0] = {g.player, {}, FoeType::Rat, true};
        g.tick({});
        CHECK(g.phase == Phase::Ready && count(g, FoeType::Rat) == 4);
        for (int i = 0; i < 5; ++i)
            CHECK(tileOf(g, i) == Tile::Cheese);
    }
}
// Hedges go all the way round every level. However anyone moves, they stay inside.
static void checkHedges() {
    for (int level = 0; level < Game::levelCount(); ++level) {
        if (levels().levels[level].space)
            continue;
        for (uint32_t seed = 1; seed <= 6; ++seed) {
            Game g(seed);
            g.level = level;
            g.load();
            for (int i = 0; i < tileCount; ++i) {
                const int x = i % tileColumns, y = i / tileColumns;
                const bool edge = !x || x == tileColumns - 1 || !y || y == tileRows - 1;
                CHECK(solid(g.field.tiles[i]) == edge);
            }
            g.tick({.enter = true});
            uint32_t rng = seed;
            Input in;
            for (int i = 0; i < 40 * hz; ++i) {
                if (i % 20 == 0) {
                    in.dx = int(next(rng) % 3) - 1;
                    in.dy = int(next(rng) % 3) - 1;
                    in.aim = at(next(rng) % width, next(rng) % height);
                }
                in.fire = i % 60 < 20;
                g.safe = 9; // Bump into everything
                g.tick(in);
                CHECK(within(g.player, g.girth()));
                for (auto &c : g.calves)
                    CHECK(!c.alive || within(c.pos, 4));
                for (auto &f : g.foes)
                    CHECK(!f.solid() || within(f.pos, radius(f.type)));
            }
        }
    }
    // Shots fly over.
    Game g = zombieAt(at(100, 0));
    g.shots[0] = {at(290, 92), at(8, 0), true};
    g.tick({});
    g.tick({});
    CHECK(g.shots[0].active && g.shots[0].pos.x == 306 * scale);
}
static void checkTriangles() {
    // It only ever goes towards one of its corners, and gets to Mr Cow in the end.
    for (auto type : {FoeType::Triangle, FoeType::Fragment, FoeType::Shard})
        for (Point offset : {at(100, 0), at(-90, 50), at(0, -60), at(5, 60)}) {
            Game g = zombieAt(offset, type);
            auto &f = g.foes[0];
            for (auto &c : g.calves)
                c.pos = at(20, 20);
            int still = 0, ticks = 0;
            Point last = f.pos;
            while (g.lives == 3 && ticks++ < 60 * hz) {
                g.tick({});
                if (g.lives < 3)
                    break;
                Point step = f.pos - last;
                last = f.pos;
                still += !step.x && !step.y;
                CHECK(step.y <= 0 ? !step.x : step.x == step.y || step.x == -step.y);
                CHECK(square(step) < square(at(2, 0)));
            }
            CHECK(g.lives == 2 && still > 0);
        }

    // Three pieces take its place without moving, and cannot touch anything yet.
    Game g = zombieAt(at(60, 0), FoeType::Triangle);
    auto &whole = g.foes[0];
    for (int hit = 0; hit < 3; ++hit) {
        CHECK(whole.alive && !g.score);
        g.shots[0] = {whole.pos, at(1, 0), true};
        g.tick({});
    }
    Point centre = whole.pos;
    CHECK((g.sounds & Crack) && !(g.sounds & Bang));
    CHECK(!whole.alive && g.score == 200 && !g.blasts[0].age && g.enemies() == 3);
    int found = 0;
    for (auto &f : g.foes)
        if (f.alive) {
            CHECK(f.type == FoeType::Fragment && f.health == 2 && !f.solid());
            Point d = (f.pos - centre).pixels();
            CHECK((!d.x && d.y == -8) || ((d.x == 8 || d.x == -8) && d.y == 8));
            ++found;
        }
    CHECK(found == 3);
    // Mr Cow can stand among them, but only until they have flown apart.
    g.player = centre;
    for (int i = 1; i < partTicks; ++i) {
        g.tick({});
        CHECK(g.lives == 3 && g.enemies() == 3 && !g.foes[1].solid());
    }
    g.tick({});
    for (auto &f : g.foes)
        CHECK(!f.alive || (f.solid() && !touches(f.pos, centre, 14)));
    CHECK(g.lives == 3);

    // One laser pulse, however strong, only takes off one generation.
    g = zombieAt(at(40, 0), FoeType::Triangle);
    g.arsenal.selected = Weapon::Laser;
    g.tea = teaTicks;
    g.tick({.aim = at(300, 92), .fire = true});
    CHECK(count(g, FoeType::Fragment) == 3 && g.enemies() == 3);
    // Nor does a can take off more, or burst.
    g = zombieAt(at(60, 0), FoeType::Fragment);
    g.foes[1] = {g.foes[0].pos, at(1, 0), FoeType::Can, true};
    g.foes[1].can = {CanState::Launched, 0};
    g.tick({});
    CHECK(count(g, FoeType::Shard) == 3 && g.foes[1].alive && g.score == 100);
    // Several pieces of shrapnel at once are no different.
    g = zombieAt(at(60, 0), FoeType::Triangle);
    for (int i = 0; i < shrapnelPieces; ++i)
        g.shrapnel[i] = {g.foes[0].pos, {}, 5};
    g.tick({});
    CHECK(count(g, FoeType::Fragment) == 3 && g.enemies() == 3);

    // Two of them make 26 kills, never overflow and never leave the field.
    for (uint32_t seed = 1; seed <= 40; ++seed) {
        g = Game(seed);
        g.tick({.enter = true});
        for (auto &f : g.foes)
            f.alive = false;
        g.foes[0] = {at(12, 12), {}, FoeType::Triangle, true};
        g.foes[1] = {at(308, 172), {}, FoeType::Triangle, true};
        g.foes[0].health = g.foes[1].health = 3;
        for (auto &c : g.calves)
            c.alive = false;
        g.lost = 1;
        int most = 0;
        for (int i = 0; i < 100 * hz && g.phase == Phase::Playing; ++i) {
            g.safe = 2;
            g.player = at(160, 92);
            // Work through the biggest first, so that every shard is out at once.
            Foe *target = nullptr;
            for (auto &f : g.foes)
                if (f.solid() && (!target || f.type < target->type))
                    target = &f;
            if (target && i % 5 == 0)
                g.shots[0] = {target->pos, at(1, 0), true};
            g.tick({});
            most = g.enemies() > most ? g.enemies() : most;
            // A piece that breaks off at a hedge comes back over it on the next tick.
            for (auto &f : g.foes)
                if (f.alive && f.rising != partTicks)
                    CHECK(within(f.pos, radius(f.type)));
        }
        CHECK(g.phase == Phase::Clear && g.score == 1900 && most >= 15 && most <= 18);
    }

    // Every size is fatal to Mr Cow and to calves.
    for (auto type : {FoeType::Triangle, FoeType::Fragment, FoeType::Shard}) {
        g = zombieAt({}, type);
        g.tick({});
        CHECK(g.lives == 2);
        g = zombieAt(at(80, 0), type);
        g.calves[0].pos = g.foes[0].pos;
        g.tick({});
        CHECK(g.lost == 1);
    }
}

static void checkGrinners() {
    Level field = levels().levels[0];
    field.foes = field.calves = 1;
    field.herd[0] = {40, 150};
    field.threats[0] = {FoeType::Grinner, {220, 92}, 0, 0};
    const auto start = [&] {
        Game g(5);
        g.begin(field);
        g.tick({.enter = true});
        return g;
    };
    // It runs straight at Mr Cow and kills him.
    Game g = start();
    int x = g.foes[0].pos.x;
    for (int i = 0; i < 25; ++i) {
        g.tick({});
        CHECK(g.foes[0].pos.x < x && g.foes[0].pos.y == 92 * scale);
        x = g.foes[0].pos.x;
    }
    CHECK(x < (220 - 20) * scale && x > (220 - 40) * scale);
    for (int i = 0; i < 2 * hz && g.lives == 3; ++i)
        g.tick({});
    CHECK(g.lives == 2);
    // One shot pops it, for 10 points.
    g = start();
    g.shots[0] = {g.foes[0].pos, at(1, 0), true};
    g.tick({});
    CHECK(!g.foes[0].alive && g.score == 10 && !g.shots[0].active && (g.sounds & Pop) &&
          !(g.sounds & Explosion));
    // It runs over calves without hurting them, and Mr Cow can still save them.
    g = start();
    for (int i = 0; i < 10; ++i) {
        g.calves[0].pos = g.foes[0].pos;
        g.tick({});
    }
    CHECK(g.calves[0].alive && !g.lost && g.foes[0].alive);
    // It goes for Mr Cat if he is nearer.
    g = start();
    g.cat.pos = at(220, 150);
    g.cat.alive = true;
    for (int i = 0; i < 5; ++i) {
        g.cat.pos = at(220, 150);
        g.tick({});
    }
    CHECK(g.foes[0].pos.y > 92 * scale);
    // Thirty from the same place spread out, and never end up in a hedge.
    field.foes = 30;
    for (int i = 0; i < 30; ++i)
        field.threats[i] = {FoeType::Grinner, {280, 30}, 0, 0};
    g = start();
    for (int i = 0; i < 3 * hz; ++i) {
        g.player = at(40, 160); // Too far for them to reach him yet
        g.tick({});
        for (const Foe &f : g.foes)
            CHECK(!f.alive || within(f.pos, radius(f.type)));
    }
    CHECK(count(g, FoeType::Grinner) == 30);
    int crowded = 0;
    for (int i = 0; i < 30; ++i)
        for (int j = 0; j < i; ++j)
            crowded += touches(g.foes[i].pos, g.foes[j].pos, 3);
    CHECK(crowded < 10);
    // Popping them all ends the level once the calf is safe.
    for (Foe &f : g.foes)
        f.alive = false;
    g.calves[0].pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Clear);
}

static void checkHerdOfThree() {
    Game g;
    g.level = levelNamed("Three Is a Herd");
    g.load();
    CHECK(count(g, FoeType::Triangle) == 2 && g.enemies() == 2 && g.exposed() == 4);
    CHECK(g.pickup.weapon == Weapon::Laser);
    // Dying puts whole triangles back.
    g.tick({.enter = true});
    g.foes[0].health = 1;
    g.shots[0] = {g.foes[0].pos, at(1, 0), true};
    g.tick({});
    CHECK(g.enemies() == 4);
    g.foes[1].pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Ready && count(g, FoeType::Triangle) == 2 && g.enemies() == 2);
}

static void checkMandelbrot() {
    Game g;
    g.level = Game::levelCount() - 1;
    g.load();
    auto &monster = g.foes[0];
    CHECK(monster.type == FoeType::Mandelbrot && monster.health == 24);
    g.tick({.enter = true});
    g.foes[1].alive = g.foes[2].alive = g.foes[3].alive = g.foes[4].alive = false;
    monster.pos = g.player + at(80, 0);
    g.tick({});
    CHECK(monster.velocity.x == -12 * scale / hz && !monster.velocity.y);
    // Continuous plasma fire kills it in 24 hits, about five seconds.
    int ticks = 0;
    while (monster.alive && ticks < 200) {
        g.tick({.aim = monster.pos, .fire = true});
        ++ticks;
        CHECK(g.lives == 3);
    }
    CHECK(ticks > 23 * 5 && ticks < 26 * 5 && g.score == 500);
    // Its body is twice as wide as other foes, for shots and for contact.
    for (int side : {12, 14}) {
        g.load();
        g.tick({.enter = true});
        g.foes[1].alive = g.foes[2].alive = false;
        monster.pos = g.player + at(60, side);
        g.arsenal.selected = Weapon::Laser;
        g.cooldown = 0;
        g.tick({.aim = at(310, 92), .fire = true});
        CHECK(monster.health == (side == 12 ? 22 : 24));
    }
    for (int gap : {17, 20}) {
        g.load();
        g.lives = 3;
        g.tick({.enter = true});
        monster.pos = g.player + at(gap, 0);
        g.tick({});
        CHECK(g.lives == (gap == 17 ? 2 : 3));
    }
    // It tramples calves and shrapnel does it three points of damage.
    g.load();
    g.tick({.enter = true});
    g.calves[0].pos = monster.pos + at(-14, 0);
    g.shrapnel[0] = {monster.pos + at(0, 12), {}, 2};
    g.tick({});
    CHECK(g.lost == 1 && monster.health == 21 && !g.shrapnel[0].ticksLeft);
}

// An AI on the right with nothing else about but a calf far from the action.
static Game facingAI(int health = 24) {
    Game g = playing();
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.alive = false;
    g.calves[0] = {at(24, 168), {}, 1000, true};
    g.foes[0] = {at(290, 92), {}, FoeType::AI, true};
    g.foes[0].health = health;
    return g;
}
// The nth grenade that is about, if there is one
static Foe *grenade(Game &g, int n = 0) {
    for (auto &f : g.foes)
        if (f.alive && f.type == FoeType::Grenade && !n--)
            return &f;
    return nullptr;
}
static Game grenadeAt(Point pos, int ticks) {
    Game g = facingAI();
    g.foes[0].wanderTicks = 1000;
    g.foes[1] = {pos, {}, FoeType::Grenade, true};
    g.foes[1].wanderTicks = ticks;
    return g;
}
static void checkAI() {
    // It says when it is about to throw, first after two seconds and then every four.
    for (int health : {24, 9, 8, 1}) {
        Game g = facingAI(health);
        const int volley = health <= 8 ? 3 : 2;
        for (int tick = 1; tick <= 150; ++tick) {
            g.safe = 2;
            g.tick({});
            // They land after 25 ticks and are all gone within 75.
            if (tick < 75 || tick >= 125)
                CHECK(count(g, FoeType::Grenade) == ((tick >= 50 && tick < 75) || tick == 150 ? volley : 0));
            CHECK(g.foes[0].thinking() == ((tick >= 25 && tick < 50) || (tick >= 125 && tick < 150)));
            CHECK(g.enemies() == 1 && !g.score);
            CHECK(bool(g.sounds & Compute) == (tick == 25 || tick == 125));
            CHECK(g.foes[0].throwing() == (tick >= 50 && tick < 55) || tick >= 150);
        }
    }
    // It keeps to its side and goes all the way up and down. There is always enough
    // shrapnel for every grenade, however long the fight lasts.
    {
        Game g = facingAI(1);
        int top = height, bottom = 0, thrown = 0;
        for (int tick = 0; tick < 5000; ++tick) {
            g.safe = 2;
            g.calves[0] = {at(24, 168), {}, 1000, true};
            const int before = count(g, FoeType::Grenade);
            g.tick({.dx = tick / 40 % 3 - 1, .dy = tick / 70 % 3 - 1, .aim = at(24, 24), .fire = tick % 3 == 0});
            const Foe &ai = g.foes[0];
            if (!ai.alive || ai.type != FoeType::AI) { // Hurt by its own slop
                g.foes[0] = {at(290, 92), {}, FoeType::AI, true};
                continue;
            }
            thrown += count(g, FoeType::Grenade) > before;
            CHECK(ai.pos.x == at(290, 0).x && within(ai.pos, 12));
            const int y = ai.pos.pixels().y;
            top = y < top ? y : top;
            bottom = y > bottom ? y : bottom;
            CHECK(flying(g) + 8 * count(g, FoeType::Grenade) <= maxShrapnel);
            for (const auto &f : g.foes)
                CHECK(!f.alive || f.type != FoeType::Grenade || within(f.pos, 4));
        }
        CHECK(top == 28 && bottom == 164 && thrown > 40);
    }
    // With shrapnel in the air it throws fewer.
    {
        Game g = facingAI();
        for (int i = 0; i < 17; ++i)
            g.shrapnel[i] = {at(24, 24), {}, 1000};
        g.lob(g.foes[0]);
        CHECK(count(g, FoeType::Grenade) == 1);
    }
    // The first grenade lands where Mr Cow was. He is safe until it does.
    for (bool moves : {false, true}) {
        Game g = facingAI();
        g.lob(g.foes[0]);
        const Point target = g.player;
        for (int tick = 1; tick < 25; ++tick) {
            g.tick({.dy = moves ? -1 : 0});
            CHECK(grenade(g)->airborne() && grenade(g)->solid() && g.lives == 3);
        }
        CHECK(touches(grenade(g)->pos + grenade(g)->velocity, target, 1));
        g.tick({.dy = moves ? -1 : 0});
        CHECK(g.lives == (moves ? 3 : 2) && g.phase == (moves ? Phase::Playing : Phase::Ready));
    }
    // Even one directly above him is harmless.
    {
        Game g = grenadeAt(at(160, 92), 60);
        g.player = g.foes[1].pos;
        for (int tick = 59; tick > 50; --tick) {
            g.tick({});
            CHECK(g.lives == 3);
        }
        g.tick({});
        CHECK(g.lives == 2);
    }
    // It rolls on in the direction it was thrown, as fast as Mr Cow walks but wherever he
    // goes, until the fuse runs out.
    for (int dy : {-1, 1}) {
        Game g = facingAI();
        g.lob(g.foes[0]);
        g.foes[0].wanderTicks = 1000;
        g.foes[2].alive = false;
        const Foe &f = g.foes[1];
        const Point from = f.pos;
        for (int tick = 0; tick < 25; ++tick)
            g.tick({.dy = dy});
        const Point landed = f.pos;
        CHECK(!f.airborne() && landed.x < from.x && landed.y == from.y);
        for (int tick = 1; tick < 30; ++tick) {
            g.tick({.dx = -1, .dy = dy});
            CHECK(f.alive && f.pos.y == landed.y && touches(f.pos, landed - Point{tick * 80 * scale / hz, 0}, 1));
        }
        for (int tick = 30; tick < 50; ++tick)
            g.tick({.dx = 1});
        CHECK(f.alive);
        g.tick({.dx = 1});
        CHECK(!f.alive && flying(g) == 8 && (g.sounds & Splat) && g.lives == 3 && !g.score);
    }
    // It bounces off the hedges.
    {
        Game g = grenadeAt(at(40, 40), 50);
        g.foes[1].velocity = {-600, -300};
        g.player = at(200, 140);
        int across = 0, down = 0;
        for (int tick = 0; tick < 49; ++tick) {
            const Point before = g.foes[1].velocity;
            g.tick({});
            const Point after = g.foes[1].velocity;
            CHECK(g.foes[1].alive && within(g.foes[1].pos, 4));
            if (tick) {
                CHECK(std::abs(before.x) == std::abs(after.x) && std::abs(before.y) == std::abs(after.y));
                across += before.x != after.x;
                down += before.y != after.y;
            }
        }
        CHECK(across == 1 && down == 1 && g.foes[1].velocity.x > 0 && g.foes[1].velocity.y > 0);
    }
    // Tea saves him from a grenade, which still goes off.
    {
        Game g = grenadeAt(at(160, 60), 40);
        g.tea = 100;
        g.player = at(160, 72);
        g.tick({});
        CHECK(!g.tea && g.lives == 3 && !g.foes[1].alive && flying(g) == 8);
        for (int tick = 0; tick < 15; ++tick)
            g.tick({});
        CHECK(!flying(g) && g.lives == 3 && g.phase == Phase::Playing);
    }
    // Shots set it off, in the air or on the ground, and one sets off another.
    for (int ticks : {70, 40}) {
        Game g = grenadeAt(at(150, 60), ticks);
        g.player = at(60, 60);
        g.foes[1].pos = at(150, 60);
        g.foes[2] = g.foes[1];
        g.foes[2].pos = at(150, 90);
        // Roll on the spot.
        for (int tick = 0; tick < 20 && (g.foes[1].alive || g.foes[2].alive); ++tick) {
            for (int i = 1; i < 3; ++i)
                if (g.foes[i].alive)
                    g.foes[i].pos = at(150, 30 + 30 * i);
            g.tick({.aim = at(150, 60), .fire = true});
        }
        CHECK(!g.foes[1].alive && !g.foes[2].alive && g.score == 0 && g.lives == 3);
        for (const auto &piece : g.shrapnel)
            CHECK(!piece.ticksLeft || piece.slop);
    }
    // Slop does the AI one point of damage, but a sheep's shrapnel does three.
    for (bool slop : {true, false}) {
        Game g = facingAI();
        g.shrapnel[0] = {at(280, 92), {}, 3, slop};
        g.tick({});
        CHECK(g.foes[0].health == (slop ? 23 : 21));
    }
    // So setting one off as it is thrown hurts, but not too much.
    {
        Game g = facingAI();
        g.lob(g.foes[0]);
        g.foes[0].wanderTicks = 1000;
        Foe &f = *grenade(g);
        g.shots[0] = {f.pos - at(8, 0), at(8, 0), true};
        for (int tick = 0; tick < 12; ++tick) {
            g.safe = 2;
            g.tick({});
        }
        CHECK(!f.alive && g.foes[0].health >= 16 && g.foes[0].health <= 22);
    }
    // Grenades roll past calves, but their slop is deadly.
    {
        Game g = grenadeAt(at(100, 100), 20);
        g.calves[1] = {at(100, 100), {}, 1000, true};
        g.tick({});
        CHECK(g.calves[1].alive && g.foes[1].alive);
        g.foes[1].pos = at(80, 100);
        g.foes[1].wanderTicks = 1;
        for (int tick = 0; tick < 12; ++tick)
            g.tick({});
        CHECK(!g.calves[1].alive && g.lost == 1);
    }
    // Destroying it is worth 500 points, but the level waits for what it leaves behind.
    {
        Game g = grenadeAt(at(40, 40), 30);
        g.calves[0].alive = false;
        g.saved = 1;
        g.player = at(200, 140);
        g.foes[0].health = 1;
        g.foes[0].pos = at(290, 100);
        g.shots[0] = {at(276, 100), at(8, 0), true};
        g.tick({.dx = 1});
        CHECK(!g.foes[0].alive && g.score == 500 && !g.enemies() && g.phase == Phase::Playing);
        int ticks = 1;
        for (; g.phase == Phase::Playing && ticks < 100; ++ticks)
            g.tick({});
        CHECK(g.phase == Phase::Clear && ticks > 38 && ticks < 45 && g.lives == 3 && g.score == 1500);
    }
}

static void checkPhrases() {
    // It announces each throw, whatever else is going on.
    Game g = facingAI();
    g.say(Phrase::Sorry);
    for (int tick = 1; tick <= 50; ++tick) {
        g.safe = 2;
        g.tick({});
        if (tick >= 25 && tick < 50)
            CHECK(g.speech.phrase == Phrase::Thinking);
    }
    CHECK(g.speech.phrase == Phrase::None);
    // It only remarks on some of the hits.
    g = facingAI();
    g.foes[0].wanderTicks = 1000;
    int remarks = 0;
    for (int tick = 0; tick < 200; ++tick) {
        const Phrase before = g.speech.phrase;
        g.foes[0].health = 24;
        if (tick % 5 == 0)
            g.shots[0] = {g.foes[0].pos - at(4, 0), at(8, 0), true};
        g.tick({});
        remarks += g.speech.phrase == Phrase::Right && before != Phrase::Right;
    }
    CHECK(remarks == 3);
    // It falters once, when its health runs low.
    g = facingAI(8);
    g.tick({});
    CHECK(g.speech.phrase == Phrase::StepBack && g.speech.faltered);
    g.foes[0].wanderTicks = 1000;
    for (int tick = 0; tick < 100; ++tick) {
        g.tick({});
        CHECK(tick < 40 || g.speech.phrase == Phrase::None);
    }
    // It apologises for the calves, and gloats over Mr Cow until he starts again.
    g = grenadeAt(at(100, 100), 1);
    g.calves[1] = {at(110, 100), {}, 1000, true};
    for (int tick = 0; tick < 4; ++tick)
        g.tick({});
    CHECK(g.lost == 1 && g.speech.phrase == Phrase::Sorry);
    for (int lives : {3, 1}) {
        g = grenadeAt(at(160, 92), 40);
        g.lives = lives;
        g.player = g.foes[1].pos;
        g.tick({});
        CHECK(g.lives == lives - 1 && g.speech.phrase == Phrase::Again);
        g.tick({.enter = true});
        CHECK(g.speech.phrase == Phrase::None);
    }
    // It has the last word.
    g = facingAI(1);
    g.shots[0] = {g.foes[0].pos - at(4, 0), at(8, 0), true};
    g.tick({});
    CHECK(!g.foes[0].alive && g.speech.phrase == Phrase::Done);
    g.say(Phrase::Kicker);
    CHECK(g.speech.phrase == Phrase::Done);
    // Other foes have nothing to say.
    g = playing();
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.lives == 2 && g.speech.phrase == Phrase::None);
}
// Two pages take turns, as on a real machine. Words must come and go without a trace,
// even where something passes over them.
// Three asteroids and Mr Cow, at rest in space
static Game afloat(uint32_t seed = 1) {
    static const char text[] = "cow-attack-levels 1\nlevel Space\nspace\nmap\n"
        "--------------------\n--------------------\n--------------------\n--------------------\n"
        "--------------------\n--------------------\n--------------------\n--------------------\n"
        "--------------------\n--------------------\n--------------------\n--------------------\n"
        "cow 160 92\ncalf 160 170\nasteroid 40 40\nasteroid 270 40\nasteroid 40 150\nend\n";
    static LevelSet set;
    CHECK(!read(text, sizeof text - 1, set) && !flaw(set.levels[0]));
    Game g(seed);
    g.begin(set.levels[0]);
    g.tick({.enter = true});
    g.calves[0].alive = false;
    return g;
}
// One saucer and a distant asteroid, with Mr Cow at rest and a calf that nothing will touch
static Game invaded(const char *saucers, uint32_t seed = 1) {
    char text[600] = "cow-attack-levels 1\nlevel Saucers\nspace\nmap\n";
    for (int row = 0; row < tileRows; ++row)
        strcat(text, "--------------------\n");
    strcat(text, "cow 160 92\ncalf 160 170\nasteroid 40 40\n");
    strcat(text, saucers);
    strcat(text, "end\n");
    static LevelSet set;
    CHECK(!read(text, long(strlen(text)), set) && !flaw(set.levels[0]));
    Game g(seed);
    g.begin(set.levels[0]);
    g.tick({.enter = true});
    g.foes[0].rising = 100000; // Out of the way
    return g;
}
static int bullets(const Game &g) {
    int n = 0;
    for (const auto &piece : g.shrapnel)
        n += piece.ticksLeft && piece.bullet();
    return n;
}
static void checkSaucers() {
    {
        // They come in one at a time, from the side that the level says, and count from the start.
        Game g = invaded("saucer 20 60\nsmallsaucer 300 120\n");
        g.safe = 100000;
        CHECK(g.enemies() == 3);
        const Foe &big = g.foes[1], &small = g.foes[2];
        for (int i = 1; i < firstSaucerTicks; ++i) {
            g.tick({});
            CHECK(big.waiting && small.waiting && !big.solid());
        }
        g.tick({});
        CHECK(!big.waiting && small.waiting && big.pos.x < 0 && big.velocity.x > 0);
        for (int i = 1; i < nextSaucerTicks; ++i) {
            g.tick({});
            CHECK(small.waiting);
        }
        g.tick({});
        CHECK(!small.waiting && small.pos.x > width * scale && small.velocity.x < 0);
        CHECK(big.pos.y > 30 * scale && big.pos.y < 90 * scale);
    }
    {
        // The next comes at once when nothing else is left, and the last one ends the level
        // without waiting for bullets.
        Game g = invaded("saucer 20 60\nsaucer 300 120\n");
        g.safe = 100000;
        g.foes[0].alive = false;
        g.tick({});
        CHECK(!g.foes[1].waiting && g.foes[2].waiting);
        g.foes[1].alive = false;
        g.tick({});
        CHECK(!g.foes[2].waiting && g.enemies() == 1);
        g.calves[0].alive = false;
        g.shrapnel[0] = {at(20, 20), {1, 0}, 100, false, 2};
        g.foes[2].alive = false;
        g.tick({});
        CHECK(g.phase == Phase::Clear);
    }
    // Wait before the first shot, flash before each, and never have more than two in the air.
    for (const bool small : {false, true})
        for (uint32_t seed = 1; seed <= 20; ++seed) {
            Game g = invaded(small ? "smallsaucer 20 60\n" : "saucer 20 60\n", seed);
            const Foe &f = g.foes[1];
            int flashed = 0, since = 0, shots = 0;
            for (int i = 0; i < 1500; ++i) {
                g.safe = 1000;
                const int before = bullets(g);
                const bool lit = f.flashing();
                const Point player = g.player;
                g.tick({.dx = i / 40 % 3 - 1, .dy = i / 55 % 3 - 1});
                if (f.waiting)
                    continue;
                ++since;
                flashed = lit ? flashed + 1 : 0;
                CHECK(bullets(g) <= 2);
                CHECK(!g.lost && f.health == fullHealth(f.type));
                if (g.sounds & Zap) {
                    CHECK(flashed == lightTicks && since >= (shots ? (small ? 37 : 50) : hz - 1));
                    CHECK(!touches(f.pos, player, 50));
                    since = 0;
                    ++shots;
                } else {
                    CHECK(bullets(g) <= before);
                }
            }
            CHECK(shots > 8);
        }
    // Both hit someone who does not change course. Only the small one leads him.
    for (const bool small : {false, true})
        for (const int drift : {0, 500}) {
            Game g = invaded(small ? "smallsaucer 20 92\n" : "saucer 20 92\n");
            Foe &f = g.foes[1];
            f.waiting = false;
            f.pos = at(30, 30);
            f.velocity = {1, 0};
            f.trigger = 1;
            g.player = at(160, 60);
            g.drift = {0, drift};
            bool hit = false;
            for (int i = 0; i < 80 && !hit; ++i) {
                g.tick({});
                f.trigger = 100;
                hit = g.lives < 3;
            }
            CHECK(hit == (small || !drift));
        }
    {
        // Bullets pass over calves and asteroids. Saucers do too, but not Mr Cow.
        Game g = invaded("saucer 20 60\n");
        g.calves[0].velocity = {1, 0};
        g.foes[0].rising = 0;
        g.foes[0].pos = at(60, 60);
        g.foes[0].wanderTicks = 1;
        g.foes[0].velocity = {1, 0};
        g.shrapnel[0] = {at(40, 60), at(3, 0), 100, false, 1};
        g.shrapnel[1] = {at(140, 170), at(3, 0), 100, false, 1};
        Foe &f = g.foes[1];
        f.waiting = false;
        f.velocity = {1, 0};
        f.pos = g.calves[0].pos;
        f.trigger = 200;
        for (int i = 0; i < 20; ++i)
            g.tick({});
        CHECK(bullets(g) == 2 && g.foes[0].alive && g.exposed() == 1 && g.lives == 3);
        f.pos = g.player;
        g.tick({});
        CHECK(g.lives == 2 && !bullets(g));
    }
    // Two hits for the big one and one for the small one
    for (const bool small : {false, true}) {
        Game g = invaded(small ? "smallsaucer 20 60\n" : "saucer 20 60\n");
        Foe &f = g.foes[1];
        f.waiting = false;
        f.velocity = {1, 0};
        f.trigger = 200;
        f.pos = at(100, 60);
        for (int hits = small ? 1 : 2; hits; --hits) {
            CHECK(f.alive);
            g.shots[0] = {f.pos, at(1, 0), true};
            g.tick({});
        }
        CHECK(!f.alive && g.score == (small ? 400 : 200));
    }
}
// Mr Cow, two calves and two asteroids in orbit, with any saucers
static Game orbiting(const char *extra = "", uint32_t seed = 1) {
    char text[700] = "cow-attack-levels 1\nlevel Sun\nspace\nsun\nmap\n";
    for (int row = 0; row < tileRows; ++row)
        strcat(text, "--------------------\n");
    strcat(text, "cow 210 92\ncalf 135 49\ncalf 135 135\nasteroid 160 14\nasteroid 160 170\n");
    strcat(text, extra);
    strcat(text, "end\n");
    static LevelSet set;
    CHECK(!read(text, long(strlen(text)), set) && !flaw(set.levels[0]));
    Game g(seed);
    g.begin(set.levels[0]);
    g.tick({.enter = true});
    return g;
}
static void checkSun() {
    const auto away = [](Point p) { return root(square(p - sunSpot)) / 16; };
    {
        // Left alone, everything stays in its orbit and nobody touches anybody.
        Game g = orbiting();
        for (int i = 0; i < 120 * hz; ++i) {
            g.tick({});
            CHECK(away(g.player) >= 47 && away(g.player) <= 52);
            for (int n = 0; n < 2; ++n) {
                CHECK(away(g.calves[n].pos) >= 47 && away(g.calves[n].pos) <= 52);
                CHECK(away(g.foes[n].pos) >= 75 && away(g.foes[n].pos) <= 80);
            }
        }
        CHECK(g.lives == 3 && g.exposed() == 2 && g.enemies() == 2);
    }
    {
        // Falling in costs a life, but near the edge of the danger his jet can still save him.
        for (const int from : {24, 36}) {
            Game g = orbiting();
            g.player = sunSpot + at(from, 0);
            g.drift = {};
            for (int i = 0; i < 20 && g.lives == 3; ++i)
                g.tick({.dx = 1});
            CHECK(g.lives == (from == 24 ? 2 : 3));
        }
    }
    {
        // An asteroid burns up for nothing.
        Game g = orbiting();
        g.foes[0].pos = sunSpot + at(20, 0);
        g.foes[0].velocity = {};
        for (int i = 0; i < 20; ++i)
            g.tick({});
        CHECK(!g.foes[0].alive && g.enemies() == 1 && !g.score && g.blasts[0].age < 20);
    }
    {
        // Its pieces carry on round the sun. Most of them stay out of it for a while.
        int pieces = 0, burnt = 0;
        for (uint32_t seed = 1; seed <= 60; ++seed) {
            Game g = orbiting("", seed);
            g.foes[1].alive = false;
            g.shots[0] = {g.foes[0].pos, at(1, 0), true};
            g.tick({});
            const int made = g.enemies();
            CHECK(made == 2 || made == 3);
            for (int i = 0; i < 5 * hz; ++i) {
                g.safe = 9;
                g.tick({});
            }
            pieces += made;
            burnt += made - g.enemies();
        }
        CHECK(burnt * 10 < pieces);
    }
    for (const bool laser : {false, true}) {
        // No shot gets past it, but one that misses it does.
        Game g = orbiting();
        for (auto &f : g.foes)
            f.rising = 1000;
        for (const int height : {0, 30}) {
            g.player = sunSpot + at(40, height);
            g.drift = {};
            g.foes[0].pos = sunSpot + at(-30, height);
            g.foes[0].velocity = {};
            g.foes[0].rising = 0;
            g.foes[0].alive = true;
            g.arsenal.owned[1] = true;
            g.arsenal.selected = laser ? Weapon::Laser : Weapon::Plasma;
            g.cooldown = 0;
            g.safe = 100;
            g.tick({.aim = g.player - at(100, 0), .fire = true});
            for (int i = 0; i < 9; ++i) {
                g.player = sunSpot + at(40, height);
                g.drift = {};
                g.foes[0].pos = sunSpot + at(-30, height);
                g.foes[0].velocity = {};
                g.tick({.aim = g.player - at(100, 0)});
            }
            CHECK(g.foes[0].alive == !height);
        }
    }
    {
        // Bullets bend towards it, slow ones the most, and it stops them.
        const auto bend = [](int speed, int height) {
            Game g = orbiting();
            g.safe = 1000;
            g.shrapnel[0] = {at(4, 92 - height), motion(at(32, 0), speed), 150, false, 9};
            int lowest = 0;
            for (int i = 0; i < 150 && g.shrapnel[0].ticksLeft; ++i) {
                g.safe = 1000;
                g.tick({});
                lowest = g.shrapnel[0].pos.y / scale;
                if (g.shrapnel[0].pos.x > 300 * scale)
                    break;
            }
            return lowest - (92 - height);
        };
        CHECK(bend(70, 60) > bend(110, 60) && bend(110, 60) > bend(200, 60) && bend(200, 60) > 3);
        Game g = orbiting();
        g.shrapnel[0] = {at(100, 92), at(4, 0), 150, false, 9};
        for (int i = 0; i < 15; ++i)
            g.tick({});
        CHECK(!g.shrapnel[0].ticksLeft);
    }
    // Saucers fly round it, whatever height they come in at.
    for (const bool small : {false, true})
        for (int height = 20; height <= 164; height += 12) {
            char line[40];
            std::snprintf(line, sizeof line, "%s 20 %d\n", small ? "smallsaucer" : "saucer", height);
            Game g = orbiting(line, height);
            const Foe &f = g.foes[2];
            int crossings = 0;
            for (int i = 0; i < 60 * hz; ++i) {
                g.safe = 9;
                const int before = f.pos.x;
                g.tick({});
                crossings += f.pos.x < before - 200 * scale || f.pos.x > before + 200 * scale;
                CHECK(f.waiting || away(f.pos) >= sunRadius + radius(f.type));
            }
            CHECK(crossings >= (small ? 1 : 3)); // A small one goes wherever it likes.
        }
    {
        Level level = levels().levels[0];
        level.sun = true;
        CHECK(!strcmp(flaw(level), "Only a level in space can have a sun"));
        level = levels().levels[levelNamed("The Milky Way")];
        level.sun = true;
        CHECK(!strcmp(flaw(level), "Something starts too close to the sun"));
        level.cow = {210, 92};
        level.herd[0] = level.herd[1] = level.herd[2] = {135, 49};
        CHECK(!strcmp(flaw(level), "Something starts too far from the sun to go round it"));
    }
}
static void checkSpace() {
    const auto speed = [](const Game &g) { return root(square(g.drift)) * 16 * hz / scale; };
    {
        // He speeds up while he pushes, then drifts on, and pushing back stops him.
        Game g = afloat();
        CHECK(g.space && !g.drift.x);
        for (auto &f : g.foes)
            f.rising = 1000; // Out of the way
        for (int i = 0; i < 10; ++i)
            g.tick({.dx = 1});
        const int fast = g.drift.x;
        CHECK(std::abs(speed(g) - 48) < 3 && !g.drift.y);
        for (int i = 0; i < 10; ++i) {
            const Point before = g.player;
            g.tick({});
            CHECK(g.player.x == before.x + fast && g.player.y == before.y);
        }
        for (int i = 0; i < 10; ++i)
            g.tick({.dx = -1});
        CHECK(!g.drift.x);
        // There is a limit in every direction.
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy) {
                for (int i = 0; i < 80; ++i) {
                    g.tick({.dx = dx, .dy = dy});
                    CHECK(speed(g) < 121);
                    CHECK(g.player.x >= 0 && g.player.x < width * scale);
                    CHECK(g.player.y >= 0 && g.player.y < height * scale);
                }
                CHECK((!dx && !dy) || speed(g) > 115);
            }
    }
    {
        // Off one side and back on the other
        Game g = afloat();
        for (auto &f : g.foes)
            f.rising = 1000;
        g.player = at(319, 1);
        g.drift = {600, -600};
        g.tick({});
        CHECK(g.player.x == 319 * scale + 600 - width * scale);
        CHECK(g.player.y == scale - 600 + height * scale);
        // An asteroid goes right out of sight first.
        Foe &f = g.foes[0];
        f.rising = 0;
        f.wanderTicks = 1;
        f.pos = at(335, 60);
        f.velocity = {200, 0};
        g.tick({});
        CHECK(f.pos.x == 335 * scale + 200);
        g.tick({});
        CHECK(f.pos.x == 335 * scale + 400 - 352 * scale);
    }
    // Each asteroid breaks into two or three boulders, and those into pebbles.
    int pairs = 0, triples = 0;
    for (uint32_t seed = 1; seed <= 200; ++seed) {
        Game g = afloat(seed);
        for (int i = 1; i < 3; ++i)
            g.foes[i].alive = false;
        g.calves[0] = {at(160, 170), {1, 0}, 0, true}; // Keeps the level going
        const auto count = [&](FoeType type) {
            int n = 0;
            for (auto &f : g.foes)
                n += f.alive && f.type == type;
            return n;
        };
        for (FoeType type : {FoeType::Asteroid, FoeType::Boulder, FoeType::Pebble}) {
            const int before = count(type);
            const FoeType next = FoeType(int(type) + 1);
            for (int n = before; n; --n) {
                g.safe = 1000;
                for (auto &f : g.foes)
                    if (f.alive && f.type == type) {
                        f.rising = 0;
                        for (auto &s : g.shots)
                            s = {};
                        g.shots[0] = {f.pos = at(100, 60), at(1, 0), true};
                        break;
                    }
                const int smaller = count(next), score = g.score;
                // Only the one in the way of the shot can be hit.
                for (auto &f : g.foes)
                    f.rising = f.alive && f.pos.x == 100 * scale && f.pos.y == 60 * scale ? 0 : 1000;
                g.tick({});
                CHECK(count(type) == n - 1);
                CHECK(g.score - score == (type == FoeType::Asteroid ? 20 : type == FoeType::Boulder ? 50 : 100));
                const int made = type == FoeType::Pebble ? 0 : count(next) - smaller;
                CHECK(type == FoeType::Pebble || made == 2 || made == 3);
                pairs += made == 2;
                triples += made == 3;
            }
        }
        CHECK(!g.enemies());
    }
    CHECK(pairs > 200 && triples > 200);
    // There is always room for the pieces, whatever is shot and in whatever order.
    for (uint32_t seed = 1; seed <= 60; ++seed) {
        Game g = afloat(seed);
        for (int i = 0; i < 4000 && g.phase == Phase::Playing; ++i) {
            g.safe = 1000;
            const Foe *target = nullptr;
            for (auto &f : g.foes)
                if (f.solid() && (!target || f.type < target->type))
                    target = &f;
            if (target && i % 3 == 0)
                g.shots[0] = {target->pos, at(1, 0), true};
            g.tick({.dx = i / 40 % 3 - 1, .dy = i / 25 % 3 - 1});
            for (auto &f : g.foes)
                if (f.alive) {
                    CHECK(f.pos.x >= -16 * scale && f.pos.x <= (width + 16) * scale);
                    CHECK(f.pos.y >= -16 * scale && f.pos.y <= (height + 16) * scale);
                    CHECK(f.velocity.x || f.velocity.y);
                }
        }
        CHECK(g.phase != Phase::Playing);
    }
    // While he crosses an edge, he can be touched and can catch calves on both sides.
    for (int side = 0; side < 2; ++side) {
        Game g = afloat();
        for (int i = 1; i < 3; ++i)
            g.foes[i].alive = false;
        g.player = side ? at(2, 90) : at(160, 182);
        g.foes[0].pos = side ? at(322, 90) : at(160, 0);
        g.foes[0].wanderTicks = 1;
        g.foes[0].velocity = at(0, 0);
        g.foes[0].velocity.x = 1;
        Game calf = g;
        g.tick({});
        CHECK(g.lives == 2);
        calf.foes[0].pos = at(100, 60);
        calf.calves[0] = {side ? at(317, 90) : at(160, 2), {1, 0}, 0, true};
        calf.tick({});
        CHECK(calf.saved == 1 && calf.lives == 3);
    }
    // Calves drift slowly and cross the edges too. An asteroid kills one.
    for (uint32_t seed = 1; seed <= 20; ++seed) {
        Game g = afloat(seed);
        for (int i = 1; i < 3; ++i)
            g.foes[i].alive = false;
        g.foes[0].rising = 100000;
        g.player = at(160, 92);
        g.calves[0] = {at(20, 20), {}, 0, true};
        g.tick({});
        const Point way = g.calves[0].velocity;
        const int pace = root(square(way)) * 16 * hz / scale;
        CHECK(pace >= 6 && pace <= 16);
        for (int i = 0; i < 2000; ++i) {
            g.player = {(g.calves[0].pos.x + 160 * scale) % (width * scale), g.player.y};
            g.tick({});
            CHECK(g.calves[0].alive && g.calves[0].velocity.x == way.x && g.calves[0].velocity.y == way.y);
            CHECK(g.calves[0].pos.x >= -4 * scale && g.calves[0].pos.x <= (width + 4) * scale);
            CHECK(g.calves[0].pos.y >= -4 * scale && g.calves[0].pos.y <= (height + 4) * scale);
        }
        g.foes[0].rising = 0;
        g.foes[0].pos = g.calves[0].pos;
        g.tick({});
        CHECK(g.lost == 1 && !g.calves[0].alive);
    }
    // What needs the ground cannot be in space, nor asteroids over a field.
    {
        Level level = levels().levels[0];
        level.threats[0].type = FoeType::Asteroid;
        CHECK(!strcmp(flaw(level), "Asteroids and saucers can only be in space"));
        level.space = true;
        CHECK(!strcmp(flaw(level), "There can be no hedges or cheese in space"));
        for (Tile &tile : level.field.tiles)
            tile = Tile::Stars;
        CHECK(!strcmp(flaw(level), "Only asteroids and saucers can be in space"));
        level.foes = 1;
        CHECK(!flaw(level));
        level.tea = {60, 60};
        CHECK(!strcmp(flaw(level), "Grass and tea need the ground beneath them"));
        level.tea = {};
        level.buried = 3;
        CHECK(!strcmp(flaw(level), "Zombies cannot be buried in space"));
    }
    // Touching one costs a life, and he starts again at rest.
    Game g = afloat();
    g.drift = {300, 0};
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.lives == 2 && g.phase == Phase::Ready && !g.drift.x);
}
// Things that cross the edges leave nothing behind, in any mode.
template <int Colours> static void checkSpaceDrawing() {
    static uint16_t pages[2][Surface<Colours>::words], clean[Surface<Colours>::words];
    static Canvas<Colours> turns[2], fresh;
    turns[0].init(pages[0]);
    turns[1].init(pages[1]);
    Game g = afloat(5);
    for (int i = 0; i < 400; ++i) {
        g.safe = 100;
        g.tick({.dx = i / 60 % 3 - 1, .dy = i / 45 % 3 - 1, .aim = at(i % 320, 90), .fire = true});
        turns[i % 2].render(g);
        if (i % 5 == 4) {
            fresh.init(clean);
            fresh.render(g);
            CHECK(!memcmp(pages[i % 2], clean, sizeof clean));
        }
    }
}
template <int Colours> static void checkWords() {
    static uint16_t pages[2][Surface<Colours>::words], clean[Surface<Colours>::words];
    static Canvas<Colours> turns[2], fresh;
    turns[0].init(pages[0]);
    turns[1].init(pages[1]);
    Game g = facingAI();
    g.foes[0].wanderTicks = 1000;
    constexpr int row = Surface<Colours>::words / 200, bottom = 192 * row;
    int page = 0;
    const auto matches = [&] {
        for (int i = 0; i < 2; ++i, page ^= 1)
            turns[page].render(g);
        fresh.init(clean);
        fresh.render(g);
        fresh.render(g);
        return !memcmp(pages[page], clean, sizeof clean) && !memcmp(pages[page ^ 1], clean, sizeof clean);
    };
    CHECK(matches());
    static uint16_t hedge[Surface<Colours>::words];
    memcpy(hedge, clean, sizeof clean);
    for (int i = 1; i < int(Phrase::Count); ++i) {
        g.speech.phrase = Phrase(i);
        turns[page].render(g);
        page ^= 1;
        g.aim = at(100 + 10 * i, 180); // The crosshair crosses the words.
        CHECK(matches());
        CHECK(memcmp(hedge + bottom, clean + bottom, 8 * row * 2));
        g.aim = at(220, 92);
        if (i % 2)
            continue; // Straight on to the next
        g.speech.phrase = Phrase::None;
        CHECK(matches());
        CHECK(!memcmp(hedge, clean, sizeof clean));
    }
}

int main() {
    // The shortcuts for a 68000 must agree with ordinary arithmetic.
    for (int r = 1; r < 8192; ++r)
        CHECK(root(r * r) == r && root(r * r - 1) == r - 1 && root(r * r + r) == r);
    static_assert(root(0) == 0 && root(8192 * 8192 - 1) == 8191);
    for (uint32_t n : {0u, 99u, 65535u, 65536u, 16777215u, UINT32_MAX})
        for (int divisor : {1, 6, 51, 304, 65535})
            CHECK(remainder(n, divisor) == int(n % divisor) && quotient(n, divisor) == n / divisor);
    CHECK(over(-7, 2) == -3 && over(times(-5120, 24576), 5120) == -24576);

    checkCan();
    checkZombies();
    checkTriangles();
    checkGrinners();
    checkRats();
    checkHedges();
    checkHerdOfThree();
    checkMandelbrot();
    checkAI();
    checkPhrases();
    checkSpace();
    checkSaucers();
    checkSun();
    checkSpaceDrawing<16>();
    checkSpaceDrawing<256>();
    checkSpaceDrawing<65536>();
    checkWords<16>();
    checkWords<256>();
    checkWords<65536>();
    for (char c : {'-', '.', '\'', '!', '?'})
        CHECK(glyph(c) && legible(c));
    CHECK(!legible(',') && !legible('#'));
    checkSheep();
    checkTea();
    checkWeapons();
    testGrass();
    checkDogs();
    checkPointBlankAim();
    checkShotRange();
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
    g.foes[0].type = FoeType::Rustler;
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
    g.level = levelNamed("Split Herd");
    g.load();
    g.tick({.enter = true});
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Clear && g.score == 2000);
    g.tick({.enter = true});
    CHECK(g.phase == Phase::Ready && g.level == 2 && g.enemies() == 3 && g.exposed() == 5);
    g.tick({.enter = true});
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Clear && g.score == 4250);
    g.tick({.enter = true});
    CHECK(g.level == 3 && g.space && g.enemies() == 3 && g.exposed() == 2);
    for (const auto &f : g.foes)
        CHECK(!f.alive || f.type == FoeType::Boulder);
    g.tick({.enter = true});
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Clear && g.score == 5750);
    g.tick({.enter = true});
    CHECK(g.level == 4 && !g.space && g.enemies() == 5 && g.exposed() == 5);
    for (const auto &f : g.foes)
        CHECK(!f.alive || f.type == FoeType::Snake);
    g.tick({.enter = true});
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Clear && g.score == 8000);
    g.tick({.enter = true});
    CHECK(g.level == 5 && g.grass.available && g.exposed() == 2 && g.enemies() == 2);
    g.tick({.enter = true});
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Clear && g.grass.available && g.score == 9500);
    while (g.phase != Phase::Victory) {
        int level = g.level;
        g.tick({.enter = true});
        CHECK(g.phase == Phase::Ready && g.level == level + 1);
        CHECK(g.cup.available == bool(levels().levels[g.level].tea));
        g.tick({.enter = true});
        for (auto &f : g.foes)
            f.alive = false;
        for (auto &c : g.calves)
            c.alive = false;
        g.buried = 0;
        g.tick({});
    }
    CHECK(g.level == Game::levelCount() - 1);
    g.tick({.enter = true});
    CHECK(g.level == 0 && g.phase == Phase::Ready);
    g = playing();
    for (auto &f : g.foes)
        f.alive = false;
    static uint16_t pixels[64000];
    Canvas<65536> canvas;
    canvas.init(pixels);
    // A long set of levels can bring in more than 99999 points.
    uint16_t digits[24];
    g.score = 101500;
    canvas.render(g);
    memcpy(digits, pixels + 7 * width + 93, sizeof digits);
    g.score = 1500;
    canvas.render(g);
    CHECK(memcmp(digits, pixels + 7 * width + 93, sizeof digits));
    g.score = 0;
    for (int i = 0; i < 5000; ++i) {
        g.tick({});
        CHECK(g.saved + g.lost + g.exposed() == 3);
        for (auto &c : g.calves)
            if (c.alive)
                CHECK(within(c.pos, 4));
        if (!(i % 25))
            canvas.render(g);
    }
}
