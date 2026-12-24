#include "movement.hpp"

namespace cow {
void Arsenal::cycle() {
    int next = int(selected);
    do {
        next = (next + 1) % weaponCount;
    } while (!owned[next]);
    selected = Weapon(next);
}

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
        sounds |= LaserPulse;
        cooldown = 10;
        break;
    case Weapon::Count:
        break;
    }
}

namespace {
// Project foe centres onto the shot segment in sixteenth-pixels.
// Return the first intersection distance, or -1 for a miss.
struct Segment {
    Point start;
    int vx, vy, len;
    Segment(Point from, Point delta)
        : start(from), vx(delta.x / 16), vy(delta.y / 16), len(root(vx * vx + vy * vy)) {}

    int entry(const Foe &foe) const {
        if (!len)
            return -1;
        Point d = foe.pos - start;
        int x = d.x / 16, y = d.y / 16;
        int along = (x * vx + y * vy) / len, side = (x * vy - y * vx) / len;
        const int reach = (radius(foe.type) + 1) * 16;
        if (side > reach || side < -reach)
            return -1;
        int half = root(reach * reach - side * side);
        if (along + half < 0 || along - half > len)
            return -1;
        return along > half ? along - half : 0;
    }
};
} // namespace

void Game::damage(Foe &f, int amount) {
    f.health -= amount;
    if (f.health > 0) {
        f.hurt = 0;
        sounds |= Wound;
        return;
    }
    sounds |= fullHealth(f.type) > 1 ? Bang : Explosion;
    blasts[&f - foes] = {f.pos, 0};
    f.alive = false;
    score += f.type == FoeType::Mandelbrot                        ? 500
             : f.type == FoeType::Snake                           ? 200
             : f.type == FoeType::Dog || f.type == FoeType::Sheep ? 150
                                                                  : 100;
    if (f.type == FoeType::Sheep)
        explode(f.pos);
}

void Game::explode(Point centre) {
    constexpr Point directions[shrapnelPieces] = {{0, -1}, {1, -1}, {1, 0},  {1, 1},
                                                  {0, 1},  {-1, 1}, {-1, 0}, {-1, -1}};
    int n = 0;
    for (auto &piece : shrapnel)
        if (!piece.ticksLeft && n < shrapnelPieces) {
            Point d = directions[n++];
            // Vanish on the tick after covering the full range.
            piece = {centre, motion(at(32 * d.x, 32 * d.y), shrapnelSpeed),
                     shrapnelRange * hz / shrapnelSpeed + 1};
        }
}

// Each step is shorter than the smallest target, so testing where a piece
// lands is enough. Mr Cow and the calves are tested later in the tick.
void Game::moveShrapnel() {
    constexpr int shrapnelDamage = 3;
    for (auto &piece : shrapnel) {
        if (!piece.ticksLeft || !--piece.ticksLeft)
            continue;
        Point p = piece.pos = piece.pos + piece.velocity;
        if (p.x < 0 || p.x >= width * scale || p.y < 0 || p.y >= height * scale) {
            piece.ticksLeft = 0;
            continue;
        }
        for (auto &f : foes)
            if (f.alive && touches(p, f.pos, radius(f.type) + 1)) {
                piece.ticksLeft = 0;
                damage(f, shrapnelDamage);
                break;
            }
    }
}

void Game::resolveShots() {
    // The laser fires half as often as the plasma gun, so each pulse does
    // twice the damage. Tea doubles both.
    constexpr int plasmaDamage = 1, laserDamage = 2;
    // Only the first tick causes damage. The afterglow stays at the firing position.
    if (beam.ticks == beamTicks) {
        Segment ray(beam.start, beam.end - beam.start);
        for (auto &f : foes)
            if (f.alive && ray.entry(f) >= 0)
                damage(f, beam.strong ? 2 * laserDamage : laserDamage);
    }
    for (auto &s : shots) {
        if (!s.active)
            continue;
        Segment path(s.pos, s.velocity);
        Foe *hit = nullptr;
        int first = 0x7fffffff;
        for (auto &f : foes) {
            if (!f.alive)
                continue;
            int entry = path.entry(f);
            if (entry >= 0 && entry < first) {
                first = entry;
                hit = &f;
            }
        }
        if (hit) {
            damage(*hit, s.strong ? 2 * plasmaDamage : plasmaDamage);
            s.active = false;
        }
        s.pos = s.pos + s.velocity;
        if (--s.ticksLeft == 0 || s.pos.x < 0 || s.pos.x >= width * scale ||
            s.pos.y < 0 || s.pos.y >= height * scale)
            s.active = false;
    }
}
} // namespace cow
