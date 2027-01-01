#pragma once
// Time the busiest scenes. Only the PROF*.PRG diagnostics include this.
#include "game/level.hpp"
#include "game/movement.hpp"
#include "view/view.hpp"
#include <mint/osbind.h>
#include <stdio.h>

namespace cow {
// What to add to a level to make it as busy as it can get
enum class Busy { Already, Shots, Rats, Zombies, Rocks, Saucers, Glass, Swarm, Slop, Sheep };
struct Workload {
    const char *name;
    int level;
    Game game{};

    // The variant is a rarer moment in the same level.
    Workload(const char *title, const char *level, Busy busy = Busy::Already, bool variant = false)
        : name(title), level(levelNamed(level)) {
        game.level = this->level;
        game.load();
        game.phase = Phase::Playing;
        game.fieldAge = 5; // Not the moment when a wave of zombies rises
        // As many shots as one cannon can keep in flight, then as many as fit.
        int shots = 4;
        switch (busy) {
        case Busy::Shots:
            shots = maxShots;
            break;
        case Busy::Rats:
            // Two giants on the loose, with the other rats eating
            for (int i = 0; i < 4; ++i) {
                const Cheese &cheese = game.cheeses[i];
                game.foes[i].pos = cheese.pos + at(0, i < 2 ? 30 : 9);
                game.foes[i].type = i < 2 ? FoeType::GiantRat : FoeType::BigRat;
                game.foes[i].health = 2;
                game.foes[i].rat.cheese = i < 2 ? -1 : i;
            }
            break;
        case Busy::Zombies:
            game.tea = teaTicks;
            // A full crowd with a few bitten calves
            for (int i = 1; i <= maxCrowd + 3; ++i) {
                const Point pos = at(14 + i % 11 * 29, 14 + i / 11 * 38);
                place(i, pos, i > maxCrowd ? FoeType::ZombieCalf : FoeType::Zombie,
                      motion(game.player - pos, 14));
            }
            // Or the tick when the largest wave fills the crowd up
            if (variant) {
                game.fieldAge = 3 * waveTicks;
                for (int i = maxCrowd - 7; i < maxFoes; ++i)
                    game.foes[i].alive = false;
            }
            break;
        case Busy::Rocks:
            // As many asteroids as real play ever has, in the usual mixture
            for (int i = 0; i < 15; ++i)
                place(i, at(14 + i % 5 * 70, 20 + i / 5 * 55),
                      i < 1 ? FoeType::Asteroid : i < 4 ? FoeType::Boulder : FoeType::Pebble, at(1, 1), 1);
            game.drift = at(2, 1);
            break;
        case Busy::Saucers:
            // Every saucer there is, each with two bullets out, and the pieces of one asteroid
            game.foes[1].alive = false;
            for (int i = 2; i < 5; ++i) {
                game.foes[i].waiting = false;
                game.foes[i].pos = at(40 + i * 50, 30 + i * 20);
                game.foes[i].velocity = at(1, 0);
                game.foes[i].trigger = lightTicks + 1;
                for (int n = 0; n < 2; ++n)
                    game.shrapnel[2 * i + n] = {at(30 + i * 40, 50 + n * 60), at(1, 1), 99, false, int8_t(i)};
            }
            for (int i = 5; i < 14; ++i)
                place(i, at(14 + i % 5 * 70, 20 + i / 5 * 55), FoeType::Pebble, at(1, 1), 1);
            game.foes[0].alive = false;
            game.drift = at(2, 1);
            break;
        case Busy::Glass:
            game.tea = teaTicks;
            // Every shard of both triangles, with a few choosing a direction. In real
            // play more than three hardly ever choose at once.
            for (int i = 0; i < 2 * offspring(FoeType::Triangle); ++i)
                place(i, at(20 + i % 6 * 55, 18 + i / 6 * 65), FoeType::Shard, at(1, 0),
                      i % 6 ? 7 + i : 0);
            break;
        case Busy::Swarm:
            // Only on the first tick do they all choose a direction at once.
            for (Foe &f : game.foes)
                if (f.alive)
                    f.velocity = motion(game.player - f.pos, 31);
            break;
        case Busy::Slop:
            // Three grenades on their way while a fourth goes off
            game.foes[0].health = 8;
            game.foes[0].wanderTicks = throwTicks - 1;
            game.say(Phrase::Thinking);
            for (int i = 1; i < 4; ++i)
                place(i, at(200 - 30 * i, 40 * i), FoeType::Grenade, at(-3, 0),
                      i < 3 ? fuseTicks + 9 : fuseTicks / 2);
            for (int i = 0; i < shrapnelPieces; ++i)
                game.shrapnel[i] = {at(60 + i * 18, 40), at(1, 0), 9, true};
            game.foes[4].type = FoeType::Grenade;
            game.blasts[4] = {at(80, 60), 4};
            break;
        case Busy::Sheep:
            // A sheep has just blown up. Real play is hardly ever busier.
            game.foes[0].health = fullHealth(game.foes[0].type) / 2;
            shots = 3;
            if (variant) {
                // Every projectile there is room for, with explosions everywhere
                shots = maxShots;
                game.tea = teaTicks;
            }
            for (int i = 0; i < (variant ? maxShrapnel : shrapnelPieces); ++i)
                game.shrapnel[i] = {at(60 + i % 8 * 18, 40 + i / 8 * 26), at(1, 0), 9};
            for (int i = 1; i < (variant ? 3 : 2); ++i)
                game.blasts[i] = {at(80 * i, 60), 4};
            break;
        case Busy::Already:
            break;
        }
        for (int i = 0; i < shots; ++i)
            game.shots[i] = {at(50 + i * 14, 50 + i * 5), at(8, 0), true};
    }

  private:
    void place(int slot, Point pos, FoeType type, Point velocity, int wanderTicks = 0) {
        game.foes[slot] = {pos, velocity, type, true};
        game.foes[slot].wanderTicks = wanderTicks;
        game.foes[slot].health = fullHealth(type);
    }
};

template <typename Audio, typename Screen, typename Clock, typename Show>
void profile(Screen &front, Screen &back, Clock now, Show show) {
    constexpr int repeats = 100;
    FILE *file = fopen("TIMES.TXT", "w");
    if (!file)
        return;
    static Workload workloads[] = {
        {"Split Herd", "Split Herd", Busy::Shots},
        {"The Big Cheese", "The Big Cheese", Busy::Rats},
        {"Fast Food", "Fast Food"},
        {"Grazing Dead", "Night of the Grazing Dead", Busy::Zombies},
        {"Wave Rising", "Night of the Grazing Dead", Busy::Zombies, true},
        {"Milky Way", "The Milky Way", Busy::Rocks},
        {"Saucers", "They Come in Peace", Busy::Saucers},
        {"Cats and Dogs", "Raining Cats and Dogs"},
        {"Three Is a Herd", "Three Is a Herd", Busy::Glass},
        {"Second Summer", "Second Summer of Love", Busy::Swarm},
        {"Not Slop", "Not Slop -- Load Bearing", Busy::Slop},
        {"Cat's Away", "When the Cat's Away"},
        {"Final Iteration", "Final Iteration", Busy::Sheep},
        {"Stress Test", "Final Iteration", Busy::Sheep, true}};
    static Game game;
    const Input input;
    // Painting the field for the first time is slow, so get it out of the way.
    game = workloads[0].game;
    front.render(game);
    back.render(game);
    // Hundredths of a millisecond per repeat. The clock counts 5 ms.
    auto cost = [&](auto work) {
        Vsync();
        uint32_t start = now();
        for (int i = 0; i < repeats; ++i)
            work();
        return int(now() - start) * 500 / repeats;
    };
    for (const auto &workload : workloads) {
        const Game &busy = workload.game;
        // Present the scene at the game's own pace.
        int fps, speed;
        {
            Audio audio(0);
            Screen *pages[] = {&front, &back};
            uint32_t start = now(), next = start;
            int ticks = 0;
            for (int frame = 0; frame < repeats; ++frame) {
                uint32_t time;
                while (int32_t((time = now()) - next) < 0)
                    Vsync();
                if (time - next > 40)
                    next = time;
                do {
                    game = busy;
                    game.tick(input);
                    audio.play(game.sounds);
                    next += 200 / hz;
                    ++ticks;
                } while (int32_t(time - next) >= 0);
                pages[frame % 2]->render(game);
                if constexpr (Audio::refillAfterDrawing)
                    audio.play(0);
                show(frame % 2);
                Vsync();
            }
            const int elapsed = now() - start;
            fps = 2000 * repeats / elapsed;
            // Below 100% the game is in slow motion.
            speed = 100 * ticks * (200 / hz) / elapsed;
        }
        // Then time each part by itself.
        const int copy = cost([&] { game = busy; });
        const int rules = cost([&] {
                              game = busy;
                              game.tick(input);
                          }) - copy;
        const Cues cues = game.sounds;
        using Mixer = typename Audio::Mixer;
        constexpr bool stereo = Mixer::rate == sampleRate; // The STE plays mono
        static typename Mixer::Sample sound[2 * (Mixer::rate / hz + 1)];
        const int mixing = cost([&] {
            static Mixer mixer;
            mixer.trigger(cues);
            mixer.render(sound, Mixer::rate / hz, stereo);
        });
        // Split drawing into restoring the field and painting what is on it.
        struct Parts {
            int restore, paint;
        };
        auto parts = [&](const Game &scene) -> Parts {
            const int draw = cost([&] { back.render(scene); });
            static Screen drawn;
            drawn = back;
            const int remember = cost([&] { back = drawn; });
            const int restore = cost([&] {
                                    back = drawn;
                                    back.restore();
                                }) - remember;
            return {restore, draw - restore};
        };
        const Parts all = parts(game);
        // The same scene with no foes shows what they cost.
        for (auto &f : game.foes)
            f.alive = false;
        const Parts others = parts(game);
        fprintf(file, "%-15s %d.%d fps at %d%% speed", workload.name, fps / 10, fps % 10,
                speed);
        const struct {
            const char *name;
            int value;
        } figures[] = {{"rules", rules},
                       {"sound", mixing},
                       {"restore", all.restore},
                       {"foes", all.paint - others.paint},
                       {"rest", others.paint},
                       {"total", rules + mixing + all.restore + all.paint}};
        for (const auto &figure : figures)
            fprintf(file, "  %s %d.%02d", figure.name, figure.value / 100, figure.value % 100);
        fprintf(file, " ms\n");
    }
    // Those scenes leave out two things that happen all the time in real play.
    game = workloads[0].game;
    const int same = cost([&] { back.render(game); });
    const int scored = cost([&] {
        game.score ^= 10;
        back.render(game);
    });
    fprintf(file, "Changing the score adds %d.%02d ms\n", (scored - same) / 100,
            (scored - same) % 100);
    game.beam = {game.player, game.player + at(60, 60), beamTicks};
    const int fired = cost([&] { back.render(game); }) - same;
    fprintf(file, "Firing the laser adds %d.%02d ms\n", fired / 100, fired % 100);
    // A new level draws the status bar again and starts to wipe in a new field.
    game.beam = {};
    const int changed = cost([&] {
        for (Tile &tile : game.field.tiles)
            tile = tile == Tile::Grass ? Tile::LastTuft : Tile::Grass;
        back.render(game);
    });
    fprintf(file, "Repainting two rows of tiles adds %d.%02d ms\n", (changed - same) / 100,
            (changed - same) % 100);
    game.phase = Phase::Ready;
    const int opened = cost([&] {
        game.level ^= 1;
        for (Tile &tile : game.field.tiles)
            tile = tile == Tile::Grass ? Tile::LastTuft : Tile::Grass;
        back.render(game);
    });
    fprintf(file, "The first frame of a new level takes %d.%02d ms\n", opened / 100, opened % 100);
    back.lay(game.field);
    const int compared = cost([&] { back.lay(game.field); });
    fprintf(file, "Finding that no tile has changed takes %d.%02d ms\n", compared / 100,
            compared % 100);
    const int parsed = cost([] {
        choose("", 0); // Forget them
        levels();
    });
    fprintf(file, "Reading the standard levels takes %d.%02d ms\n", parsed / 100, parsed % 100);
    fclose(file);
}
} // namespace cow
