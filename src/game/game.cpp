#include "game.hpp"
namespace cow {
namespace {
struct Spawn {
    FoeType type;
    Point pos;
};
struct Layout {
    int calves, enemies;
    Point herd[maxCalves];
    Spawn threats[maxFoes];
};
constexpr Layout levels[] = {
    {3,
     3,
     {at(90, 80), at(230, 80), at(160, 148)},
     {{FoeType::Stampeder, at(20, 20)},
      {FoeType::Stampeder, at(300, 20)},
      {FoeType::Stampeder, at(20, 164)}}},
    {4,
     4,
     {at(68, 60), at(252, 60), at(104, 146), at(216, 146)},
     {{FoeType::Stampeder, at(160, 8)},
      {FoeType::Stampeder, at(160, 176)},
      {FoeType::Rustler, at(16, 152)},
      {FoeType::Rustler, at(304, 152)}}},
    {5,
     3,
     {at(96, 76), at(224, 76), at(105, 143), at(215, 143), at(160, 13)},
     {{FoeType::Dog, at(14, 25)}, {FoeType::Dog, at(306, 25)}, {FoeType::Dog, at(160, 172)}}}};
constexpr int levelCount = sizeof(levels) / sizeof(levels[0]);
static_assert([] {
    for (const auto &level : levels)
        if (level.calves > maxCalves || level.enemies > maxFoes)
            return false;
    return true;
}());
constexpr int walk = 80, wander = 8, charge = 30, hunt = 24, bullet = 200;
constexpr int body = 6, calfRadius = 4, shotRadius = 1;
uint32_t next(uint32_t &state) {
    state = state * 1664525u + 1013904223u;
    return state >> 8;
}
// Use sixteenth-pixel distances so the largest squared field diagonal fits in 32 bits.
int square(Point d) {
    int x = d.x / 16, y = d.y / 16;
    return x * x + y * y;
}
bool touches(Point a, Point b, int radius) { return square(a - b) <= radius * radius * 256; }
int root(int n) {
    int r = 0;
    for (int bit = 4096; bit; bit >>= 1)
        if ((r + bit) * (r + bit) <= n)
            r += bit;
    return r;
}
// The root rounds down to a whole unit, so a short vector could step up to 41%
// too far. Doubling it until one component reaches 1024 keeps the error below
// 0.1% without changing its direction. Scaled products stay within 32 bits.
Point motion(Point d, int speed) {
    int x = d.x / 16, y = d.y / 16;
    if (!x && !y)
        return {};
    while (x > -1024 && x < 1024 && y > -1024 && y < 1024) {
        x *= 2;
        y *= 2;
    }
    int length = root(x * x + y * y);
    int step = speed * scale / hz;
    return {x * step / length, y * step / length};
}
int clamp(int v, int low, int high) { return v < low ? low : v > high ? high : v; }
void roam(Point &pos, Point &velocity, int &turns, int speed, int radius, uint32_t &rng) {
    constexpr Point headings[] = {{1, 0},  {1, 1},   {0, 1},  {-1, 1},
                                  {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
    if (!turns) {
        Point old = velocity;
        do {
            Point p = headings[next(rng) % 8];
            velocity = motion(at(p.x * 32, p.y * 32), speed);
        } while (velocity.x == old.x && velocity.y == old.y);
        turns = hz + next(rng) % (2 * hz + 1);
    }
    --turns;
    Point p = pos + velocity;
    if (p.x < radius * scale || p.x > (width - radius) * scale)
        velocity.x = -velocity.x;
    if (p.y < radius * scale || p.y > (height - radius) * scale)
        velocity.y = -velocity.y;
    pos = pos + velocity;
}
// At a fence choose the tangent that increases separation. On a tie,
// head towards the middle of the fence.
int alongFence(int delta, int position, int extent) {
    if (delta)
        return delta > 0 ? 1 : -1;
    return position < extent * scale / 2 ? 1 : -1;
}
void moveDog(Foe &dog, Game &game) {
    constexpr int approach = 35, escape = 65;
    Point away = dog.pos - game.player;
    // Separate thresholds prevent rapid switches at the edge of the danger zone.
    dog.fleeing = touches(dog.pos, game.player, dog.fleeing ? 72 : 48);
    dog.gait += dog.fleeing ? 2 : 1;
    if (dog.fleeing) {
        dog.wanderTicks = 0;
        // Contact after the player's step must still count. Shots resolve first.
        if (touches(dog.pos, game.player, 2 * body)) {
            dog.velocity = {};
            return;
        }
        dog.velocity = motion(away, escape);
        Point p = dog.pos + dog.velocity;
        if (p.x < body * scale || p.x > (width - body) * scale)
            dog.velocity = motion(at(0, alongFence(away.y, p.y, height)), escape);
        else if (p.y < body * scale || p.y > (height - body) * scale)
            dog.velocity = motion(at(alongFence(away.x, p.x, width), 0), escape);
    } else if (const Calf *target = game.targetCalf(dog)) {
        dog.velocity = motion(target->pos - dog.pos, approach);
    } else {
        roam(dog.pos, dog.velocity, dog.wanderTicks, approach, body, game.random);
        return;
    }
    dog.pos.x = clamp(dog.pos.x + dog.velocity.x, body * scale, (width - body) * scale);
    dog.pos.y = clamp(dog.pos.y + dog.velocity.y, body * scale, (height - body) * scale);
}

void moveFoe(Foe &f, Game &game) {
    if (f.type == FoeType::Dog) {
        moveDog(f, game);
        return;
    }
    const Calf *calf = game.targetCalf(f);
    Point target = calf ? calf->pos : game.player;
    f.velocity = motion(target - f.pos, f.type == FoeType::Rustler ? hunt : charge);
    f.pos = f.pos + f.velocity;
}
} // namespace
Game::Game(uint32_t initial) : seed(initial) { load(); }
void Game::load() {
    phase = Phase::Ready;
    random = seed;
    score = checkpoint;
    player = at(160, 92);
    direction = {8 * scale, 0};
    facing = {0, 1};
    walking = false;
    poseAge = fieldAge = 0;
    death = {};
    flashAge = UINT32_MAX;
    for (auto &burst : blasts)
        burst = {};
    saved = lost = cooldown = 0;
    const Layout &l = levels[level];
    for (int i = 0; i < maxCalves; ++i)
        calves[i] = {l.herd[i], {}, 0, i < l.calves};
    for (int i = 0; i < maxFoes; ++i)
        foes[i] = {l.threats[i].pos, {}, l.threats[i].type, i < l.enemies};
    for (auto &s : shots)
        s = {};
    for (auto &e : effects)
        e = {};
}
int Game::enemies() const {
    int n = 0;
    for (auto &f : foes)
        n += f.alive;
    return n;
}
int Game::exposed() const {
    int n = 0;
    for (auto &c : calves)
        n += c.alive;
    return n;
}
// Share the pursuit rule with the warning marker, including spawn-order ties.
const Calf *Game::targetCalf(const Foe &foe) const {
    if (!foe.alive || foe.type == FoeType::Stampeder || foe.fleeing)
        return nullptr;
    const Calf *target = nullptr;
    int best = 0x7fffffff;
    for (const auto &c : calves) {
        if (!c.alive)
            continue;
        int distance = square(c.pos - foe.pos);
        if (distance < best) {
            best = distance;
            target = &c;
        }
    }
    return target;
}
void Game::tick(Input in) {
    ++poseAge;
    death.advance();
    if (flashAge != UINT32_MAX)
        ++flashAge;
    for (auto &burst : blasts)
        burst.advance();
    for (auto &e : effects)
        if (e.ticks)
            --e.ticks;
    aim = in.aim;
    if (phase != Phase::Playing) {
        if (!in.enter)
            return;
        if (phase == Phase::Ready) {
            death = {};
            phase = Phase::Playing;
        } else if (phase == Phase::Clear) {
            ++level;
            checkpoint = score;
            next(seed);
            load();
        } else {
            next(seed);
            *this = Game(seed);
        }
        return;
    }
    ++fieldAge;
    bool moving = in.dx || in.dy;
    if (moving != walking)
        poseAge = 0;
    walking = moving;
    if (walking)
        facing = {in.dx, in.dy};
    player = player + motion(at(32 * in.dx, 32 * in.dy), walk);
    player.x = clamp(player.x, body * scale, (width - body) * scale);
    player.y = clamp(player.y, body * scale, (height - body) * scale);
    for (auto &c : calves)
        if (c.alive)
            roam(c.pos, c.velocity, c.turns, wander, calfRadius, random);
    Point delta = aim - player;
    if (square(delta))
        direction = motion(delta, bullet);
    if (cooldown)
        --cooldown;
    if (in.fire && !cooldown) {
        for (auto &s : shots)
            if (!s.active) {
                s = {player, direction, true};
                flashAge = 0;
                cooldown = hz / 5;
                break;
            }
    }
    for (auto &f : foes)
        if (f.alive)
            moveFoe(f, *this);
    // Sweep in travel order. Project each centre onto the shot segment in
    // sixteenth-pixels and compare entry distances, retaining spawn-order ties.
    for (auto &s : shots)
        if (s.active) {
            Foe *hit = nullptr;
            int first = 0x7fffffff;
            int vx = s.velocity.x / 16, vy = s.velocity.y / 16;
            int len = root(vx * vx + vy * vy);
            for (auto &f : foes)
                if (f.alive && len) {
                    Point d = f.pos - s.pos;
                    int x = d.x / 16, y = d.y / 16;
                    int along = (x * vx + y * vy) / len, side = (x * vy - y * vx) / len;
                    constexpr int radius = (body + shotRadius) * 16;
                    if (side > radius || side < -radius)
                        continue;
                    int half = root(radius * radius - side * side);
                    int entry = along > half ? along - half : 0;
                    if (along + half >= 0 && entry <= len && entry < first) {
                        first = entry;
                        hit = &f;
                    }
                }
            if (hit) {
                blasts[hit - foes] = {hit->pos, 0};
                hit->alive = false;
                score += hit->type == FoeType::Dog ? 150 : 100;
                s.active = false;
            }
            s.pos = s.pos + s.velocity;
            if (s.pos.x < 0 || s.pos.x >= width * scale || s.pos.y < 0 || s.pos.y >= height * scale)
                s.active = false;
        }
    for (auto &f : foes)
        if (f.alive && touches(player, f.pos, 2 * body)) {
            --lives;
            Point impact = player;
            lastFacing = facing;
            load();
            death = {impact, 0};
            if (!lives)
                phase = Phase::Over;
            return;
        }
    for (int i = 0; i < maxCalves; ++i) {
        Calf &c = calves[i];
        if (!c.alive)
            continue;
        bool rescue = touches(player, c.pos, body + calfRadius);
        bool trampled = false;
        for (auto &f : foes)
            if (f.alive && touches(f.pos, c.pos, body + calfRadius))
                trampled = true;
        if (!rescue && !trampled)
            continue;
        if (rescue) {
            ++saved;
            score += 250;
        } else
            ++lost;
        effects[i] = {c.pos, calfEffectTicks, rescue};
        c.alive = false;
    }
    if (!exposed() && !enemies()) {
        if (!lost)
            score += 1000;
        phase = level + 1 == levelCount ? Phase::Victory : Phase::Clear;
    }
}
} // namespace cow
