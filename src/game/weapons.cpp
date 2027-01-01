#include "movement.hpp"

namespace cow {
void Arsenal::cycle() {
    int next = int(selected);
    do {
        next = (next + 1) % weaponCount;
    } while (!owned[next]);
    selected = Weapon(next);
}

namespace {
// Project foe centres onto the shot segment in sixteenth-pixels.
// Return the first intersection distance, or -1 for a miss.
struct Segment {
    Point start, middle, half, corner;
    uint32_t across, down;
    int vx, vy, len = -1;
    Segment(Point from, Point delta)
        : start(from), middle(from + Point{delta.x / 2, delta.y / 2}),
          half{delta.x < 0 ? -delta.x / 2 : delta.x / 2, delta.y < 0 ? -delta.y / 2 : delta.y / 2},
          vx(delta.x / 16), vy(delta.y / 16) {
        // A box that holds the centre of anything the shot could hit
        constexpr int margin = (widest + 2) * scale;
        corner = middle - half - Point{margin, margin};
        across = 2 * (half.x + margin);
        down = 2 * (half.y + margin);
    }

    bool close(const Foe &foe) const {
        return uint32_t(foe.pos.x - corner.x) <= across && uint32_t(foe.pos.y - corner.y) <= down;
    }
    // Rule out most of the rest without dividing. The spare pixel covers rounding.
    bool near(const Foe &foe) const {
        const int margin = (radius(foe.type) + 2) * scale;
        return within(foe.pos.x - middle.x, half.x + margin) &&
               within(foe.pos.y - middle.y, half.y + margin);
    }

    int entry(const Foe &foe) { return near(foe) ? entry(foe.pos, radius(foe.type)) : -1; }
    int entry(Point target, int size) {
        if (len < 0) // Most shots never need it.
            len = root(times(vx, vx) + times(vy, vy));
        if (!len)
            return -1;
        Point d = target - start;
        int x = d.x / 16, y = d.y / 16;
        int along = over(times(x, vx) + times(y, vy), len),
                  side = over(times(x, vy) - times(y, vx), len);
        const int reach = (size + 1) * 16;
        if (side > reach || side < -reach)
            return -1;
        int half = root(times(reach, reach) - times(side, side));
        if (along + half < 0 || along - half > len)
            return -1;
        return along > half ? along - half : 0;
    }
};
} // namespace

void Game::fire() {
    switch (arsenal.selected) {
    case Weapon::Plasma:
        for (auto &s : shots)
            if (!s.active) {
                s = {player, direction, true};
                s.strong = tea;
                sounds |= Plasma;
                flashAge = 0;
                cooldown = hz / 5;
                break;
            }
        break;
    case Weapon::Laser:
        beam = {player, player + motion(direction, laserRange * hz), beamTicks, tea > 0};
        if (sun)
            if (const int reached = Segment(beam.start, beam.end - beam.start).entry(sunSpot, sunRadius); reached >= 0)
                beam.end = player + stepTowards(direction, reached * 16);
        sounds |= LaserPulse;
        cooldown = 10;
        break;
    case Weapon::Count:
        break;
    }
}

// The direction matters to cans, and to zombies that stagger back.
void Game::damage(Foe &f, int amount, Point direction) {
    if (f.type == FoeType::Can) {
        // Foam protects a can that has only just taken off, so holding the
        // trigger does not waste the launch.
        constexpr unsigned shieldTicks = 10;
        if (f.can.state == CanState::Rolling) {
            f.can = {CanState::Shaken, 0};
            f.velocity = motion(direction, launchSpeed);
            sounds |= Rattle;
        } else if (f.can.state == CanState::Launched && f.can.age >= shieldTicks) {
            destroy(f, Clank | Explosion);
        }
        return;
    }
    f.health -= amount;
    if (f.health > 0) {
        f.hurt = 0;
        sounds |= f.type == FoeType::AI || f.type == FoeType::Saucer ? Clank : Wound;
        if (f.type == FoeType::AI)
            say(Phrase::Right);
        if (f.type == FoeType::Zombie) {
            constexpr int shove = 5;
            f.pos = clear(f.pos + motion(direction, shove * hz), body);
        }
        return;
    }
    destroy(f, f.type == FoeType::Zombie || f.type == FoeType::ZombieCalf ? Squelch
               : f.type == FoeType::Grenade                                 ? Splat
               : f.type == FoeType::Grinner                                 ? Pop
               : f.type == FoeType::AI                                      ? Bang | Shrink
               : f.type == FoeType::Shard                                   ? Chime
               : f.type == FoeType::Asteroid                                ? Bang
               : splits(f.type)                                             ? Crack
               : fullHealth(f.type) > 1 && !isRat(f.type)                   ? Bang
                                                                            : Explosion);
}

void Game::destroy(Foe &f, Cues cues) {
    sounds |= cues;
    blasts[slotOf(f)] = {f.pos, 0};
    f.alive = false;
    // Grenades never run out, so they are worth nothing.
    score += f.type == FoeType::Grenade                             ? 0
             : f.type == FoeType::Grinner                           ? 10
             : f.type == FoeType::Asteroid                          ? 20
             : f.type == FoeType::Boulder                           ? 50
             : f.type == FoeType::SmallSaucer                       ? 400
             : f.type == FoeType::Mandelbrot || f.type == FoeType::AI ? 500
             : f.type == FoeType::Zombie || f.type == FoeType::ZombieCalf ||
                       f.type == FoeType::Shard || f.type == FoeType::GiantRat
                 ? 50
             // The sooner a rat is shot, the more it is worth.
             : f.type == FoeType::Snake || f.type == FoeType::Triangle ||
                       f.type == FoeType::Rat || f.type == FoeType::Saucer
                 ? 200
             : f.type == FoeType::Dog || f.type == FoeType::Sheep ||
                       f.type == FoeType::Can
                 ? 150
                 : 100;
    if (f.type == FoeType::Sheep)
        explode(f.pos, false);
    if (f.type == FoeType::Grenade) {
        explode(f.pos, true);
        say(Phrase::Kicker);
    }
    if (f.type == FoeType::AI)
        say(Phrase::Done);
    if (splits(f.type))
        split(f);
    if (f.type == FoeType::Asteroid || f.type == FoeType::Boulder)
        crumble(f);
}

// Aim the first grenade at Mr Cow and the others to either side of him.
void Game::lob(const Foe &ai) {
    constexpr int hand = 18, spread = 32; // Pixels
    int room = maxShrapnel;
    for (const auto &piece : shrapnel)
        room -= piece.ticksLeft > 0;
    for (const auto &f : foes)
        if (f.alive && f.type == FoeType::Grenade)
            room -= shrapnelPieces;
    const uint32_t luck = next(random);
    const Point side = at(luck & 1 ? spread : -spread, luck & 2 ? spread : -spread);
    const int size = radius(FoeType::Grenade), count = ai.failing() ? 3 : 2;
    // Every grenade needs enough shrapnel for when it goes off.
    for (int i = 0; i < count && room >= shrapnelPieces; ++i, room -= shrapnelPieces) {
        const Point target = clear(!i ? player : i == 1 ? player + side : player - side, size);
        const Point start = clear(ai.pos + motion(target - ai.pos, hand * hz), size);
        Foe *grenade = spawn(start, FoeType::Grenade);
        if (!grenade)
            return;
        const Point path = target - start;
        grenade->velocity = {over(path.x, lobTicks), over(path.y, lobTicks)};
        grenade->wanderTicks = lobTicks + fuseTicks;
    }
}
// A saucer holds its fire while Mr Cow is too close to dodge, or while its last two bullets
// are still about.
bool Game::ready(const Foe &saucer) const {
    constexpr int tooClose = 60, mostBullets = 2;
    const int slot = slotOf(saucer);
    const Point p = saucer.pos;
    if (p.x < 0 || p.x >= width * scale || p.y < 0 || p.y >= height * scale ||
        touches(p, player, tooClose))
        return false;
    int bullets = 0;
    for (const auto &piece : shrapnel)
        bullets += piece.ticksLeft && piece.gunner == slot;
    return bullets < mostBullets;
}
// A flying saucer aims at where Mr Cow is, but a small one at where he will be if he keeps
// drifting. Bullets cannot cross the edges, so neither looks for a shorter way round.
void Game::shoot(const Foe &saucer) {
    const Point p = saucer.pos;
    const bool clever = saucer.type == FoeType::SmallSaucer;
    const int speed = clever ? 110 : 70;
    Point d = player - p;
    if (clever) {
        // The further he drifts, the longer the bullet takes, so work it out again. He can
        // outrun it, so look no more than three seconds ahead.
        constexpr int passes = 3, furthest = 3 * hz;
        const Point start = d;
        for (int i = 0; i < passes; ++i) {
            // A quarter of the distance, as he may be going well past the edge
            const int away = root(square({d.x / 4, d.y / 4}));
            const int ticks = clamp(over(away * 64, stride(speed)), 0, furthest);
            d = start + Point{times(drift.x, ticks), times(drift.y, ticks)};
        }
        d = {d.x / 4, d.y / 4}; // Only the direction matters now.
    }
    for (auto &piece : shrapnel)
        if (!piece.ticksLeft) {
            // Any bullet reaches an edge before this runs out.
            piece = {p, motion(d, speed), 6 * hz, false, int8_t(slotOf(saucer))};
            sounds |= Zap;
            return;
        }
}
void Game::burnFuses(const Roll &roll) {
    for (Foe *f : roll)
        if (f->type == FoeType::Grenade && f->alive && !f->wanderTicks)
            destroy(*f, Splat);
}

void Game::explode(Point centre, bool slop) {
    constexpr Point directions[shrapnelPieces] = {{0, -1}, {1, -1}, {1, 0},  {1, 1},
                                                  {0, 1},  {-1, 1}, {-1, 0}, {-1, -1}};
    int n = 0;
    for (auto &piece : shrapnel)
        if (!piece.ticksLeft && n < shrapnelPieces) {
            Point d = directions[n++];
            // Vanish on the tick after covering the full range.
            piece = {centre, motion(at(32 * d.x, 32 * d.y), shrapnelSpeed),
                     shrapnelRange * hz / shrapnelSpeed + 1, slop};
        }
}

// A launched can knocks out the foes in its path until it runs out of fizz.
// It bursts against anything too tough to flatten and shakes up other cans.
void Game::moveCans(const Roll &roll) {
    constexpr int canDamage = 8;
    for (Foe *roller : roll) {
        Foe &can = *roller;
        if (!can.alive || can.type != FoeType::Can || can.can.state != CanState::Launched)
            continue;
        for (Foe *other : roll) {
            Foe &f = *other;
            if (!f.solid() || &f == &can || !touches(can.pos, f.pos, body + radius(f.type)))
                continue;
            if (f.type == FoeType::Can) {
                if (f.can.state == CanState::Rolling)
                    damage(f, canDamage, can.velocity);
                continue;
            }
            damage(f, canDamage, can.velocity);
            if (f.alive) {
                destroy(can, Clank | Explosion);
                break;
            }
        }
        if (can.alive && can.can.age >= launchTicks)
            destroy(can, Clank);
    }
}

// Each step is shorter than the smallest target, so testing where a piece
// lands is enough. Mr Cow and the calves are tested later in the tick.
void Game::moveShrapnel(const Roll &roll) {
    constexpr int shrapnelDamage = 3, slopDamage = 1;
    for (auto &piece : shrapnel) {
        if (!piece.ticksLeft || !--piece.ticksLeft)
            continue;
        if (sun && piece.bullet())
            fall(piece.pos, piece.velocity, piece.grain);
        Point p = piece.pos = piece.pos + piece.velocity;
        if ((sun && burns(p)) || p.x < 0 || p.x >= width * scale || p.y < 0 || p.y >= height * scale) {
            piece.ticksLeft = 0;
            continue;
        }
        if (piece.bullet())
            continue; // They only hurt Mr Cow.
        const Box box(p, widest + 1);
        for (Foe *f : roll)
            if (box.contains(f->pos) && f->solid() && touches(p, f->pos, radius(f->type) + 1)) {
                piece.ticksLeft = 0;
                damage(*f, piece.slop ? slopDamage : shrapnelDamage, piece.velocity);
                break;
            }
    }
}

// A snake that strikes a rat eats it, which scores nothing. This comes after the shots, so
// that shooting the rat in the same tick still counts.
void Game::feedSnakes(const Roll &roll) {
    for (Foe *hunter : roll) {
        Foe &snake = *hunter;
        if (!snake.alive || snake.type != FoeType::Snake ||
            snake.snake.state != SnakeState::Striking)
            continue;
        for (Foe *f : roll)
            if (f->alive && hungry(f->type) &&
                touches(snake.pos, f->pos, body + radius(f->type))) {
                f->alive = false;
                snake.snake.state = SnakeState::Eating;
                snake.snake.age = 0;
                snake.velocity = {};
                sounds |= Chewing;
                break;
            }
    }
}

void Game::resolveShots(const Roll &roll) {
    // The laser fires half as often as the plasma gun, so each pulse does
    // twice the damage. Tea doubles both.
    constexpr int plasmaDamage = 1, laserDamage = 2;
    // Only the first tick causes damage. The afterglow stays at the firing position.
    if (beam.ticks == beamTicks) {
        Segment ray(beam.start, beam.end - beam.start);
        for (Foe *f : roll)
            if (f->solid() && ray.entry(*f) >= 0)
                damage(*f, beam.strong ? 2 * laserDamage : laserDamage, beam.end - beam.start);
    }
    for (auto &s : shots) {
        if (!s.active)
            continue;
        if (sun)
            fall(s.pos, s.velocity, s.grain);
        Segment path(s.pos, s.velocity);
        Foe *hit = nullptr;
        int first = 0x7fffffff;
        for (Foe *f : roll) {
            if (!path.close(*f) || !f->solid())
                continue;
            int entry = path.entry(*f);
            if (entry >= 0 && entry < first) {
                first = entry;
                hit = f;
            }
        }
        if (hit) {
            damage(*hit, s.strong ? 2 * plasmaDamage : plasmaDamage, s.velocity);
            s.active = false;
        }
        s.pos = s.pos + s.velocity;
        if (--s.ticksLeft == 0 || (sun && burns(s.pos)) || s.pos.x < 0 || s.pos.x >= width * scale ||
            s.pos.y < 0 || s.pos.y >= height * scale)
            s.active = false;
    }
}
} // namespace cow
