// Generate identical inputs from a fixed seed on desktop and Falcon.
// The trace includes actor positions so comparing it checks more than scores.
#include "game/game.hpp"
#include <cstdio>
using namespace cow;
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
    return in;
}
int main() {
    Game game(1);
    FILE *log = fopen("REPLAY.TXT", "wb");
    if (!log)
        return 1;
    for (int tick = 1; tick <= 900; ++tick) {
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
    if (game.phase != Phase::Victory || game.lives != 4 || game.score != 12100)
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
