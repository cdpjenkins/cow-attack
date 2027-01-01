#include "game/game.hpp"
#include "game/level.hpp"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
using namespace cow;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            std::fprintf(stderr, "Snake check failed at %d: %s\n", __LINE__, #x);                  \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while (0)

static Game arena() {
    Game g;
    g.level = levelNamed("Snake in the Grass");
    g.load();
    for (auto &c : g.calves)
        c.alive = false;
    for (int i = 1; i < maxFoes; ++i)
        g.foes[i].alive = false;
    g.foes[0].pos = at(122, 92);
    g.tick({.enter = true});
    return g;
}

static void checkDodge() {
    Game g = arena();
    auto &f = g.foes[0];
    g.tick({});
    CHECK(f.snake.state == SnakeState::Preparing);
    CHECK(f.snake.lock.x == 160 * scale && f.snake.lock.y == 92 * scale);
    // A closer calf arriving during the warning must not redirect the strike.
    g.calves[0] = {at(122, 68), {}, 50, true};
    for (int i = 1; i < 12; ++i) {
        g.tick({.dy = 1});
        CHECK(f.snake.state == SnakeState::Preparing && f.pos.x == 122 * scale);
    }
    for (int i = 0; i < 7; ++i) {
        g.tick({});
        CHECK(f.snake.state == SnakeState::Striking && f.pos.y == 92 * scale);
        if (!i)
            CHECK(f.velocity.x == 180 * scale / hz);
    }
    CHECK(f.pos.x == 170 * scale && g.lives == 3 && g.lost == 0);
    for (int i = 0; i < hz; ++i) {
        g.tick({});
        CHECK(f.snake.state == SnakeState::Recovering && f.pos.x == 170 * scale);
    }
    g.tick({});
    CHECK(f.snake.state == SnakeState::Preparing);
}

static void checkMeal() {
    Game g = arena();
    auto &f = g.foes[0];
    g.calves[0] = {at(122, 62), {}, 100, true};
    g.tick({});
    CHECK(f.snake.lock.y == 62 * scale);
    for (int i = 0; i < 20 && !g.lost; ++i)
        g.tick({});
    CHECK(g.lost == 1 && f.snake.state == SnakeState::Eating);
    Point p = f.pos;
    for (int i = 1; i < 2 * hz; ++i) {
        g.tick({});
        CHECK(f.snake.state == SnakeState::Eating && f.pos.x == p.x && f.pos.y == p.y);
    }
    g.tick({});
    CHECK(f.snake.state == SnakeState::Wandering && (f.velocity.x || f.velocity.y));
}

static void checkContact() {
    for (auto state : {SnakeState::Wandering, SnakeState::Preparing, SnakeState::Striking,
                       SnakeState::Eating, SnakeState::Recovering}) {
        Game g = arena();
        auto &f = g.foes[0];
        f.pos = g.player;
        f.snake = {state, g.player, g.player};
        Game shot = g;
        shot.tick({.fire = true});
        CHECK(shot.lives == 3 && !shot.foes[0].alive && shot.score == 1200);
        g.tick({});
        CHECK(g.lives == 2 && g.phase == Phase::Ready && f.snake.state == SnakeState::Wandering);
    }
    Game g = arena();
    g.calves[0] = {g.foes[0].pos, {}, 100, true};
    g.tick({});
    CHECK(g.lost == 1 && g.lives == 3);
    g = arena();
    for (int i = 0; i < 20 && g.lives == 3; ++i)
        g.tick({});
    CHECK(g.lives == 2);
}

// Rats draw a snake away from a calf and it eats those it hits, but giants are too big.
static void checkRats() {
    auto beside = [](FoeType type) {
        Game g = arena();
        g.player = at(280, 160);
        g.foes[0].wanderTicks = 100;
        g.foes[1] = {at(122, 62), {}, type, true};
        g.foes[1].health = fullHealth(type);
        g.foes[1].wanderTicks = 100; // Stand still
        g.calves[0] = {at(90, 92), {}, 100, true};
        return g;
    };
    auto strike = [](Game &g) {
        for (int i = 0; i < 40 && g.foes[1].alive; ++i)
            g.tick({});
    };
    for (FoeType type : {FoeType::Rat, FoeType::BigRat}) {
        Game g = beside(type);
        const Foe &snake = g.foes[0], &rat = g.foes[1];
        g.calves[0].pos = at(88, 92);
        for (int i = 0; i < 4 && snake.snake.state == SnakeState::Wandering; ++i) {
            // It must look for rats before it settles for the calf.
            g.calves[0].alive = false;
            g.tick({});
        }
        g.calves[0].alive = true;
        CHECK(snake.snake.state == SnakeState::Preparing && snake.snake.lock.y == 62 * scale);
        const int score = g.score;
        strike(g);
        CHECK(!rat.alive && snake.snake.state == SnakeState::Eating && (g.sounds & Chewing));
        CHECK(g.score == score && !g.lost && g.lives == 3);
        for (int i = 1; i < 2 * hz; ++i) {
            g.tick({});
            CHECK(snake.snake.state == SnakeState::Eating);
        }
        g.tick({});
        CHECK(snake.snake.state != SnakeState::Eating);
    }
    // A nearer calf is a better meal.
    {
        Game g = beside(FoeType::Rat);
        g.calves[0].pos = at(142, 92);
        g.tick({});
        CHECK(g.foes[0].snake.state == SnakeState::Preparing);
        CHECK(g.foes[0].snake.lock.x == 142 * scale);
    }
    // It ignores a giant, even one in the way of a strike.
    {
        Game g = beside(FoeType::GiantRat);
        g.calves[0].alive = false;
        g.calves[1] = {at(300, 30), {}, 100, true};
        for (int i = 0; i < 4; ++i) {
            g.tick({});
            CHECK(g.foes[0].snake.state == SnakeState::Wandering);
        }
        g.foes[0].snake = {SnakeState::Striking, g.foes[1].pos, g.foes[0].pos};
        strike(g);
        CHECK(g.foes[1].alive);
    }
    // Only a strike eats a rat.
    for (auto state : {SnakeState::Wandering, SnakeState::Preparing, SnakeState::Recovering}) {
        Game g = beside(FoeType::Rat);
        g.calves[0].alive = false;
        g.calves[1] = {at(300, 30), {}, 100, true};
        g.foes[0].snake = {state, g.foes[0].pos, g.foes[0].pos};
        g.foes[1].pos = g.foes[0].pos;
        g.tick({});
        CHECK(g.foes[1].alive);
    }
    // Shooting the rat as it is struck still scores.
    {
        Game g = beside(FoeType::Rat);
        g.foes[0].pos = at(122, 80);
        g.foes[0].snake = {SnakeState::Striking, g.foes[1].pos, g.foes[0].pos};
        g.shots[0] = {g.foes[1].pos - at(0, 10), at(0, 8), true}; // From the far side
        const int score = g.score;
        g.tick({});
        CHECK(!g.foes[1].alive && g.score == score + 200);
        CHECK(g.foes[0].alive && g.foes[0].snake.state == SnakeState::Striking);
    }
}

// Every snake must leave the player time to react at the start.
static void checkStart() {
    for (int level = 0; level < Game::levelCount(); ++level)
        for (uint32_t seed = 1; seed <= 100; ++seed) {
            Game g(seed);
            g.level = level;
            g.load();
            g.tick({.enter = true});
            for (int i = 0; i < hz; ++i) {
                g.tick({});
                for (auto &f : g.foes)
                    CHECK(!f.alive || f.type != FoeType::Snake ||
                          f.snake.state == SnakeState::Wandering);
            }
        }
}

int main() {
    checkStart();
    checkDodge();
    checkMeal();
    checkRats();
    checkContact();
}
