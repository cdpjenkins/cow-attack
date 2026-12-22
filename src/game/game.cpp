#include "movement.hpp"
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
    Grass grass{};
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
     {{FoeType::Dog, at(14, 25)}, {FoeType::Dog, at(306, 25)}, {FoeType::Dog, at(160, 172)}}},
    {5,
     5,
     {at(160, 155), at(72, 86), at(72, 20), at(248, 20), at(248, 86)},
     {{FoeType::Snake, at(122, 92)},
      {FoeType::Snake, at(18, 48)},
      {FoeType::Snake, at(302, 48)},
      {FoeType::Snake, at(44, 155)},
      {FoeType::Snake, at(276, 155)}}},
    {2,
     2,
     {at(68, 92), at(245, 92)},
     {{FoeType::Stampeder, at(302, 24)}, {FoeType::Stampeder, at(26, 160)}},
     {at(124, 92), true}}};
constexpr int levelCount = sizeof(levels) / sizeof(levels[0]);
static_assert([] {
    for (const auto &level : levels)
        if (level.calves > maxCalves || level.enemies > maxFoes)
            return false;
    return true;
}());
constexpr int walk = 80, wander = 8, bullet = 200;
constexpr int calfRadius = 4, shotRadius = 1;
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
    grazing = 0;
    extraLife = {};
    flashAge = UINT32_MAX;
    for (auto &burst : blasts)
        burst = {};
    saved = lost = cooldown = 0;
    const Layout &l = levels[level];
    grass = l.grass;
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
    if (!foe.alive || (foe.type != FoeType::Rustler && foe.type != FoeType::Dog) || foe.fleeing)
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
    sounds = 0;
    ++poseAge;
    death.advance();
    extraLife.advance();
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
    // Count full intervals since contact. Resume input on the reward tick.
    if (grazing && --grazing == 0) {
        ++lives;
        sounds |= ExtraLife;
        extraLife = {player, 0};
    }
    if (grazing)
        in.dx = in.dy = 0;
    bool moving = in.dx || in.dy;
    if (moving != walking)
        poseAge = 0;
    walking = moving;
    if (walking)
        facing = {in.dx, in.dy};
    player = player + motion(at(32 * in.dx, 32 * in.dy), walk);
    player.x = clamp(player.x, body * scale, (width - body) * scale);
    player.y = clamp(player.y, body * scale, (height - body) * scale);
    if (grass.available && lives < maxLives && touches(player, grass.pos, body + 5)) {
        grass.available = false;
        grazing = hz;
        sounds |= Chewing;
        walking = false;
        poseAge = 0;
        facing = grass.pos - player;
    }
    for (auto &c : calves)
        if (c.alive)
            roam(c.pos, c.velocity, c.turns, wander, calfRadius, random);
    Point delta = aim - player;
    if (square(delta))
        direction = motion(delta, bullet);
    if (cooldown)
        --cooldown;
    if (in.fire && !grazing && !cooldown) {
        for (auto &s : shots)
            if (!s.active) {
                s = {player, direction, true};
                sounds |= Plasma;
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
                sounds |= Explosion;
                blasts[hit - foes] = {hit->pos, 0};
                hit->alive = false;
                score += hit->type == FoeType::Snake ? 200 : hit->type == FoeType::Dog ? 150 : 100;
                s.active = false;
            }
            s.pos = s.pos + s.velocity;
            if (s.pos.x < 0 || s.pos.x >= width * scale || s.pos.y < 0 || s.pos.y >= height * scale)
                s.active = false;
        }
    for (auto &f : foes)
        if (f.alive && touches(player, f.pos, 2 * body)) {
            --lives;
            sounds = lives ? DeathCry : GameOver;
            Point impact = player;
            lastFacing = facing;
            // A retry resets the herd but never replaces a bitten tuft.
            Grass remaining = grass;
            load();
            grass = remaining;
            death = {impact, 0};
            if (!lives)
                phase = Phase::Over;
            return;
        }
    // Share one gallop rhythm across nearby Stampeders.
    if (fieldAge % 12 == 1)
        for (const auto &f : foes)
            if (f.alive && f.type == FoeType::Stampeder && touches(player, f.pos, 64))
                sounds |= Hooves;
    for (int i = 0; i < maxCalves; ++i) {
        Calf &c = calves[i];
        if (!c.alive)
            continue;
        bool rescue = touches(player, c.pos, body + calfRadius);
        bool trampled = false;
        for (auto &f : foes) {
            if (!f.alive || !touches(f.pos, c.pos, body + calfRadius))
                continue;
            if (!rescue && !trampled && f.type == FoeType::Dog)
                sounds |= Bark;
            trampled = true;
            if (!rescue && f.type == FoeType::Snake && f.snake.state == SnakeState::Striking) {
                f.snake.state = SnakeState::Eating;
                f.snake.age = 0;
                f.velocity = {};
            }
        }
        if (!rescue && !trampled)
            continue;
        if (rescue) {
            sounds |= Rescue;
            ++saved;
            score += 250;
        } else {
            ++lost;
            sounds |= Bleat;
        }
        effects[i] = {c.pos, calfEffectTicks, rescue};
        c.alive = false;
    }
    if (!grazing && !exposed() && !enemies()) {
        if (!lost) {
            score += 1000;
            sounds |= Perfect;
        }
        sounds |= Moo;
        phase = level + 1 == levelCount ? Phase::Victory : Phase::Clear;
    }
}
} // namespace cow
