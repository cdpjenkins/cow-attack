#include "level.hpp"
#include "movement.hpp"
namespace cow {
namespace {
constexpr int walk = 80, briskWalk = 104, wander = 8;
// In space: how much faster he goes for each second of pushing, and how fast he can go
constexpr int thrust = 120, topSpeed = 120;
} // namespace
int Game::levelCount() { return levels().count; }
Game::Game(uint32_t initial) : seed(initial) { load(); }
void Game::serve(Point tile) { serve(tile.y * tileColumns + tile.x); }
void Game::serve(int tile) {
    const int row = tile / tileColumns, column = tile % tileColumns;
    cheeses[cheeseCount++] = {at(column * tileSize + tileSize / 2, row * tileSize + tileSize / 2),
                              uint8_t(tile)};
    field.tiles[tile] = Tile::Cheese;
}
void Game::load() { begin(levels().levels[level]); }
void Game::begin(const Level &l) {
    phase = Phase::Ready;
    random = seed;
    score = checkpoint;
    player = l.cow;
    direction = {8 * scale, 0};
    facing = {0, 1};
    space = l.space;
    sun = l.sun;
    drift = sun ? orbit(player) : Point{};
    grain = {};
    incoming = firstSaucerTicks;
    walking = false;
    poseAge = fieldAge = 0;
    neighbour = 0;
    death = catDeath = {};
    cat = {};
    cat.pos = l.cat;
    cat.alive = bool(l.cat);
    grazing = tea = safe = 0;
    speech = {};
    resized = UINT32_MAX;
    extraLife = {};
    flashAge = UINT32_MAX;
    for (auto &burst : blasts)
        burst = {};
    saved = lost = cooldown = 0;
    field = l.field;
    if (sun)
        for (int i = 0; i < glowColumns * glowRows; ++i)
            field.tiles[(glowTop + i / glowColumns) * tileColumns + glowLeft + i % glowColumns] = Tile(int(Tile::Glow) + i);
    cheeseCount = 0;
    for (int i = 0; i < l.cheeses; ++i)
        serve(l.cheese[i]);
    grass = {l.grass, bool(l.grass)};
    cup = {l.tea, bool(l.tea)};
    buried = l.buried;
    beam = {};
    pickup = {};
    if (l.laser && !arsenal.owned[int(Weapon::Laser)])
        pickup = {l.laser, Weapon::Laser};
    for (int i = 0; i < maxCalves; ++i)
        calves[i] = {l.herd[i], sun ? orbit(l.herd[i]) : Point{}, 0, i < l.calves};
    for (int i = 0; i < maxFoes; ++i) {
        const auto &s = l.threats[i];
        foes[i] = {s.pos, motion(at(32 * s.dx, 32 * s.dy), rollSpeed), s.type,
                   i < l.foes};
        if (isRock(s.type))
            foes[i].gait = 23 * i; // Each at a different angle
        if (sun && isRock(s.type)) {
            foes[i].velocity = orbit(s.pos);
            foes[i].wanderTicks = 1; // It has its speed already.
        }
        foes[i].waiting = foes[i].alive && isSaucer(s.type);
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
void Game::resize(Cues cues) {
    resized = 0;
    sounds |= cues;
}
// Calves are as helpless in space as asteroids are, but slower.
void Game::tumble(Calf &calf) {
    constexpr int slowest = 8, range = 9;
    while (!sun && !calf.velocity.x && !calf.velocity.y) {
        const Point way = anyWay(random);
        calf.velocity = motion(way, slowest + remainder(next(random), range));
    }
    if (sun)
        fall(calf.pos, calf.velocity, calf.grain);
    calf.pos = wrap(calf.pos + calf.velocity, calfRadius);
}
// While Mr Cow crosses an edge, he can be touched on both sides of the screen. Move
// something that he might touch to whichever side of him is closer.
Point Game::around(Point p) const {
    constexpr int across = width * scale, down = height * scale;
    const Point d = p - player;
    p.x += d.x > across / 2 ? -across : d.x < -across / 2 ? across : 0;
    p.y += d.y > down / 2 ? -down : d.y < -down / 2 ? down : 0;
    return p;
}
// Nothing slows him down but pushing the other way.
void Game::coast(Point push) {
    if (push.x || push.y)
        drift = drift + stepTowards(at(32 * push.x, 32 * push.y), stride(thrust) / hz);
    if (sun)
        fall(player, drift, grain);
    if (!touches(drift, {}, 0) && square(drift) > times(stride(topSpeed) / 16, stride(topSpeed) / 16))
        drift = motion(drift, topSpeed);
    player = wrap(player + drift, 0);
}
int Game::enemies() const {
    int n = buried;
    for (auto &f : foes)
        n += f.alive && f.type != FoeType::Grenade;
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
// Two or three pieces fly apart, in directions as different as possible.
void Game::crumble(const Foe &rock) {
    const FoeType type = FoeType(int(rock.type) + 1);
    const Point centre = rock.pos, speed = rock.velocity;
    const int pieces = 2 + (next(random) >> 4 & 1);
    Point way{};
    while (square(way) < 16 * 16 * 256)
        way = anyWay(random);
    for (int i = 0; i < pieces; ++i) {
        Foe *piece = spawn(centre, type);
        if (!piece)
            return;
        piece->velocity = way;
        piece->rising = partTicks;
        piece->gait = next(random);
        if (sun) {
            // They carry on round it, more or less. At the usual speeds most would fall in.
            const int kick = type == FoeType::Boulder ? 12 : 20;
            piece->velocity = speed + motion(way, kick);
            piece->wanderTicks = 1;
        }
        // Turn half way round, or a third.
        way = pieces == 2 ? Point{-way.x, -way.y}
                          : Point{(-4 * way.x - 7 * way.y) / 8, (7 * way.x - 4 * way.y) / 8};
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
            clear = !touches(pos, player, gap) && !(cat.alive && touches(pos, cat.pos, 44));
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
// Asteroids that fall into the sun are worth nothing.
void Game::burnUp(const Roll &roll) {
    for (Foe *f : roll)
        if (f->alive && isRock(f->type) && burns(f->pos)) {
            f->alive = false;
            blasts[slotOf(*f)] = {f->pos, 0};
            sounds |= Sizzle;
        }
}
// Let in the saucers one at a time, in the order that the level lists them. There is no need
// to wait once nothing else is left to shoot.
void Game::admit() {
    Foe *saucer = nullptr;
    bool quiet = true;
    for (auto &f : foes) {
        if (!f.alive)
            continue;
        if (!f.waiting)
            quiet = false;
        else if (!saucer)
            saucer = &f;
    }
    if (!saucer || (!quiet && --incoming > 0))
        return;
    incoming = nextSaucerTicks;
    const bool left = saucer->pos.x < width * scale / 2;
    const int margin = saucerMargin(saucer->type);
    saucer->waiting = false;
    saucer->pos.x = left ? -margin * scale : (width + margin) * scale - 1;
    saucer->velocity = {left ? 1 : -1, 0};
    saucer->trigger = hz;
}
void Game::say(Phrase phrase) {
    constexpr int chat = 3 * hz / 2, gap = 2 * hz;
    // Hits and explosions are too common to remark on every time.
    const bool idle = phrase <= Phrase::Right;
    if (speech.phrase > phrase || (idle && speech.quiet))
        return;
    speech.phrase = phrase;
    speech.ticks = phrase == Phrase::Thinking ? thinkTicks : phrase >= Phrase::Again ? 3 * hz : chat;
    speech.quiet = speech.ticks + gap;
}
int Game::exposed() const {
    int n = 0;
    for (auto &c : calves)
        n += c.alive;
    return n;
}
Point Game::quarry(Point from) const {
    return cat.alive && square(cat.pos - from) < square(player - from) ? cat.pos : player;
}
// A dog forgets about calves when there is a cat to chase.
bool Game::chasesCat(const Foe &dog) const {
    constexpr int scent = 100;
    return cat.alive && !dog.fleeing && touches(dog.pos, cat.pos, scent);
}
// Share the pursuit rule with the warning marker, including spawn-order ties.
const Calf *Game::targetCalf(const Foe &foe) const {
    if (!foe.alive || (foe.type != FoeType::Rustler && foe.type != FoeType::Dog) || foe.fleeing)
        return nullptr;
    if (foe.type == FoeType::Dog && chasesCat(foe))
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
    catDeath.advance();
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
    if (speech.quiet)
        --speech.quiet;
    if (speech.ticks && --speech.ticks == 0)
        speech.phrase = Phrase::None;
    aim = in.aim;
    if (phase != Phase::Playing) {
        if (!in.enter)
            return;
        if (phase == Phase::Ready) {
            death = {};
            speech = {};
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
    if (space)
        coast({in.dx, in.dy});
    else
        player = clear(player + motion(at(32 * in.dx, 32 * in.dy), tea ? briskWalk : walk), girth());
    if (in.cycle) {
        arsenal.cycle();
        flashAge = UINT32_MAX;
    }
    if (pickup.available() && touches(player, nearest(pickup.pos), girth() + 6)) {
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
        player = clear(player, girth()); // He may have been right beside a hedge.
    }
    for (auto &c : calves)
        if (c.alive) {
            if (space)
                tumble(c);
            else
                roam(c.pos, c.velocity, c.turns, wander, calfRadius, random);
        }
    Point delta = aim - player;
    if (square(delta))
        direction = motion(delta, plasmaSpeed);
    if (cooldown)
        --cooldown;
    if (in.fire && !grazing && !cooldown)
        fire();
    if (cat.alive) {
        moveCat();
        fireCat(in.fire);
    }
    if (buried && remainder(fieldAge, waveTicks) == 1)
        raiseWave();
    if (space)
        admit();
    const Roll roll(foes);
    for (int i = 0; i < roll.count;) {
        if (roll.list[i]->type == FoeType::Grinner) {
            i = moveGrinners(roll, i, *this);
        } else {
            moveFoe(*roll.list[i], *this, roll.slots[i]);
            ++i;
        }
    }
    if (sun)
        burnUp(roll);
    resolveShots(roll);
    if (roll.has(FoeType::Can))
        moveCans(roll);
    if (roll.has(FoeType::Grenade))
        burnFuses(roll);
    moveShrapnel(roll);
    if (roll.has(FoeType::Snake))
        feedSnakes(roll);
    bool struck = sun && burns(player, girth()), flying = false;
    Foe *burst = nullptr;
    const Box reach(player, bigBody + widest);
    for (Foe *f : roll)
        if (const Point p = nearest(f->pos); reach.contains(p) && f->solid() && !f->airborne() &&
                                             touches(player, p, girth() + radius(f->type))) {
            struck = true;
            if (f->type == FoeType::Grenade)
                burst = f;
        }
    for (const auto &piece : shrapnel)
        if (piece.ticksLeft) {
            flying |= !piece.bullet();
            struck |= touches(player, nearest(piece.pos), girth() + 1);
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
        bool gloating = false;
        for (const Foe *f : roll)
            gloating |= f->alive && f->type == FoeType::AI;
        load();
        grass = remaining;
        death = {impact, 0};
        if (gloating)
            say(Phrase::Again);
        if (!lives)
            phase = Phase::Over;
        return;
    }
    // Tea or a recent hit has just saved him from it.
    if (burst)
        destroy(*burst, Splat);
    if (cat.alive)
        endangerCat(roll);
    // Share one gallop rhythm across nearby Stampeders.
    if (remainder(fieldAge, 12) == 1)
        for (const Foe *f : roll)
            if (f->alive && f->type == FoeType::Stampeder && touches(player, f->pos, 64))
                sounds |= Hooves;
    // A flying saucer can be heard for as long as it is about. A small one drowns out the other.
    constexpr int warbleTicks = 20;
    if (space && remainder(fieldAge, warbleTicks) == 1 &&
        (roll.has(FoeType::Saucer) || roll.has(FoeType::SmallSaucer))) {
        bool low = false, high = false;
        for (const Foe *f : roll)
            if (f->solid()) {
                low |= f->type == FoeType::Saucer;
                high |= f->type == FoeType::SmallSaucer;
            }
        if (high || low)
            sounds |= high ? HighWarble : Warble;
    }
    Foe *threats[maxFoes], **end = threats;
    for (Foe *f : roll)
        if (f->solid() && !sparesCalves(f->type))
            *end++ = f;
    for (int i = 0; i < maxCalves; ++i) {
        Calf &c = calves[i];
        if (!c.alive)
            continue;
        bool rescue = touches(player, nearest(c.pos), girth() + calfRadius);
        bool trampled = false, bitten = false;
        const Box box(c.pos, widest + calfRadius);
        for (Foe **foe = threats; foe != end; ++foe) {
            Foe &f = **foe;
            if (!box.contains(f.pos) ||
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
                    if (piece.slop)
                        say(Phrase::Sorry);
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
    if (grazing || exposed() || enemies())
        return;
    // The last sheep can still take Mr Cow with it, and so can any grenades left behind.
    // There is no need to wait for bullets.
    bool falling = false;
    for (const auto &f : foes)
        falling |= f.alive && f.type == FoeType::Grenade;
    for (const auto &piece : shrapnel)
        falling |= piece.ticksLeft > 0 && !piece.bullet();
    if (!falling) {
        if (!lost) {
            score += 1000;
            sounds |= Perfect;
        }
        if (cat.alive)
            score += catBonus;
        sounds |= Moo;
        phase = level + 1 == levelCount() ? Phase::Victory : Phase::Clear;
    }
}
} // namespace cow
