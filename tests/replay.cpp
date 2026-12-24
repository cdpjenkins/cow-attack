// Generate identical inputs from a fixed seed on desktop and Falcon.
// The trace includes actor positions so comparing it checks more than scores.
#include "game/game.hpp"
#include <cstdio>
#include <initializer_list>
using namespace cow;
static int squared(Point d) {
    d = d.pixels();
    return d.x * d.x + d.y * d.y;
}
// Against the slow foes of the later levels, compare where each move leads and
// stay out of reach. Hold fire until shrapnel cannot reach Mr Cow.
static void keepClear(const Game &game, Input &in) {
    constexpr int reach = 76, steps = 12, stride = 3 * scale;
    auto after = [&](int dx, int dy) {
        Point p = game.player + Point{dx * steps * stride, dy * steps * stride};
        p.x = p.x < 6 * scale ? 6 * scale : p.x > (width - 6) * scale ? (width - 6) * scale : p.x;
        p.y = p.y < 6 * scale ? 6 * scale : p.y > (height - 6) * scale ? (height - 6) * scale : p.y;
        return p;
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
static Input steer(const Game &game) {
    Input in;
    if (game.phase != Phase::Playing) {
        in.enter = true;
        return in;
    }
    // On Split Herd, run to the lower calves first to get within range of the Rustlers.
    for (int i = 0; i < maxCalves; ++i) {
        const auto &c = game.calves[game.level == 1 ? (i + 2) % maxCalves : i];
        if (c.alive) {
            auto d = c.pos - game.player;
            in.dx = (d.x > scale) - (d.x < -scale);
            in.dy = (d.y > scale) - (d.y < -scale);
            break;
        }
    }
    // Use the longer-reaching plasma cannon against scattered snakes.
    in.cycle = game.level == 3 && game.arsenal.selected == Weapon::Laser;
    int best = 1000000;
    for (auto &f : game.foes)
        if (f.alive) {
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
                in.aim = at(p.x, p.y);
                in.fire = true;
            }
        }
    if (game.level >= 5)
        keepClear(game, in);
    return in;
}
int main() {
    Game game(1);
    FILE *log = fopen("REPLAY.TXT", "wb");
    if (!log)
        return 1;
    for (int tick = 1; tick <= 2000; ++tick) {
        game.tick(steer(game));
        if (tick % 8 && game.phase != Phase::Victory)
            continue;
        fprintf(log, "%d %d %d %d %d %d %d %d", tick, int(game.phase), game.level, game.lives,
                game.score, game.saved, game.lost, game.enemies());
        auto point = [log](Point p) { fprintf(log, " %d %d", p.x, p.y); };
        point(game.player);
        for (auto &c : game.calves)
            if (c.alive)
                point(c.pos);
        for (auto &f : game.foes)
            if (f.alive)
                point(f.pos);
        for (auto &s : game.shots)
            if (s.active)
                point(s.pos);
        fprintf(log, "\n");
        if (game.phase == Phase::Victory)
            break;
    }
    if (game.phase != Phase::Victory || game.lives != 4 || game.score != 14950)
        return 1;

    // Exercise both restart paths on Falcon as well as desktop.
    game.tick({.enter = true});
    if (game.phase != Phase::Ready || game.level || game.score || game.lives != 3)
        return 1;
    for (int i = 0; i < 500 && game.phase != Phase::Over; ++i)
        game.tick({.enter = game.phase == Phase::Ready});
    if (game.phase != Phase::Over || game.lives)
        return 1;
    game.tick({.enter = true});
    if (game.phase != Phase::Ready || game.level || game.score || game.lives != 3)
        return 1;
    fprintf(log, "Restarted after victory and game over\n");
    return fclose(log) == 0 ? 0 : 1;
}
