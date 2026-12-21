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
    for (auto &c : game.calves)
        if (c.alive) {
            auto d = c.pos - game.player;
            in.dx = (d.x > scale) - (d.x < -scale);
            in.dy = (d.y > scale) - (d.y < -scale);
            break;
        }
    int best = 1000000;
    for (auto &f : game.foes)
        if (f.alive) {
            auto d = (f.pos - game.player).pixels();
            int priority = d.x * d.x + d.y * d.y + (f.rustler ? 0 : 100000);
            if (priority < best) {
                best = priority;
                in.aim = at(f.pos.pixels().x, f.pos.pixels().y);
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
    for (int tick = 1; tick <= 256; ++tick) {
        game.tick(steer(game));
        if (tick % 8)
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
    }
    fclose(log);
    return game.phase == Phase::Victory && game.lives == 3 && game.score == 4450 ? 0 : 1;
}
