#pragma once
#include "game/level.hpp"
#include "game/movement.hpp"
#include <algorithm>
#include <initializer_list>

// A scripted player. The replay test uses it to play the whole game, and the level editor
// to estimate how hard a level is.
namespace cow {
struct Tactics {
    int first = 0;       // Which calf to save first
    bool plasma = false; // Use the longer-reaching plasma cannon
    bool lead = false;   // Aim ahead of the Rustlers
    int reach = 0;       // How far to keep from foes, or 0 to run straight for the calves
};
inline Tactics tacticsFor(const Level &level) {
    bool rustlers = false, others = false, slow = false, cans = false, blasts = false;
    bool crowd = level.buried;
    for (int i = 0; i < level.foes; ++i) {
        const FoeType type = level.threats[i].type;
        rustlers |= type == FoeType::Rustler;
        others |= type != FoeType::Snake;
        slow |= type > FoeType::Snake;
        cans |= type == FoeType::Can;
        blasts |= type == FoeType::Sheep || type == FoeType::Mandelbrot || sierpinski(type);
        crowd |= isRat(type) || type == FoeType::Zombie || type == FoeType::ZombieCalf ||
                 type == FoeType::Grinner;
    }
    slow |= crowd;
    Tactics tactics;
    // Run to the lower calves of Split Herd first, to get within range of the Rustlers.
    tactics.first = rustlers && !slow ? 2 : 0;
    tactics.plasma = level.foes && !others && !crowd;
    tactics.lead = cans;
    // Rats and zombies do not explode, so slip between them.
    tactics.reach = !slow ? 0 : crowd && !blasts ? 40 : 76;
    return tactics;
}
inline int squared(Point d) {
    d = d.pixels();
    return d.x * d.x + d.y * d.y;
}
// Where a launched can will be, bouncing off the hedges.
inline Point fly(Point from, Point velocity, int ticks) {
    auto fold = [](int x, int from, int to) {
        int low = (from + 6) * scale, span = (to - from - 12) * scale;
        x = (x - low) % (2 * span);
        x = x < 0 ? x + 2 * span : x;
        return low + (x > span ? 2 * span - x : x);
    };
    return {fold(from.x + velocity.x * ticks, west, east),
            fold(from.y + velocity.y * ticks, north, south)};
}
// Only shoot a can if it will miss every calf.
inline bool worthLaunching(const Game &game, const Foe &can) {
    Point d = (can.pos - game.player).pixels();
    int length = 1;
    while (length * length < d.x * d.x + d.y * d.y)
        ++length;
    constexpr int step = 160 * scale / hz;
    Point velocity{d.x * step / length, d.y * step / length};
    for (int tick = 0; tick < 50; ++tick)
        for (auto &c : game.calves)
            if (c.alive && squared(fly(can.pos, velocity, tick) - c.pos) < 18 * 18)
                return false;
    return true;
}
// Against the slower foes, compare where each move leads and
// stay out of reach. Hold fire until shrapnel cannot reach Mr Cow.
inline void keepClear(const Game &game, Input &in, int reach) {
    constexpr int steps = 12, stride = 3 * scale;
    auto after = [&](int dx, int dy) {
        Point p = game.player + Point{dx * steps * stride, dy * steps * stride};
        return clear(p, 6);
    };
    const Point goal = after(in.dx, in.dy);
    int best = 0x7fffffff;
    for (int dx = -1; dx <= 1; ++dx)
        for (int dy = -1; dy <= 1; ++dy) {
            Point p = after(dx, dy), half = game.player + p;
            half = {half.x / 2, half.y / 2};
            int cost = squared(p - goal);
            for (auto &f : game.foes)
                for (Point q : {p, half})
                    if (int d = squared(f.pos - q); f.alive && d < reach * reach)
                        cost += 20 * (reach * reach - d);
            for (auto &f : game.foes)
                if (f.alive && f.type == FoeType::Can && f.can.state != CanState::Rolling)
                    for (int tick = 0; tick <= steps; tick += 2) {
                        Point q = game.player + Point{dx * tick * stride, dy * tick * stride};
                        if (squared(fly(f.pos, f.velocity, tick) - q) < 22 * 22)
                            cost += 100000;
                    }
            for (auto &piece : game.shrapnel)
                if (piece.ticksLeft && squared(piece.pos - half) < 20 * 20)
                    cost += 50000;
            if (cost < best) {
                best = cost;
                in.dx = dx;
                in.dy = dy;
            }
        }
    for (auto &f : game.foes)
        if (f.alive && f.type == FoeType::Sheep && squared(f.pos - game.player) < reach * reach)
            in.fire = false;
}
// How close something comes to Mr Cow, in square pixels, on a straight line past him
inline int passing(Point from, Point to) {
    from = from.pixels();
    to = to.pixels();
    const Point d = to - from;
    const int length = d.x * d.x + d.y * d.y, along = -(from.x * d.x + from.y * d.y);
    if (along <= 0 || !length)
        return from.x * from.x + from.y * from.y;
    if (along >= length)
        return to.x * to.x + to.y * to.y;
    const int across = (from.x * d.y - from.y * d.x) / 16;
    return int(int64_t(across) * across * 256 / length);
}
// In space, imagine each way to push for a third of a second and then drift, and compare how
// close that comes to every asteroid, saucer and bullet, and to the nearest calf. Once they are all safe, go
// after the foes instead, but stop within range.
inline Input fly(const Game &game) {
    constexpr int push = 8, step = 4, steps = 8; // Ticks
    constexpr int berth = 16, urgency = 4;       // For bullets
    Input in;
    // The nearest copy of something, as Mr Cow can cross the edges
    const auto offset = [&](Point p) { return game.nearest(p) - game.player; };
    const Calf *calf = nullptr;
    int best = 0x7fffffff;
    for (const auto &c : game.calves)
        if (c.alive)
            if (const int d = squared(offset(c.pos)); d < best) {
                best = d;
                calf = &c;
            }
    struct Rock {
        Point offset, velocity;
        int reach;
    } rocks[maxFoes], bullets[maxShrapnel];
    int count = 0, incoming = 0;
    for (const auto &piece : game.shrapnel)
        if (piece.ticksLeft)
            bullets[incoming++] = {offset(piece.pos), piece.velocity, berth};
    const Foe *target = nullptr;
    const int range = game.arsenal.selected == Weapon::Laser ? laserRange : plasmaRange;
    int closest = range * range;
    const Foe *prey = nullptr;
    int away = 0x7fffffff;
    for (const auto &f : game.foes) {
        if (!f.alive || f.waiting)
            continue;
        const Point d = offset(f.pos);
        if (squared(d) < 150 * 150)
            rocks[count++] = {d, f.velocity, radius(f.type) + (isSaucer(f.type) ? 28 : 18)};
        // Shots cannot cross the edges.
        const int far = squared(f.pos - game.player);
        if (f.solid() && far < closest) {
            closest = far;
            target = &f;
        }
        if (!calf && far < away) {
            away = far;
            prey = &f;
        }
    }
    int least = 0x7fffffff;
    for (int dx = -1; dx <= 1; ++dx)
        for (int dy = -1; dy <= 1; ++dy) {
            const int kick = dx && dy ? 34 : 49; // As much faster each tick
            int cost = 0;
            Point before{};
            for (int i = 1; i <= steps; ++i) {
                const int t = i * step;
                const int pushed = t <= push ? t * (t + 1) / 2 : push * (push + 1) / 2 + push * (t - push);
                const Point moved{game.drift.x * t + dx * kick * pushed, game.drift.y * t + dy * kick * pushed};
                for (int n = 0; n < count; ++n) {
                    const Rock &rock = rocks[n];
                    const int d = squared(rock.offset + Point{rock.velocity.x * t, rock.velocity.y * t} - moved);
                    if (d < rock.reach * rock.reach)
                        cost += (rock.reach * rock.reach - d) * (steps + 3 - i);
                }
                // A bullet is so quick that it could pass him between two steps.
                for (int n = 0; n < incoming; ++n) {
                    const Rock &bullet = bullets[n];
                    const Point v = bullet.velocity;
                    const Point from = bullet.offset + Point{v.x * (t - step), v.y * (t - step)} - before;
                    const Point to = bullet.offset + Point{v.x * t, v.y * t} - moved;
                    const int d = passing(from, to);
                    if (d < bullet.reach * bullet.reach)
                        cost += (bullet.reach * bullet.reach - d) * (steps + 3 - i) * urgency;
                }
                before = moved;
                if (i == steps) {
                    constexpr int near = 60;
                    if (calf)
                        cost += squared(offset(calf->pos) + Point{calf->velocity.x * t, calf->velocity.y * t} - moved) / 8;
                    else if (prey)
                        cost += std::max(0, squared(prey->pos - game.player + Point{prey->velocity.x * t, prey->velocity.y * t} - moved) - near * near) / 8;
                }
            }
            if (cost < least) {
                least = cost;
                in.dx = dx;
                in.dy = dy;
            }
        }
    if (target) {
        int ticks = 0;
        while (ticks * ticks * 64 < closest)
            ++ticks;
        in.aim = target->pos + Point{target->velocity.x * ticks, target->velocity.y * ticks};
        in.fire = true;
    }
    return in;
}
// Round a sun, nothing goes straight. Follow the path of everything that matters, and of Mr Cow
// for each way to push, then compare them in the same way.
inline Input circle(const Game &game) {
    constexpr int push = 8, step = 4, steps = 8; // Ticks
    constexpr int heat = 40, berth = 16, near = 60, reachOfJet = 120;
    struct Body {
        Point path[steps];
        int reach, weight;
        bool wraps;
    };
    Body bodies[maxFoes + maxShrapnel];
    int count = 0;
    const auto follow = [&](Point pos, Point velocity, Grain grain, bool pulled, int margin, Point *path) {
        for (int t = 1; t <= step * steps; ++t) {
            if (pulled)
                fall(pos, velocity, grain);
            pos = pos + velocity;
            if (margin >= 0)
                pos = wrap(pos, margin);
            if (t % step == 0)
                path[t / step - 1] = pos;
        }
    };
    // The nearest copy of something, if it can cross the edges
    const auto apart = [](Point a, Point b, bool wraps) {
        Point d = a - b;
        if (wraps) {
            d.x += d.x > width * scale / 2 ? -width * scale : d.x < -width * scale / 2 ? width * scale : 0;
            d.y += d.y > height * scale / 2 ? -height * scale : d.y < -height * scale / 2 ? height * scale : 0;
        }
        return d;
    };
    const auto hidden = [](Point from, Point to) {
        return passing(from - sunSpot, to - sunSpot) < (sunRadius + 2) * (sunRadius + 2);
    };
    const int range = game.arsenal.selected == Weapon::Laser ? laserRange : plasmaRange;
    const Foe *target = nullptr;
    const Point *prey = nullptr;
    int closest = range * range, away = 0x7fffffff;
    for (const auto &f : game.foes) {
        if (!f.alive || f.waiting)
            continue;
        Body &body = bodies[count++];
        follow(f.pos, f.velocity, f.grain, isRock(f.type), isRock(f.type) ? 16 : saucerMargin(f.type), body.path);
        body.reach = radius(f.type) + (isSaucer(f.type) ? 28 : 18);
        body.weight = 1;
        body.wraps = true;
        const int far = squared(f.pos - game.player);
        if (f.solid() && far < closest && !hidden(game.player, f.pos)) {
            closest = far;
            target = &f;
        }
        if (far < away) {
            away = far;
            prey = body.path;
        }
    }
    for (const auto &piece : game.shrapnel)
        if (piece.ticksLeft) {
            Body &body = bodies[count++];
            follow(piece.pos, piece.velocity, piece.grain, true, -1, body.path);
            body.reach = berth;
            body.weight = 4;
            body.wraps = false;
        }
    Point herd[maxCalves][steps];
    int calves = 0;
    for (const auto &c : game.calves)
        if (c.alive)
            follow(c.pos, c.velocity, c.grain, true, calfRadius, herd[calves++]);
    Input in;
    int least = 0x7fffffff;
    for (int dx = -1; dx <= 1; ++dx)
        for (int dy = -1; dy <= 1; ++dy) {
            // Coast unless there is something to gain.
            int cost = dx || dy ? 30 : 0, gain = 0x7fffffff;
            Point pos = game.player, velocity = game.drift;
            Grain grain = game.grain;
            const Point kick = stepTowards(at(32 * dx, 32 * dy), stride(reachOfJet) / hz);
            for (int i = 0; i < steps; ++i) {
                const Point before = pos;
                for (int t = 1; t <= step; ++t) {
                    if (i * step + t <= push)
                        velocity = velocity + kick;
                    fall(pos, velocity, grain);
                    pos = wrap(pos + velocity, 0);
                }
                const int soon = steps + 3 - i;
                if (const int d = squared(pos - sunSpot); d < heat * heat)
                    cost += (heat * heat - d) * soon * 2;
                for (int n = 0; n < count; ++n) {
                    const Body &body = bodies[n];
                    const Point to = apart(body.path[i], pos, body.wraps);
                    // Bullets are quick, so look at the stretch in between too.
                    const int d = body.wraps || !i ? squared(to) : passing(apart(body.path[i - 1], before, false), to);
                    if (d < body.reach * body.reach)
                        cost += (body.reach * body.reach - d) * soon * body.weight;
                }
                for (int n = 0; n < calves; ++n)
                    gain = std::min(gain, squared(apart(herd[n][i], pos, true)) / 8 + i * 8);
                if (!calves && prey && i == steps / 2)
                    gain = std::max(0, squared(prey[i] - pos) - near * near) / 8;
            }
            if (calves || prey)
                cost += gain;
            if (cost < least) {
                least = cost;
                in.dx = dx;
                in.dy = dy;
            }
        }
    if (target) {
        int ticks = 0;
        while (ticks * ticks * 64 < closest)
            ++ticks;
        in.aim = target->pos + Point{target->velocity.x * ticks, target->velocity.y * ticks};
        in.fire = true;
    }
    return in;
}
inline Input steer(const Game &game, const Tactics &tactics) {
    Input in;
    if (game.phase != Phase::Playing) {
        in.enter = true;
        return in;
    }
    if (game.space)
        return game.sun ? circle(game) : fly(game);
    for (int i = 0; i < maxCalves; ++i) {
        const auto &c = game.calves[(i + tactics.first) % maxCalves];
        if (c.alive) {
            auto d = c.pos - game.player;
            in.dx = (d.x > scale) - (d.x < -scale);
            in.dy = (d.y > scale) - (d.y < -scale);
            break;
        }
    }
    in.cycle = tactics.plasma && game.arsenal.selected == Weapon::Laser;
    int best = 1000000;
    for (auto &f : game.foes)
        if (f.alive && (f.type != FoeType::Can || worthLaunching(game, f))) {
            auto d = (f.pos - game.player).pixels();
            int distance = d.x * d.x + d.y * d.y;
            bool urgent = f.type == FoeType::Rustler || distance < 40 * 40;
            int priority = distance + (urgent ? 0 : 100000);
            if (priority < best) {
                best = priority;
                if (!game.exposed()) {
                    in.dx = (d.x > 0) - (d.x < 0);
                    in.dy = (d.y > 0) - (d.y < 0);
                }
                auto p = f.pos.pixels();
                if (f.type == FoeType::Dog && game.arsenal.selected == Weapon::Plasma) {
                    p.x += f.velocity.x * 8 / scale;
                    p.y += f.velocity.y * 8 / scale;
                }
                if (tactics.lead && f.type == FoeType::Rustler) {
                    int ticks = 0;
                    while (ticks * ticks * 64 < distance)
                        ++ticks;
                    p = (f.pos + Point{f.velocity.x * ticks, f.velocity.y * ticks}).pixels();
                }
                in.aim = at(p.x, p.y);
                in.fire = true;
            }
        }
    if (tactics.reach)
        keepClear(game, in, tactics.reach);
    return in;
}
} // namespace cow
