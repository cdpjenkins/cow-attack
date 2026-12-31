#pragma once
#include "player.hpp"
#include <string>

// Let the scripted player try a level many times, to see how hard it is.
namespace cow {
struct Estimate {
    int games = 0, wins = 0;
    int perfect = 0; // Wins that saved every calf
    int ticks = 0;   // The wins took this long in all
    int cat = -1;    // Wins that Mr Cat survived, or -1 if he is not there
};
class Trial {
    Level level;
    Tactics tactics;

  public:
    static constexpr int games = 300, longest = 180 * hz;
    Estimate result;
    explicit Trial(const Level &what) : level(what), tactics(tacticsFor(what)) {
        result.cat = level.cat ? 0 : -1;
    }
    bool done() const { return result.games == games; }
    // Play one game. The same ones come up every time, so that an unchanged level always
    // gets the same result.
    void play() {
        Game game(uint32_t(++result.games));
        game.begin(level);
        game.tick({.enter = true});
        int ticks = 1;
        // Losing a life starts the level again, which ends the trial.
        for (; game.phase == Phase::Playing && ticks < longest; ++ticks)
            game.tick(steer(game, tactics));
        if (game.phase == Phase::Clear || game.phase == Phase::Victory) {
            ++result.wins;
            result.perfect += !game.lost;
            result.ticks += ticks;
            result.cat += game.cat.alive;
        }
    }
};
inline int percent(int part, const Estimate &all) {
    return all.games ? (part * 100 + all.games / 2) / all.games : 0;
}
// Compare it with an earlier result for the same level, if there is one.
inline std::string describe(const Estimate &now, const Estimate &last) {
    std::string text = "Wins " + std::to_string(percent(now.wins, now)) + " in 100   Saves all " +
                       std::to_string(percent(now.perfect, now));
    // With Mr Cat there is only just room for it all.
    text += now.cat < 0 ? " in 100" : "   Mr Cat " + std::to_string(percent(now.cat, now));
    if (now.wins)
        text += "   " + std::to_string((now.ticks / now.wins + hz / 2) / hz) + " seconds";
    if (last.games) {
        const char *join = now.cat < 0 ? " and " : " ";
        text += "   Was " + std::to_string(percent(last.wins, last)) + join +
                std::to_string(percent(last.perfect, last));
        if (now.cat >= 0 && last.cat >= 0)
            text += join + std::to_string(percent(last.cat, last));
    }
    return text;
}
} // namespace cow
