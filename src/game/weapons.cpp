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
                sounds |= Plasma;
                flashAge = 0;
                cooldown = hz / 5;
                break;
            }
        break;
    case Weapon::Laser:
        beam = {player, player + motion(direction, laserRange * hz), beamTicks};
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

    int entry(Point centre) const {
        if (!len)
            return -1;
        Point d = centre - start;
        int x = d.x / 16, y = d.y / 16;
        int along = (x * vx + y * vy) / len, side = (x * vy - y * vx) / len;
        constexpr int radius = (body + 1) * 16;
        if (side > radius || side < -radius)
            return -1;
        int half = root(radius * radius - side * side);
        if (along + half < 0 || along - half > len)
            return -1;
        return along > half ? along - half : 0;
    }
};
} // namespace

void Game::resolveShots() {
    auto kill = [&](Foe &f) {
        sounds |= Explosion;
        blasts[&f - foes] = {f.pos, 0};
        f.alive = false;
        score += f.type == FoeType::Snake ? 200 : f.type == FoeType::Dog ? 150 : 100;
    };
    // Only the first tick causes damage. The afterglow stays at the firing position.
    if (beam.ticks == beamTicks) {
        Segment ray(beam.start, beam.end - beam.start);
        for (auto &f : foes)
            if (f.alive && ray.entry(f.pos) >= 0)
                kill(f);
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
            int entry = path.entry(f.pos);
            if (entry >= 0 && entry < first) {
                first = entry;
                hit = &f;
            }
        }
        if (hit) {
            kill(*hit);
            s.active = false;
        }
        s.pos = s.pos + s.velocity;
        if (--s.ticksLeft == 0 || s.pos.x < 0 || s.pos.x >= width * scale ||
            s.pos.y < 0 || s.pos.y >= height * scale)
            s.active = false;
    }
}
} // namespace cow
