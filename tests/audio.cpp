#include "game/game.hpp"
#include "game/level.hpp"
#include <cstdio>
#include <initializer_list>
using namespace cow;
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "Failed: %s\n", #expr); return 1; } } while (0)

// Every clip must play once and stop within the time the game allows for it.
template <typename Mixer> int checkClips(bool stereo) {
    using Sample = typename Mixer::Sample;
    constexpr int rate = Mixer::rate;
    for (Cues cue = Moo; cue < Cues(1) << soundCount; cue *= 2) {
        Mixer mixer;
        mixer.trigger(cue);
        int last = 0;
        for (int i = 0; i < 4 * rate; ++i) {
            Sample pair[2]{};
            mixer.render(pair, 1, stereo);
            CHECK(!stereo || pair[0] == pair[1]);
            if (pair[0])
                last = i;
        }
        CHECK(last > rate / 12 && last < 3 * rate);
        if (cue == Plasma)
            CHECK(last < rate / 5);
        if (cue == Chewing)
            CHECK(last < rate);
        if (cue == Hiss)
            CHECK(last <= 12 * rate / hz);
        if (cue == Rescue)
            CHECK(last < 2 * rate);
    }
    return 0;
}

int main() {
    Game g;
    CHECK(g.sounds == Moo);
    g.tick({.enter = true});
    CHECK(!g.sounds);
    g.calves[0].pos = g.player;
    g.tick({});
    CHECK(g.sounds == Rescue);
    g.tick({});
    CHECK(!g.sounds);
    g.level = levelNamed("Off the Lead");
    g.load();
    g.tick({.enter = true});
    g.calves[0].pos = g.foes[0].pos;
    g.tick({});
    CHECK(g.sounds == (Bark | Bleat) && g.lost == 1);
    g.tick({});
    CHECK(!g.sounds);
    g.level = levelNamed("Snake in the Grass");
    g.load();
    g.foes[0].pos = at(122, 92);
    g.tick({.enter = true});
    g.tick({});
    CHECK(g.sounds == Hiss);
    Game striking = g;
    for (int i = 0; i < 12; ++i)
        striking.tick({});
    CHECK(striking.sounds & Snap);
    g.tick({});
    CHECK(!g.sounds);
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.pos = g.player;
    g.tick({});
    CHECK(g.phase == Phase::Clear && g.sounds == (Moo | Rescue | Perfect));
    g.tick({});
    CHECK(!g.sounds);
    g.level = Game::levelCount() - 1;
    g.load();
    g.tick({.enter = true});
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.alive = false;
    g.tick({});
    CHECK(g.phase == Phase::Victory && g.sounds == (Moo | Perfect));
    g.tick({.enter = true});
    CHECK(g.phase == Phase::Ready && g.sounds == Moo);

    g.tick({.enter = true});
    g.foes[0].pos = g.player + at(20, 0);
    g.tick({.fire = true});
    CHECK(g.sounds == (Plasma | Hooves));
    g.tick({.fire = true});
    CHECK(g.sounds == Explosion);
    g = Game();
    g.tick({.enter = true});
    g.foes[0] = {g.player + at(80, 0), {}, FoeType::Sheep, true};
    g.foes[0].health = 2;
    g.foes[1].alive = g.foes[2].alive = false;
    g.shots[0] = {g.foes[0].pos, at(1, 0), true};
    g.tick({});
    CHECK(g.sounds == Wound);
    g.shots[0] = {g.foes[0].pos, at(1, 0), true};
    g.tick({});
    CHECK(g.sounds == Bang);
    g.level = levelNamed("Lunch Break");
    g.load();
    g.tick({.enter = true});
    g.player = g.grass.pos;
    g.tick({.fire = true});
    CHECK(g.sounds == Chewing);
    Game grazing = g;
    for (int i = 0; i < hz; ++i)
        grazing.tick({});
    CHECK(grazing.sounds & ExtraLife);
    g.tick({.fire = true});
    CHECK(!g.sounds);
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.sounds == DeathCry);
    g.tick({.enter = true});
    g.lives = 1;
    g.foes[0].pos = g.player;
    g.tick({});
    CHECK(g.sounds == GameOver);

    if (checkClips<Mixer>(true) || checkClips<SteMixer>(false))
        return 1;

    // Mixing in blocks must match mixing one sample at a time, even when loud.
    for (Cues cues : {Cues(Moo), Cues(Bark | Hiss | Bang | Yowl), ~Cues(0)}) {
        SteMixer blocks, single;
        blocks.trigger(cues);
        single.trigger(cues);
        for (int i = 0; i < 100; ++i) {
            int8_t block[500];
            blocks.render(block, 500);
            for (int8_t expected : block) {
                int8_t sample;
                single.render(&sample, 1);
                CHECK(sample == expected);
            }
        }
    }
}
