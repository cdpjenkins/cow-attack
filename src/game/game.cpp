#include "game.hpp"
namespace cow {
namespace {
struct Layout {
    int calves, stampede, rustlers;
    Point herd[maxCalves], threats[maxFoes];
};
constexpr Layout levels[] = {
    {3, 3, 0, {at(90, 80), at(230, 80), at(160, 148)}, {at(20, 20), at(300, 20), at(20, 164)}},
    {4,
     2,
     2,
     {at(68, 60), at(252, 60), at(104, 146), at(216, 146)},
     {at(160, 8), at(160, 176), at(16, 152), at(304, 152)}}};
static_assert(maxCalves >= 4 && maxFoes >= 4);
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
void moveCalf(Calf &c, uint32_t &rng) {
    constexpr Point headings[] = {{1, 0},  {1, 1},   {0, 1},  {-1, 1},
                                  {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
    if (!c.turns) {
        Point old = c.velocity;
        do {
            Point p = headings[next(rng) % 8];
            c.velocity = motion(at(p.x * 32, p.y * 32), wander);
        } while (c.velocity.x == old.x && c.velocity.y == old.y);
        c.turns = hz + next(rng) % (2 * hz + 1);
    }
    --c.turns;
    Point p = c.pos + c.velocity;
    if (p.x < calfRadius * scale || p.x > (width - calfRadius) * scale)
        c.velocity.x = -c.velocity.x;
    if (p.y < calfRadius * scale || p.y > (height - calfRadius) * scale)
        c.velocity.y = -c.velocity.y;
    c.pos = c.pos + c.velocity;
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
        foes[i] = {l.threats[i], {}, i >= l.stampede, i < l.stampede + l.rustlers};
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
    if (!foe.alive || !foe.rustler)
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
            moveCalf(c, random);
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
        if (f.alive) {
            const Calf *calf = targetCalf(f);
            Point target = calf ? calf->pos : player;
            f.velocity = motion(target - f.pos, f.rustler ? hunt : charge);
            f.pos = f.pos + f.velocity;
        }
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
                score += 100;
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
        phase = level == 1 ? Phase::Victory : Phase::Clear;
    }
}
} // namespace cow
