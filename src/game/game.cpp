#include "movement.hpp"
namespace cow {
namespace {
constexpr int calfRadius = 4;
struct Spawn {
    FoeType type;
    Point pos, heading{}; // Only cans start with a heading
};
struct Layout {
    int calves, enemies;
    Point herd[maxCalves];
    Spawn threats[maxFoes];
    Treat grass{};
    Pickup pickup{};
    Treat cup{};
    int horde = 0; // Zombies in the ground
    int cheeses = 0;
    Point cheese[maxCheeses]{}; // Column and row
};
constexpr Layout levels[] = {
    {3,
     3,
     {at(90, 80), at(230, 80), at(160, 148)},
     {{FoeType::Stampeder, at(26, 26)},
      {FoeType::Stampeder, at(294, 26)},
      {FoeType::Stampeder, at(26, 166)}}},
    {4,
     4,
     {at(68, 60), at(252, 60), at(104, 146), at(216, 146)},
     {{FoeType::Stampeder, at(160, 24)},
      {FoeType::Stampeder, at(160, 168)},
      {FoeType::Rustler, at(24, 152)},
      {FoeType::Rustler, at(296, 152)}},
     {}, {at(196, 92), Weapon::Laser}},
    {5,
     3,
     {at(96, 76), at(224, 76), at(105, 143), at(215, 143), at(160, 28)},
     {{FoeType::Dog, at(24, 26)}, {FoeType::Dog, at(296, 26)}, {FoeType::Dog, at(160, 168)}},
     {}, {at(116, 92), Weapon::Laser}},
    {5,
     5,
     {at(166, 144), at(81, 86), at(79, 31), at(232, 33), at(245, 92)},
     {{FoeType::Snake, at(90, 143)},
      {FoeType::Snake, at(30, 64)},
      {FoeType::Snake, at(296, 52)},
      {FoeType::Snake, at(40, 156)},
      {FoeType::Snake, at(272, 163)}}},
    {2,
     2,
     {at(68, 92), at(245, 92)},
     {{FoeType::Stampeder, at(296, 26)}, {FoeType::Stampeder, at(26, 160)}},
     {at(124, 92), true}, {at(200, 92), Weapon::Laser}},
    {4,
     6,
     {at(108, 76), at(212, 76), at(108, 144), at(212, 144)},
     {{FoeType::Rat, at(24, 92)},
      {FoeType::Rat, at(296, 92)},
      {FoeType::Rat, at(110, 26)},
      {FoeType::Rat, at(210, 168)},
      {FoeType::Rustler, at(250, 24)},
      {FoeType::Rustler, at(40, 168)}},
     {}, {}, {}, 0,
     5,
     {{3, 2}, {16, 2}, {3, 8}, {16, 8}, {10, 9}}},
    {5,
     4,
     {at(54, 100), at(118, 151), at(151, 38), at(267, 41), at(268, 95)},
     {{FoeType::Sheep, at(26, 26)},
      {FoeType::Sheep, at(47, 24)},
      {FoeType::Sheep, at(290, 168)},
      {FoeType::Sheep, at(24, 168)}},
     {}, {}, {at(124, 92), true}},
    {4,
     5,
     {at(36, 40), at(284, 144), at(284, 40), at(36, 144)},
     {{FoeType::Can, at(100, 26), {0, 1}},
      {FoeType::Can, at(220, 164), {0, -1}},
      {FoeType::Can, at(290, 92), {-1, 0}},
      {FoeType::Rustler, at(160, 24)},
      {FoeType::Rustler, at(160, 168)}}},
    {4,
     1,
     {at(64, 48), at(256, 48), at(64, 140), at(256, 140)},
     {{FoeType::Can, at(110, 22), {1, 0}}},
     {}, {}, {at(160, 140), true}, 30},
    {4,
     2,
     {at(100, 140), at(207, 33), at(46, 149), at(286, 24)},
     {{FoeType::Triangle, at(34, 33)}, {FoeType::Triangle, at(276, 162)}},
     {}, {at(196, 92), Weapon::Laser}},
    {4,
     5,
     {at(60, 92), at(104, 24), at(264, 40), at(264, 158)},
     {{FoeType::Mandelbrot, at(292, 104)},
      {FoeType::Sheep, at(26, 26)},
      {FoeType::Sheep, at(26, 166)},
      {FoeType::Can, at(200, 40), {0, -1}},
      {FoeType::Fragment, at(294, 72)}},
     {}, {}, {at(200, 92), true}}};
static_assert([] {
    for (const auto &level : levels) {
        int sheep = 0, most = 0;
        for (int i = 0; i < level.enemies; ++i) {
            sheep += level.threats[i].type == FoeType::Sheep;
            most += offspring(level.threats[i].type);
        }
        // Leave room for every shard, and for the blast of the last one to split.
        if (most >= maxFoes)
            return false;
        // Leave a slot for every zombie, bitten calf and recent burst.
        if (level.horde && level.enemies + maxCrowd + level.calves > maxFoes)
            return false;
        if (level.calves > maxCalves || level.enemies > maxFoes ||
            sheep * shrapnelPieces > maxShrapnel)
            return false;
        // Keep out of the hedges, and leave a rat room to grow whichever side of the
        // cheese it eats from.
        for (int i = 0; i < level.cheeses; ++i)
            if (level.cheese[i].x < 2 || level.cheese[i].x > tileColumns - 3 ||
                level.cheese[i].y < 2 || level.cheese[i].y > tileRows - 3)
                return false;
        const auto blocked = [](Point p, int radius) {
            return blockedAcross(p.x, radius) || blockedDown(p.y, radius);
        };
        for (int i = 0; i < level.enemies; ++i)
            if (blocked(level.threats[i].pos, radiusOf(level.threats[i].type)))
                return false;
        for (int i = 0; i < level.calves; ++i)
            if (blocked(level.herd[i], calfRadius))
                return false;
    }
    return true;
}());
// What lies on the ground, just for show. Some levels have a cart track as well.
struct Scenery {
    Tile kinds[3];
    bool lush = true; // With tufts of grass
    int track = 0;    // Column, if any
};
constexpr Scenery sceneries[] = {
    {{Tile::Daisies, Tile::Daisies, Tile::Clover}},
    {{Tile::Buttercups, Tile::Buttercups, Tile::Daisies}},
    {{Tile::Clover, Tile::Daisies, Tile::Buttercups}},
    {{Tile::Buttercups, Tile::Leaves, Tile::Clover}},
    {{Tile::Clover, Tile::Clover, Tile::Daisies}},
    {{Tile::Blanket, Tile::Clover, Tile::Blanket}},
    {{Tile::Straw, Tile::Mud, Tile::Straw}, true, 5},
    {{Tile::Blanket, Tile::PicnicCrumbs, Tile::PicnicCrumbs}},
    {{Tile::DeadGrass, Tile::Slab, Tile::Leaves}, false},
    {{Tile::Triangles, Tile::Triangles, Tile::Dust}, false},
    {{Tile::Spiral, Tile::Triangles, Tile::Dust}, false},
};
constexpr int levelTotal = sizeof levels / sizeof *levels;
static_assert(sizeof sceneries / sizeof *sceneries == levelTotal);
struct Fields {
    Field of[levelTotal];
};
// Scatter it over plain grass within the hedges. This happens when compiling, and
// does not touch the game's own random numbers.
constexpr Fields fields = [] {
    Fields fields{};
    uint32_t seed = 1;
    for (int level = 0; level < levelTotal; ++level) {
        const Scenery &scenery = sceneries[level];
        Tile *tile = fields.of[level].tiles;
        for (int row = 0; row < tileRows; ++row)
            for (int column = 0; column < tileColumns; ++column) {
                seed = seed * 1664525 + 1013904223;
                const int pick = (seed >> 16) % 32;
                if (!row || row == tileRows - 1 || !column || column == tileColumns - 1)
                    *tile++ = pick % 2 ? Tile::Hedge : Tile::ThickHedge;
                else if (column == scenery.track)
                    *tile++ = Tile::Ruts;
                else if (pick < 5)
                    *tile++ = scenery.kinds[pick % 3];
                else if (scenery.lush && pick < 13)
                    *tile++ = Tile(1 + pick % int(Tile::LastTuft));
                else
                    *tile++ = Tile::Grass;
            }
    }
    return fields;
}();
constexpr int walk = 80, briskWalk = 104, wander = 8;
} // namespace
int Game::levelCount() { return levelTotal; }
Game::Game(uint32_t initial) : seed(initial) { load(); }
void Game::serve(Point tile) {
    const int index = tile.y * tileColumns + tile.x;
    cheeses[cheeseCount++] = {at(tile.x * tileSize + tileSize / 2, tile.y * tileSize + tileSize / 2),
                              uint8_t(index)};
    field.tiles[index] = Tile::Cheese;
}
void Game::load() {
    phase = Phase::Ready;
    random = seed;
    score = checkpoint;
    player = at(160, 92);
    direction = {8 * scale, 0};
    facing = {0, 1};
    walking = false;
    poseAge = fieldAge = 0;
    neighbour = 0;
    death = {};
    grazing = tea = safe = 0;
    resized = UINT32_MAX;
    extraLife = {};
    flashAge = UINT32_MAX;
    for (auto &burst : blasts)
        burst = {};
    saved = lost = cooldown = 0;
    const Layout &l = levels[level];
    field = fields.of[level];
    cheeseCount = 0;
    for (int i = 0; i < l.cheeses; ++i)
        serve(l.cheese[i]);
    grass = l.grass;
    cup = l.cup;
    buried = l.horde;
    beam = {};
    pickup = l.pickup;
    if (pickup.available() && arsenal.owned[int(pickup.weapon)])
        pickup = {};
    for (int i = 0; i < maxCalves; ++i)
        calves[i] = {l.herd[i], {}, 0, i < l.calves};
    for (int i = 0; i < maxFoes; ++i) {
        const auto &s = l.threats[i];
        foes[i] = {s.pos, motion(at(32 * s.heading.x, 32 * s.heading.y), rollSpeed), s.type,
                   i < l.enemies};
    }
    for (auto &f : foes)
        f.health = fullHealth(f.type);
    for (auto &piece : shrapnel)
        piece = {};
    for (auto &s : shots)
        s = {};
    for (auto &e : effects)
        e = {};
}
int Game::girth() const { return tea ? bigBody : body; }
void Game::resize(unsigned cues) {
    resized = 0;
    sounds |= cues;
}
int Game::enemies() const {
    int n = buried;
    for (auto &f : foes)
        n += f.alive;
    return n;
}
Foe *Game::spawn(Point pos, FoeType type) {
    // Reuse a slot, preferably one whose last blast has finished.
    Foe *slot = nullptr;
    VisualEvent *last = nullptr, *burst = blasts;
    for (auto &f : foes) {
        if (!f.alive && (!slot || burst->age > last->age)) {
            slot = &f;
            last = burst;
        }
        ++burst;
    }
    if (!slot)
        return nullptr;
    *last = {};
    *slot = {pos, {}, type, true};
    slot->health = fullHealth(type);
    return slot;
}
void Game::raise(Point pos, FoeType type) {
    if (Foe *foe = spawn(pos, type)) {
        foe->rising = riseTicks;
        foe->gait = next(random);
        sounds |= Earth;
    }
}
// Each piece starts exactly where it was in the triangle, then flies outwards.
void Game::split(const Foe &foe) {
    constexpr int partSpeed = 48;
    const bool whole = foe.type == FoeType::Triangle;
    const Point centre = foe.pos;
    const unsigned gait = foe.gait;
    for (Point corner : corners) {
        const int offset = whole ? 8 : 4;
        Foe *piece = spawn(centre + at(corner.x * offset, corner.y * offset),
                           whole ? FoeType::Fragment : FoeType::Shard);
        if (!piece)
            return;
        piece->velocity = motion(at(32 * corner.x, 32 * corner.y), partSpeed);
        piece->rising = partTicks;
        piece->gait = gait;
    }
}
// Come up near all four hedges in turn, clear of Mr Cow and the calves.
void Game::raiseWave() {
    constexpr int gap = 70, margin = 8, depth = 12;
    // Waves of 4, 6, then 8.
    const int wave = fieldAge / waveTicks, size = wave < 2 ? 4 + 2 * wave : 8;
    int crowd = 0;
    for (auto &f : foes)
        crowd += f.alive && f.type == FoeType::Zombie;
    for (int i = 0; i < size && buried && crowd < maxCrowd; ++i) {
        Point pos;
        bool clear = false;
        for (int tries = 0; tries < 12 && !clear; ++tries) {
            int side = (i + tries) % 4, in = margin + remainder(next(random), depth);
            pos = side % 2 ? at(west + margin + remainder(next(random), east - west - 2 * margin),
                                side == 1 ? north + in : south - in)
                           : at(side ? west + in : east - in,
                                north + margin + remainder(next(random), south - north - 2 * margin));
            clear = !touches(pos, player, gap);
            for (auto &c : calves)
                clear &= !c.alive || !touches(pos, c.pos, 44);
        }
        if (!clear)
            continue; // Leave it for the next wave.
        raise(pos, FoeType::Zombie);
        --buried;
        ++crowd;
        sounds |= Groan;
    }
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
    if (beam.ticks)
        --beam.ticks;
    ++poseAge;
    death.advance();
    extraLife.advance();
    if (resized != UINT32_MAX)
        ++resized;
    if (flashAge != UINT32_MAX)
        ++flashAge;
    for (auto &burst : blasts)
        burst.advance();
    for (auto &f : foes)
        if (f.hurt != UINT32_MAX)
            ++f.hurt;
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
    if (++neighbour == maxFoes - 1)
        neighbour = 0;
    // Count full intervals since contact. Resume input on the reward tick.
    if (grazing && --grazing == 0) {
        ++lives;
        sounds |= ExtraLife;
        extraLife = {player, 0};
    }
    if (safe)
        --safe;
    if (tea && --tea == 0)
        resize(Shrink);
    if (grazing)
        in.dx = in.dy = 0;
    bool moving = in.dx || in.dy;
    if (moving != walking)
        poseAge = 0;
    walking = moving;
    if (walking)
        facing = {in.dx, in.dy};
    player = clear(player + motion(at(32 * in.dx, 32 * in.dy), tea ? briskWalk : walk), girth());
    if (in.cycle) {
        arsenal.cycle();
        flashAge = UINT32_MAX;
    }
    if (pickup.available() && touches(player, pickup.pos, girth() + 6)) {
        arsenal.owned[int(pickup.weapon)] = true;
        arsenal.selected = pickup.weapon;
        flashAge = UINT32_MAX;
        pickup = {};
    }
    if (grass.available && lives < maxLives && touches(player, grass.pos, girth() + 5)) {
        grass.available = false;
        grazing = hz;
        sounds |= Chewing;
        walking = false;
        poseAge = 0;
        facing = grass.pos - player;
    }
    if (cup.available && touches(player, cup.pos, girth() + 6)) {
        cup.available = false;
        tea = teaTicks;
        resize(Slurp | Grow);
    }
    for (auto &c : calves)
        if (c.alive)
            roam(c.pos, c.velocity, c.turns, wander, calfRadius, random);
    Point delta = aim - player;
    if (square(delta))
        direction = motion(delta, plasmaSpeed);
    if (cooldown)
        --cooldown;
    if (in.fire && !grazing && !cooldown)
        fire();
    if (buried && remainder(fieldAge, waveTicks) == 1)
        raiseWave();
    const Roll roll(foes);
    for (Foe *f : roll)
        moveFoe(*f, *this);
    resolveShots(roll);
    moveCans(roll);
    moveShrapnel(roll);
    bool struck = false, flying = false;
    const Box reach(player, bigBody + widest);
    for (const Foe *f : roll)
        struck |= reach.contains(f->pos) && f->solid() && touches(player, f->pos, girth() + radius(f->type));
    for (const auto &piece : shrapnel)
        if (piece.ticksLeft) {
            flying = true;
            struck |= touches(player, piece.pos, girth() + 1);
        }
    if (struck && tea) {
        tea = 0;
        safe = safeTicks;
        resize(Wound | Shrink);
    } else if (struck && !safe) {
        --lives;
        sounds = lives ? DeathCry : GameOver;
        Point impact = player;
        lastFacing = facing;
        // A retry resets the herd but never replaces a bitten tuft.
        Treat remaining = grass;
        load();
        grass = remaining;
        death = {impact, 0};
        if (!lives)
            phase = Phase::Over;
        return;
    }
    // Share one gallop rhythm across nearby Stampeders.
    if (remainder(fieldAge, 12) == 1)
        for (const Foe *f : roll)
            if (f->alive && f->type == FoeType::Stampeder && touches(player, f->pos, 64))
                sounds |= Hooves;
    for (int i = 0; i < maxCalves; ++i) {
        Calf &c = calves[i];
        if (!c.alive)
            continue;
        bool rescue = touches(player, c.pos, girth() + calfRadius);
        bool trampled = false, bitten = false;
        const Box box(c.pos, widest + calfRadius);
        for (Foe *foe : roll) {
            Foe &f = *foe;
            // Rats step over calves until they are giants.
            if (!box.contains(f.pos) || !f.solid() || hungry(f.type) ||
                !touches(f.pos, c.pos, radius(f.type) + calfRadius))
                continue;
            if (!rescue && !trampled && f.type == FoeType::Dog)
                sounds |= Bark;
            trampled = true;
            bitten |= f.type == FoeType::Zombie || f.type == FoeType::ZombieCalf;
            if (!rescue && f.type == FoeType::Snake && f.snake.state == SnakeState::Striking) {
                f.snake.state = SnakeState::Eating;
                f.snake.age = 0;
                f.velocity = {};
            }
        }
        if (flying && !rescue && !trampled)
            for (auto &piece : shrapnel)
                if (piece.ticksLeft && touches(piece.pos, c.pos, calfRadius + 1)) {
                    piece.ticksLeft = 0;
                    trampled = true;
                    break;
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
            if (bitten)
                raise(c.pos, FoeType::ZombieCalf);
        }
        effects[i] = {c.pos, calfEffectTicks, rescue};
        c.alive = false;
    }
    // The last sheep can still take Mr Cow with it.
    bool falling = false;
    for (const auto &piece : shrapnel)
        falling |= piece.ticksLeft > 0;
    if (!grazing && !falling && !exposed() && !enemies()) {
        if (!lost) {
            score += 1000;
            sounds |= Perfect;
        }
        sounds |= Moo;
        phase = level + 1 == levelCount() ? Phase::Victory : Phase::Clear;
    }
}
} // namespace cow
