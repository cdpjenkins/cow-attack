// Mr Cat: where he goes, when he shoots and what kills him.
#include "game/level.hpp"
#include "game/movement.hpp"
#include "view/view.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
using namespace cow;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x);                            \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while (0)
// The first field with Mr Cat, and one foe far away to keep it going. The calf stays put.
static Game together(Point cat = at(110, 92), FoeType type = FoeType::Dog) {
    Level level = levels().levels[0];
    level.cat = {int16_t(cat.x / scale), int16_t(cat.y / scale)};
    level.foes = level.calves = 1;
    level.herd[0] = {30, 30};
    level.threats[0] = {type, {285, 160}, 0, 0};
    CHECK(!flaw(level));
    Game g;
    g.begin(level);
    CHECK(g.cat.alive && g.phase == Phase::Ready);
    g.tick({.enter = true});
    return g;
}
static void hold(Game &g) {
    for (auto &f : g.foes) {
        f.pos = at(290, 165);
        f.velocity = {};
        f.wanderTicks = 100;
    }
    g.calves[0] = {at(30, 30), {}, 100, true};
}
static int apart(Point a, Point b) { return root(square(a - b)) / 16; }

static void following() {
    // Each way in turn, he keeps up without getting under Mr Cow's feet.
    for (Point way : {Point{1, 0}, Point{0, 1}, Point{-1, -1}, Point{1, 1}, Point{-1, 0}, Point{0, -1}}) {
        Game g = together();
        g.player = at(160 - 60 * way.x, 92 - 40 * way.y);
        g.cat.pos = g.player + at(-40 * way.x, way.x ? 0 : -40 * way.y);
        g.cat.pos = clear(g.cat.pos, catBody);
        for (int i = 0; i < 6 * hz; ++i) {
            hold(g);
            g.tick({.dx = i < 30 ? way.x : 0, .dy = i < 30 ? way.y : 0});
            CHECK(g.cat.alive && apart(g.cat.pos, g.player) < 110);
        }
        CHECK(apart(g.cat.pos, g.player) >= 28 && apart(g.cat.pos, g.player) <= 70);
        // With nothing to do, he sits down.
        const Point seat = g.cat.pos;
        for (int i = 0; i < 2 * hz; ++i) {
            hold(g);
            g.tick({});
            CHECK(!g.cat.velocity.x && !g.cat.velocity.y);
        }
        CHECK(!square(g.cat.pos - seat));
    }
    // He makes room, even in a corner.
    Game g = together();
    g.player = at(24, 24);
    g.cat.pos = at(26, 25);
    for (int i = 0; i < 2 * hz; ++i) {
        hold(g);
        g.tick({});
    }
    CHECK(apart(g.cat.pos, g.player) >= 28);
}

static void noticing() {
    // There is a rat just beyond a dog that is running at him. However far away it is, he must
    // not run into it before he can think again.
    for (int gap = 24; gap <= 72; ++gap) {
        Game g = together();
        g.player = at(190, 92);
        g.cat.pos = at(130, 92);
        g.cat.velocity = {};
        g.calves[0] = {at(290, 30), {}, 100, true};
        while (g.fieldAge % 8) // He thinks on the next tick.
            ++g.fieldAge;
        g.foes[0].pos = at(130 - gap, 92);
        g.foes[0].velocity = motion(at(1, 0), 70);
        g.foes[1] = {at(124 - gap, 92), {}, FoeType::Rat, true};
        for (int i = 0; i < 8; ++i)
            g.tick({});
        CHECK(g.cat.alive);
    }
}

static void avoiding() {
    // Something slow walks straight at him from any side. He gets out of the way for at least
    // two seconds, which is longer than anything in the game goes after him.
    for (FoeType type : {FoeType::Stampeder, FoeType::Zombie, FoeType::Sheep, FoeType::Mandelbrot,
                         FoeType::Dog, FoeType::Shard, FoeType::Rustler})
        for (Point way : {Point{1, 0}, Point{0, 1}, Point{-1, 0}, Point{0, -1}, Point{1, 1}, Point{-1, 1}}) {
            Game g = together();
            g.player = at(160, 92);
            g.cat.pos = at(110, 92);
            Point foe = g.cat.pos + at(-50 * way.x, -50 * way.y);
            for (int i = 0; i < 2 * hz; ++i) {
                hold(g);
                foe = foe + motion(g.cat.pos - foe, 40); // Faster than any but the smallest rats
                g.foes[0] = {foe, motion(g.cat.pos - foe, 40), type, true};
                g.foes[0].health = 99;
                g.safe = 10; // Mr Cow is not the point here
                g.tick({});
                CHECK(g.cat.alive);
            }
        }
    // He steps off the line of a snake that is about to strike.
    {
        Game g = together(at(110, 92), FoeType::Snake);
        for (int i = 0; i < 2 * hz; ++i) {
            const Snake was = g.foes[0].snake;
            hold(g);
            g.foes[0].pos = i ? g.foes[0].pos : at(80, 92);
            if (!i)
                g.foes[0].snake = {SnakeState::Preparing, g.cat.pos, at(80, 92), 0};
            else
                g.foes[0].snake = was;
            g.foes[0].pos = at(80, 92);
            g.tick({});
            CHECK(g.cat.alive);
        }
    }
    // He keeps away from a sheep, which could go off at any time, and a launched can.
    {
        Game g = together(at(110, 92), FoeType::Sheep);
        for (int i = 0; i < 2 * hz; ++i) {
            hold(g);
            g.foes[0].pos = at(90, 92);
            g.tick({});
        }
        CHECK(g.cat.alive && apart(g.cat.pos, at(90, 92)) > shrapnelRange);
    }
    {
        Game g = together(at(110, 92), FoeType::Can);
        g.foes[0].pos = at(40, 92);
        g.foes[0].velocity = motion(at(32, 0), launchSpeed);
        g.foes[0].can = {CanState::Shaken, 0};
        g.player = at(110, 140);
        for (int i = 0; i < hz; ++i)
            g.tick({});
        CHECK(g.cat.alive);
    }
}

static void shooting() {
    Game g = together();
    const auto count = [&] {
        int mine = 0;
        for (const auto &s : g.shots)
            mine += s.active && s.feline;
        return mine;
    };
    // Never without the button, and half as often as Mr Cow with it
    for (int i = 0; i < 2 * hz; ++i) {
        hold(g);
        g.tick({.aim = at(200, 30)});
        CHECK(!count());
    }
    int his = 0, cows = 0;
    for (int i = 0; i < 4 * hz; ++i) {
        hold(g);
        g.tick({.aim = at(200, 30), .fire = true});
        his += g.cat.flash == 0;
        cows += g.flashAge == 0;
        CHECK(count() <= 2);
    }
    CHECK(his == 10 && cows == 20);
    // Both of them aim at the crosshair.
    g = together();
    hold(g);
    g.tick({.aim = at(140, 30), .fire = true});
    for (const auto &s : g.shots)
        if (s.active) {
            const Point way = at(140, 30) - (s.pos - s.velocity);
            const int turn = way.x / 256 * (s.velocity.y / 16) - way.y / 256 * (s.velocity.x / 16);
            CHECK(turn > -200 && turn < 200);
        }
    // He carries on while Mr Cow eats, always with plasma, and gets nothing from the tea.
    g = together();
    g.grazing = hz;
    g.arsenal.owned[int(Weapon::Laser)] = true;
    g.arsenal.selected = Weapon::Laser;
    g.tea = teaTicks;
    hold(g);
    g.tick({.aim = at(140, 30), .fire = true});
    CHECK(count() == 1 && !g.beam.ticks && g.shots[0].feline && !g.shots[0].strong);
    // With the crosshair right on top of him, he keeps his aim.
    const Point before = g.cat.direction;
    g.tick({.aim = g.cat.pos, .fire = true});
    CHECK(!square(g.cat.direction - before) && !g.cat.velocity.x);
    // His shots score like any others.
    g = together();
    hold(g);
    g.foes[0].pos = at(110, 60);
    const int score = g.score;
    for (int i = 0; i < 8; ++i)
        g.tick({.aim = at(110, 60), .fire = i == 0});
    CHECK(!g.foes[0].alive && g.score == score + 150);
}

static void dying() {
    // Anything that would hurt Mr Cow kills him. The level goes on without him.
    for (int i = 0; i <= int(FoeType::Shard); ++i) {
        const FoeType type = FoeType(i);
        if (spaceborne(type) || isRat(type))
            continue;
        Game g = together();
        hold(g);
        g.foes[0] = {g.cat.pos, {}, type, true};
        g.foes[0].wanderTicks = type == FoeType::Grenade ? fuseTicks : 100;
        g.foes[0].health = 99;
        g.tick({});
        CHECK(!g.cat.alive && g.lives == 3 && g.phase == Phase::Playing && !g.catDeath.age);
        CHECK(g.sounds & Yowl);
        for (int n = 0; n < hz; ++n) {
            hold(g);
            g.foes[0].alive = true;
            g.tick({.aim = at(200, 30), .fire = true});
            for (const auto &s : g.shots)
                CHECK(!s.feline || !s.active);
        }
        CHECK(!g.cat.alive);
    }
    // Neither a zombie under the ground nor a grenade in the air can.
    for (FoeType type : {FoeType::Zombie, FoeType::Grenade}) {
        Game g = together();
        hold(g);
        g.foes[0] = {g.cat.pos, {}, type, true};
        g.foes[0].rising = type == FoeType::Zombie ? riseTicks : 0;
        g.foes[0].wanderTicks = fuseTicks + 10;
        g.tick({});
        CHECK(g.cat.alive);
    }
    // Shrapnel is used up. One hit is enough, even if he was not looking.
    Game g = together();
    hold(g);
    g.shrapnel[0] = {g.cat.pos, {}, 5, false};
    g.shrapnel[1] = {g.cat.pos, {}, 5, true};
    g.tick({});
    CHECK(!g.cat.alive && !g.shrapnel[0].ticksLeft && g.shrapnel[1].ticksLeft);
    // A snake that is closer to him than to anybody else strikes at him, then lies still to eat.
    g = together(at(110, 92), FoeType::Snake);
    hold(g);
    g.foes[0].pos = at(80, 92);
    g.player = at(200, 140);
    g.tick({});
    CHECK(g.foes[0].snake.state == SnakeState::Preparing && g.foes[0].snake.lock.x < at(120, 0).x);
    g.foes[0].snake.state = SnakeState::Striking;
    g.foes[0].pos = g.foes[0].snake.start = g.cat.pos;
    g.tick({});
    CHECK(!g.cat.alive && g.foes[0].snake.state == SnakeState::Eating);
}

static void hunting() {
    // He goes after a rat of any size and eats it, which scores the same as shooting it.
    for (FoeType type : {FoeType::Rat, FoeType::BigRat, FoeType::GiantRat})
        for (Point from : {at(160, 92), at(60, 92), at(110, 42), at(150, 132)}) {
            Game g = together(at(110, 92), type);
            g.foes[1] = {at(290, 165), {}, FoeType::Stampeder, true}; // Keeps the level going
            g.player = at(140, 110);
            g.foes[0].pos = from;
            int ticks = 0;
            for (; g.foes[0].alive && ticks < 3 * hz; ++ticks) {
                g.safe = 10;
                g.foes[1].pos = at(290, 165);
                g.tick({});
            }
            CHECK(!g.foes[0].alive && g.cat.alive && (g.sounds & Chewing));
            CHECK(g.score == (type == FoeType::Rat ? 200 : type == FoeType::BigRat ? 100 : 50));
            CHECK(g.blasts[0].age > 1000); // Nothing explodes
        }
    // He does not follow one far from Mr Cow.
    Game g = together(at(110, 92), FoeType::Rat);
    g.player = at(180, 92);
    for (int i = 0; i < 4 * hz; ++i) {
        g.foes[0].pos = at(60, 92);
        g.tick({});
    }
    CHECK(g.foes[0].alive && apart(g.cat.pos, g.player) < 90);
}
static void hunted() {
    // A foe that chases Mr Cow goes for whichever of them is nearer.
    for (FoeType type : {FoeType::Stampeder, FoeType::Sheep, FoeType::Mandelbrot, FoeType::Zombie, FoeType::Shard})
        for (bool near : {false, true}) {
            Game g = together(at(40, 92), type);
            g.player = at(280, 92);
            g.calves[0].pos = at(160, 30);
            g.foes[0].pos = near ? at(130, 92) : at(190, 92);
            const int x = g.foes[0].pos.x;
            for (int i = 0; i < hz; ++i)
                g.tick({});
            CHECK(near ? g.foes[0].pos.x < x : g.foes[0].pos.x > x);
        }
    // A dog leaves a calf for him and runs, without a warning above the calf. Without him, it
    // does not, and Mr Cow can still scare it off.
    Game g = together(at(110, 92));
    g.player = at(200, 160);
    g.foes[0].pos = at(60, 40);
    CHECK(g.chasesCat(g.foes[0]) && !g.targetCalf(g.foes[0]));
    const Point before = g.foes[0].pos;
    g.tick({});
    CHECK(g.foes[0].pos.x > before.x && apart(g.foes[0].pos, before) >= 2);
    g.cat.alive = false;
    CHECK(g.targetCalf(g.foes[0]) == &g.calves[0]);
    g.cat.alive = true;
    g.player = at(60, 70);
    g.tick({});
    CHECK(g.foes[0].fleeing && !g.chasesCat(g.foes[0]));
}

static void surviving() {
    // Bringing him through is worth 500, on top of the usual.
    for (bool alive : {false, true}) {
        Game g = together();
        g.cat.alive = alive;
        g.foes[0].alive = false;
        g.calves[0].pos = g.player;
        g.tick({});
        CHECK(g.phase == Phase::Clear && g.score == 1250 + (alive ? catBonus : 0));
    }
    // He is back when the level starts again, but not in a level without him.
    static const Level first = levels().levels[0];
    LevelSet &set = const_cast<LevelSet &>(levels());
    set.levels[0].cat = {110, 92};
    Game g;
    g.tick({.enter = true});
    CHECK(g.cat.alive);
    g.cat.alive = false;
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.lives == 2 && g.phase == Phase::Ready && g.cat.alive);
    set.levels[0] = first;
    g.load();
    CHECK(!g.cat.alive);
    // Zombies come up clear of him.
    for (uint32_t seed = 1; seed <= 40; ++seed) {
        Level level = first;
        level.cat = {40, 40};
        level.foes = 0;
        level.buried = 20;
        g = Game(seed);
        g.begin(level);
        g.tick({.enter = true});
        g.tick({});
        int rising = 0;
        for (const auto &f : g.foes)
            if (f.alive) {
                ++rising;
                CHECK(!touches(f.pos, g.cat.pos, 38));
            }
        CHECK(rising);
    }
}

template <int Colours> static void drawing() {
    static uint16_t with[Surface<Colours>::words], without[Surface<Colours>::words];
    static Canvas<Colours> a, b;
    a.init(with);
    b.init(without);
    Game g = together();
    for (int i = 0; i < 60; ++i) {
        g.tick({.aim = at(200, 30), .fire = true});
        Game empty = g;
        empty.cat.alive = false;
        a.render(g);
        b.render(empty);
        CHECK(memcmp(with, without, sizeof with));
    }
}
int main() {
    following();
    noticing();
    avoiding();
    shooting();
    dying();
    hunting();
    hunted();
    surviving();
    drawing<16>();
    drawing<256>();
    drawing<65536>();
}
