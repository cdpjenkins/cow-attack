#pragma once
#include "game/level.hpp"
#include "game/movement.hpp"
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
        crowd |= isRat(type) || type == FoeType::Zombie || type == FoeType::ZombieCalf;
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
inline Input steer(const Game &game, const Tactics &tactics) {
    Input in;
    if (game.phase != Phase::Playing) {
        in.enter = true;
        return in;
    }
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
