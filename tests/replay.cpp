// Generate identical inputs from a fixed seed on desktop and Falcon.
// The trace includes actor positions so comparing it checks more than scores.
#include "editor/player.hpp"
#include <cstdio>
using namespace cow;
int main() {
    Game game(52);
    Tactics tactics;
    FILE *log = fopen("REPLAY.TXT", "wb");
    if (!log)
        return 1;
    for (int tick = 1; tick <= 6000; ++tick) {
        if (game.phase == Phase::Ready)
            tactics = tacticsFor(levels().levels[game.level]);
        game.tick(steer(game, tactics));
        if (tick % 8 && game.phase != Phase::Victory)
            continue;
        fprintf(log, "%d %d %d %d %d %d %d %d", tick, int(game.phase), game.level, game.lives,
                game.score, game.saved, game.lost, game.enemies());
        auto point = [log](Point p) { fprintf(log, " %d %d", p.x, p.y); };
        point(game.player);
        if (game.cat.alive)
            point(game.cat.pos);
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
    if (game.phase != Phase::Victory || game.lives != 4 || game.score != 44960)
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
