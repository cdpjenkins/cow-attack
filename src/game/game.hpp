#pragma once
#include <stdint.h>
#include "audio/mixer.hpp"

namespace cow {
constexpr int width = 320, height = 184, hud = 16, scale = 256, hz = 25;
constexpr int maxFoes = 8, maxCalves = 8, maxShots = 16;
struct Point {
    int x, y;
    Point operator+(Point b) const { return {x + b.x, y + b.y}; }
    Point operator-(Point b) const { return {x - b.x, y - b.y}; }
    Point pixels() const { return {x / scale, y / scale}; }
};
constexpr Point at(int x, int y) { return {x * scale, y * scale}; }
struct Input {
    int dx = 0, dy = 0;
    Point aim = at(220, 92);
    bool fire = false, enter = false;
};
enum class Phase { Ready, Playing, Clear, Victory, Over };
struct Calf {
    Point pos, velocity;
    int turns;
    bool alive;
};
enum class FoeType { Stampeder, Rustler, Dog, Snake };
enum class SnakeState { Wandering, Preparing, Striking, Recovering, Eating };
struct Snake {
    SnakeState state = SnakeState::Wandering;
    Point lock{}, start{};
    unsigned age = 0;
    bool finished = false;
};
struct Foe {
    Point pos, velocity;
    FoeType type;
    bool alive;
    bool fleeing = false;
    int wanderTicks = 0;
    unsigned gait = 0;
    Snake snake{};
};
struct Shot {
    Point pos, velocity;
    bool active;
};
constexpr int calfEffectTicks = 15;
struct Effect {
    Point pos;
    int ticks;
    bool saved;
};
// Visual event ages saturate so a completed one-shot never reappears.
struct VisualEvent {
    Point pos{};
    unsigned age = UINT32_MAX;
    void advance() {
        if (age != UINT32_MAX)
            ++age;
    }
};
constexpr int maxLives = 9;
struct Grass {
    Point pos{};
    bool available = false;
};
struct Game {
    unsigned sounds = Moo; // Initial Ready screen, then one mask per tick.
    Grass grass{};
    int grazing = 0;
    VisualEvent extraLife{};
    Phase phase = Phase::Ready;
    int level = 0, lives = 3, score = 0, checkpoint = 0, saved = 0, lost = 0, cooldown = 0;
    uint32_t seed = 1, random = 1;
    Point player{}, aim = at(220, 92), direction = {8 * scale, 0};
    Point facing{0, 1};
    bool walking = false;
    uint32_t poseAge = 0, fieldAge = 0;
    Calf calves[maxCalves]{};
    Foe foes[maxFoes]{};
    Shot shots[maxShots]{};
    VisualEvent blasts[maxFoes]{}, death{};
    unsigned flashAge = UINT32_MAX;
    Point lastFacing{};
    Effect effects[maxCalves]{};
    explicit Game(uint32_t initial = 1);
    void tick(Input input);
    const Calf *targetCalf(const Foe &foe) const;
    int enemies() const;
    int exposed() const;
    void load();
};
} // namespace cow
