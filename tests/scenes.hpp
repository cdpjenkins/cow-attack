#pragma once
#include "game/game.hpp"
#include "game/level.hpp"
#include <algorithm>
#include <iterator>

namespace cow {
// Show 86 scenes covering every level, effect and weapon.
template <typename Record> void showScenes(Record record) {
    Game g(7);
    record(g);
    g.level = levelNamed("Split Herd");
    g.load();
    record(g);
    g.tick({.enter = true});
    for (int i = 0; i < 11; ++i)
        g.tick({.dx = -1, .dy = 1, .aim = at(305, 152), .fire = true});
    record(g);
    g.foes[0].pos = g.player + at(15, 0);
    g.cooldown = 0;
    g.calves[0].pos = g.player + at(-8, 0);
    g.calves[1].pos = g.foes[3].pos;
    g.tick({.aim = at(305, 152), .fire = true});
    record(g);
    for (int i = 0; i < 5; ++i)
        g.tick({});
    record(g);
    g.foes[1].pos = g.player;
    g.tick({});
    record(g);
    for (int i = 0; i < 9; ++i)
        g.tick({});
    record(g);
    g.tick({.enter = true});
    record(g);
    g.level = levelNamed("Off the Lead");
    g.load();
    record(g);
    g.tick({.enter = true});
    for (int i = 0; i < 12; ++i)
        g.tick({.dy = 1});
    record(g);
    g.level = levelNamed("Snake in the Grass");
    g.load();
    record(g);
    g.foes[0].pos = at(122, 92);
    g.tick({.enter = true});
    for (int i = 1; i <= 21; ++i) {
        g.tick({.dy = i > 1 && i <= 11 ? -1 : 0});
        if (i == 10 || i == 16 || i == 21)
            record(g);
    }
    g.level = levelNamed("Lunch Break");
    g.load();
    record(g);
    g.tick({.enter = true});
    for (int i = 1; i <= 34; ++i) {
        g.tick({.dx = -1});
        if (i == 20 || i == 34)
            record(g);
    }
    g = Game(7);
    g.level = levelNamed("Split Herd");
    g.load();
    g.tick({.enter = true});
    for (int i = 0; i < 9; ++i)
        g.tick({.dx = 1});
    record(g);
    g.tick({.aim = at(300, 32), .fire = true});
    record(g);
    g.tick({.cycle = true});
    record(g);
    // Tea, strong shots, a wounded sheep and two explosions
    g.level = levelNamed("Baa Baa Boom");
    g.load();
    record(g);
    g.tick({.enter = true});
    for (int i = 0; i < 20; ++i)
        g.tick({});
    record(g);
    g.player = g.cup.pos;
    g.tick({});
    g.foes[0].pos = g.player + at(60, -40);
    g.foes[1].pos = g.player + at(84, -40);
    for (int i = 0; i < 5; ++i)
        g.tick({.aim = g.foes[0].pos, .fire = true});
    record(g);
    for (int i = 0; i < 16; ++i) {
        g.tick({.aim = g.foes[0].pos, .fire = g.foes[0].alive});
        if (i % 5 == 0)
            record(g);
    }
    g.tick({.aim = at(20, 20), .fire = true, .cycle = true});
    record(g);
    // The Mandelbrot monster creeps, flashes when hit and blows up
    g.level = levelNamed("Final Iteration");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.tick({.cycle = true});
    record(g);
    for (int i = 0; i < 99 && g.foes[0].hurt; ++i)
        g.tick({.aim = g.foes[0].pos, .fire = true});
    record(g);
    g.foes[0].health = 3;
    g.foes[1].pos = g.foes[0].pos + at(-30, 20);
    g.foes[1].health = 1;
    g.shots[0] = {g.foes[1].pos, at(1, 0), true};
    for (int i = 1; i <= 12; ++i) {
        g.tick({});
        if (i == 3 || i == 8 || i == 12)
            record(g);
    }
    // Mr Cow grows, walks about with the laser, then shrinks when he is hit
    g.level = levelNamed("Final Iteration");
    g.load();
    g.arsenal.owned[int(Weapon::Laser)] = true;
    g.arsenal.selected = Weapon::Laser;
    g.tick({.enter = true});
    g.player = g.cup.pos;
    for (int i = 0; i < 3; ++i)
        g.tick({});
    record(g);
    for (int i = 0; i < 12; ++i)
        g.tick({.dx = 1, .dy = -1, .aim = at(40, 60)});
    record(g);
    g.foes[1].pos = g.player + at(13, 0);
    g.tick({});
    record(g);
    for (int i = 0; i < 14; ++i)
        g.tick({.dx = -1});
    record(g);
    // A can rolls, rattles, takes off through a Rustler and is left crushed
    g.level = levelNamed("Shaken Not Stirred");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.foes[3].pos = at(200, 60);
    g.shots[0] = {g.foes[0].pos, at(6, 3), true};
    for (int i = 1; i <= 80; ++i) {
        g.tick({.dy = i < 20 ? 1 : 0});
        if (i == 7 || i == 27 || i == 34 || i == 70)
            record(g);
    }
    // Zombies rise, close in, stagger, splatter and turn a calf
    g.level = levelNamed("Night of the Grazing Dead");
    g.arsenal.selected = Weapon::Plasma;
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 400; // Watch without being caught
    for (int i = 0; i < 18; ++i)
        g.tick({});
    record(g);
    for (int i = 0; i < 200; ++i)
        g.tick({.aim = g.foes[1].pos, .fire = i > 150});
    record(g);
    for (auto &f : g.foes)
        if (f.solid() && f.type == FoeType::Zombie) {
            g.calves[0] = {f.pos, {}, 50, true};
            break;
        }
    for (int i = 0; i < 40; ++i) {
        g.tick({.dx = i % 16 < 8 ? 1 : -1, .aim = g.foes[2].pos, .fire = true});
        if (i == 12 || i == 36)
            record(g);
    }
    // Two triangles glide in, flash when hit and fall apart down to shards
    g.level = levelNamed("Three Is a Herd");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 400;
    for (int i = 0; i < 30; ++i)
        g.tick({});
    record(g);
    for (int hit = 0; hit < 3; ++hit) {
        g.shots[0] = {g.foes[0].pos, at(1, 0), true};
        g.tick({});
        if (hit)
            record(g);
    }
    for (int i = 1; i <= 90; ++i) {
        // Hit every triangle that has come to pieces, one after another.
        const Foe *target = nullptr;
        for (auto &f : g.foes)
            if (f.solid() && f.type == FoeType::Fragment)
                target = &f;
        if (target && i > 8 && i % 4 == 0)
            g.shots[0] = {target->pos, at(1, 0), true};
        if (i == 60)
            for (auto &f : g.foes)
                if (f.solid() && f.type == FoeType::Shard)
                    g.shots[1] = {f.pos, at(1, 0), true};
        g.tick({});
        if (i == 30 || i == 63)
            record(g);
    }
    // Rats of every size, one of them eating, then a giant hurt and blown up
    g.level = levelNamed("The Big Cheese");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 400;
    g.foes[0].pos = g.cheeses[0].pos + at(-9, 0);
    g.foes[1].type = FoeType::BigRat;
    g.foes[1].health = 3;
    g.foes[1].pos = g.cheeses[3].pos + at(10, 0);
    for (int i = 1; i <= 34; ++i) {
        g.tick({});
        if (i == 14 || i == 27 || i == 34)
            record(g);
    }
    for (auto &f : g.foes)
        if (f.alive && f.type == FoeType::GiantRat) {
            g.shots[0] = {f.pos, at(1, 0), true};
            g.tick({});
            record(g);
            f.health = 1;
            g.shots[0] = {f.pos, at(1, 0), true};
            for (int i = 0; i < 4; ++i)
                g.tick({});
            record(g);
            break;
        }
    // The AI thinks, throws, hits Mr Cow with slop and gets what it deserves
    g.level = levelNamed("Not Slop -- Load Bearing");
    g.arsenal.selected = Weapon::Plasma;
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 400;
    for (int i = 1; i <= 92; ++i) {
        g.tick({.dx = i < 12 ? 1 : 0});
        if (i == 45 || i == 53 || i == 66 || i == 92)
            record(g);
    }
    g.foes[0].health = 9;
    g.shots[0] = {g.foes[0].pos, at(1, 0), true};
    g.tick({});
    record(g);
    g.foes[0].health = 1;
    g.shots[0] = {g.foes[0].pos, at(1, 0), true};
    for (int i = 0; i < 6; ++i)
        g.tick({});
    record(g);
    // A snake coils beside a rat, strikes and eats it
    g.level = levelNamed("Fast Food");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.foes[0].pos = g.foes[10].pos + at(-30, 10);
    g.foes[0].velocity = {};
    g.foes[0].wanderTicks = 40;
    for (int i = 1; i <= 24; ++i) {
        g.tick({});
        if (i == 8 || i == 16 || i == 24)
            record(g);
    }
    // Mr Cow drifts through space, crosses an edge, breaks two asteroids and saves a calf
    g.level = levelNamed("The Milky Way");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 400;
    for (int i = 0; i < 12; ++i)
        g.tick({.dx = 1, .dy = -1});
    record(g);
    g.player = at(318, 3);
    g.tick({.dx = 1, .dy = -1});
    record(g);
    g.player = at(160, 92);
    g.drift = {};
    g.foes[0].pos = at(200, 60);
    g.foes[1].pos = at(110, 120);
    g.shots[0] = {g.foes[0].pos, at(1, 0), true};
    g.shots[1] = {g.foes[1].pos, at(1, 0), true};
    for (int i = 1; i <= 14; ++i) {
        g.tick({});
        if (i == 5)
            record(g);
    }
    g.calves[0].pos = g.player + at(6, 0);
    for (int i = 0; i < 3; ++i)
        g.tick({});
    record(g);
    // Two saucers come in. One flashes, fires and is hit, the other blows up, and a saucer
    // crosses the top corner
    g.level = levelNamed("They Come in Peace");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 1000;
    g.foes[0].alive = false;
    for (int i = 1; i <= 215; ++i) {
        g.tick({});
        if (i == 20 || i == 30 || i == 215)
            record(g);
    }
    Foe &saucer = g.foes[1], &small = g.foes[2];
    saucer.pos = at(4, 3);
    small.pos = at(200, 60);
    g.shots[0] = {small.pos, at(1, 0), true};
    g.shots[1] = {saucer.pos, at(1, 0), true};
    for (int i = 1; i <= 9; ++i) {
        g.tick({});
        if (i == 1 || i == 5 || i == 9)
            record(g);
    }
    // Round the sun: in orbit, while an asteroid sinks into it and burns up
    g.level = levelNamed("Here Comes the Sun");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 1000;
    for (int i = 0; i < 40; ++i)
        g.tick({});
    record(g);
    g.foes[0].pos = sunSpot + at(18, -8);
    g.foes[0].velocity = {};
    for (int i = 1; i <= 12; ++i) {
        g.tick({});
        if (i == 2 || i == 12)
            record(g);
    }
    // Mr Cat runs from a dog, shoots, sits down to wash and is caught
    g.level = levelNamed("Raining Cats and Dogs");
    g.arsenal.selected = Weapon::Plasma;
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 400;
    for (Foe &foe : g.foes)
        foe.alive &= &foe == &g.foes[0];
    for (Calf &calf : g.calves)
        calf.velocity = {}, calf.turns = 400;
    g.foes[0].pos = g.cat.pos + at(-50, 30);
    for (int i = 0; i < 9; ++i)
        g.tick({.aim = g.foes[0].pos, .fire = true});
    record(g);
    g.foes[0].alive = false;
    g.foes[1].alive = true;
    for (int i = 0; i < 60; ++i) {
        g.foes[1].pos = at(290, 24);
        g.tick({});
    }
    record(g);
    g.foes[1].pos = g.cat.pos;
    for (int i = 0; i < 4; ++i)
        g.tick({});
    record(g);
    // He eats a giant rat, and survives the level
    g.level = levelNamed("When the Cat's Away");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 400;
    for (Foe &foe : g.foes)
        foe.alive &= foe.type == FoeType::GiantRat;
    const auto giant = std::find_if(std::begin(g.foes), std::end(g.foes), [](const Foe &foe) { return foe.alive; });
    giant->pos = g.cat.pos + at(-6, 0);
    for (int i = 0; i < 3; ++i)
        g.tick({});
    record(g);
    for (Foe &foe : g.foes)
        foe.alive = false;
    for (Calf &calf : g.calves)
        calf.pos = g.player;
    g.tick({});
    record(g);
    // Grinners swarm over the dance floor, and two of them pop
    g.level = levelNamed("Second Summer of Love");
    g.load();
    record(g);
    g.tick({.enter = true});
    g.safe = 400;
    for (int i = 0; i < 40; ++i)
        g.tick({});
    for (int i = 0; i < 2; ++i) {
        g.shots[0] = {g.foes[16 + i].pos, at(1, 0), true};
        for (int n = 0; n < 3; ++n)
            g.tick({});
    }
    record(g);
    for (int i = 0; i < 50; ++i)
        g.tick({});
    record(g);
}
} // namespace cow
