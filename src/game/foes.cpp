#include "movement.hpp"
namespace cow {
namespace {
constexpr int charge = 30, hunt = 24, trot = 26, creep = 12;
constexpr int shamble = 11, scamper = 24;
constexpr int detection = 40, strikeSpeed = 180;
constexpr unsigned warning = 12, tastes = 4; // Take turns to look for rats.

void moveSnake(Foe &f, Game &game) {
    auto &s = f.snake;
    ++s.age;
    switch (s.state) {
    case SnakeState::Eating:
    case SnakeState::Recovering:
        if (s.age < (s.state == SnakeState::Eating ? 2 * hz : hz))
            return;
        s = {};
        [[fallthrough]];
    case SnakeState::Wandering: {
        Point nearest = game.player;
        int best = square(nearest - f.pos);
        for (const auto &calf : game.calves) {
            if (!calf.alive)
                continue;
            int distance = square(calf.pos - f.pos);
            if (distance < best) {
                best = distance;
                nearest = calf.pos;
            }
        }
        if (game.cat.alive) {
            const int distance = square(game.cat.pos - f.pos);
            if (distance < best) {
                best = distance;
                nearest = game.cat.pos;
            }
        }
        // Giants are too big to swallow.
        if ((game.slotOf(f) + game.fieldAge) % tastes == 0)
            for (const auto &rat : game.foes) {
                if (!rat.alive || !hungry(rat.type))
                    continue;
                int distance = square(rat.pos - f.pos);
                if (distance < best) {
                    best = distance;
                    nearest = rat.pos;
                }
            }
        if (!touches(f.pos, nearest, detection)) {
            roam(f.pos, f.velocity, f.wanderTicks, 6, body, game.random);
            return;
        }
        game.sounds |= Hiss;
        s = {SnakeState::Preparing, nearest, f.pos, 0};
        f.velocity = {};
        f.wanderTicks = 0;
        return;
    }
    case SnakeState::Preparing:
        if (s.age < warning)
            return;
        game.sounds |= Snap;
        s.state = SnakeState::Striking;
        s.age = 0;
        [[fallthrough]];
    case SnakeState::Striking: {
        // Move along the original ray. Keep the last step in Striking
        // through collision resolution so a late hit still starts feeding.
        constexpr int range = strikeRange * scale;
        if (s.finished) {
            s.state = SnakeState::Recovering;
            s.age = 0;
            f.velocity = {};
            return;
        }
        int distance = (s.age + 1) * strikeSpeed * scale / hz;
        if (distance >= range) {
            distance = range;
            s.finished = true;
        }
        Point offset = motion(s.lock - s.start, strikeRange * hz);
        Point p = s.start + Point{over(times(offset.x, distance), range),
                                  over(times(offset.y, distance), range)};
        if (blockedAcross(p.x, body) || blockedDown(p.y, body))
            s.finished = true;
        p = clear(p, body);
        f.velocity = p - f.pos;
        f.pos = p;
        return;
    }
    }
}
// At a hedge choose the tangent that increases separation. On a tie,
// head towards the middle of the hedge.
int alongFence(int delta, int position, int extent) {
    if (delta)
        return delta > 0 ? 1 : -1;
    return position < extent * scale / 2 ? 1 : -1;
}
void moveDog(Foe &dog, Game &game) {
    constexpr int approach = 35, escape = 65, sprint = 70;
    Point away = dog.pos - game.player;
    // Separate thresholds prevent rapid switches at the edge of the danger zone.
    dog.fleeing = touches(dog.pos, game.player, dog.fleeing ? 72 : 48);
    dog.gait += dog.fleeing ? 2 : 1;
    if (dog.fleeing) {
        dog.wanderTicks = 0;
        // Contact after the player's step must still count. Shots resolve first.
        if (touches(dog.pos, game.player, body + game.girth())) {
            dog.velocity = {};
            return;
        }
        dog.velocity = motion(away, escape);
        Point p = dog.pos + dog.velocity;
        if (blockedAcross(p.x, body))
            dog.velocity = motion(at(0, alongFence(away.y, p.y, height)), escape);
        else if (blockedDown(p.y, body))
            dog.velocity = motion(at(alongFence(away.x, p.x, width), 0), escape);
    } else if (game.chasesCat(dog)) {
        ++dog.gait;
        dog.wanderTicks = 0;
        dog.velocity = motion(game.cat.pos - dog.pos, sprint);
    } else if (const Calf *target = game.targetCalf(dog)) {
        dog.velocity = motion(target->pos - dog.pos, approach);
    } else {
        roam(dog.pos, dog.velocity, dog.wanderTicks, approach, body, game.random);
        return;
    }
    dog.pos = clear(dog.pos + dog.velocity, body);
}
// Take a step, bouncing off the hedges at the angle of arrival.
bool bounce(Foe &f) {
    const Point p = f.pos + f.velocity;
    f.pos = clear(p, radius(f.type));
    const bool across = f.pos.x != p.x, down = f.pos.y != p.y;
    if (across)
        f.velocity.x = -f.velocity.x;
    if (down)
        f.velocity.y = -f.velocity.y;
    return across || down;
}
void moveCan(Foe &f, Game &game) {
    ++f.gait;
    ++f.can.age;
    if (f.can.state == CanState::Shaken) {
        if (f.can.age < shakeTicks)
            return;
        f.can = {CanState::Launched, 0};
        game.sounds |= Fizz;
    }
    if (bounce(f) && f.can.state == CanState::Launched)
        game.sounds |= Clank;
}
// Move away from one other foe if it is too close. Each tick picks the next one, so a crowd
// spreads out over time.
void part(Foe &f, const Foe &other, int index, int room) {
    if (!touches(f.pos, other.pos, room) || !other.solid())
        return;
    Point apart = f.pos - other.pos;
    if (!square(apart))
        apart = at(index % 2 ? 1 : -1, 1);
    f.pos = f.pos + motion(apart, 2 * hz);
}
void jostle(Foe &f, const Game &game, int index, int room) {
    part(f, game.foes[(index + 1 + game.neighbour) % maxFoes], index, room);
}
// Each zombie has its own pace and they jostle for room, so a crowd spreads out
// instead of merging. They are so slow that checking one neighbour per tick is
// enough, and so is taking turns to choose a new heading.
void moveZombie(Foe &f, Game &game, int index) {
    constexpr int room = 9;
    constexpr unsigned stagger = 5, turns = 4;
    constexpr int paces[] = {stride(shamble), stride(shamble + 2), stride(shamble + 4),
                             stride(shamble + 6)};
    ++f.gait;
    if (f.hurt < stagger)
        return;
    if ((index + game.fieldAge) % turns == 0 || (!f.velocity.x && !f.velocity.y)) {
        const int pace = f.type == FoeType::ZombieCalf ? stride(scamper) : paces[index % 4];
        f.velocity = stepTowards(game.quarry(f.pos) - f.pos, pace);
    }
    f.pos = f.pos + f.velocity;
    jostle(f, game, index, room);
    f.pos = clear(f.pos, body);
}
// It wanders until it smells cheese, runs over and eats. Each piece makes it a
// size bigger, and a giant wants Mr Cow instead.
void moveRat(Foe &f, Game &game) {
    constexpr int smell = 60, giantPace = 24;
    constexpr unsigned sniffs = 4; // Take turns to look for cheese.
    if (f.grown != UINT32_MAX)
        ++f.grown;
    ++f.gait;
    if (f.type == FoeType::GiantRat) {
        f.velocity = motion(game.player - f.pos, giantPace);
        f.pos = clear(f.pos + f.velocity, radius(f.type));
        return;
    }
    Rat &rat = f.rat;
    const bool tiny = f.type == FoeType::Rat;
    const int pace = tiny ? 44 : 34, size = radius(f.type);
    auto left = [&](int n) -> Tile & { return game.field.tiles[game.cheeses[n].tile]; };
    // Another rat may have eaten it.
    if (rat.cheese >= 0 && !edible(left(rat.cheese))) {
        rat = {};
        f.wanderTicks = 0;
    }
    if (rat.cheese < 0 && (game.slotOf(f) + game.fieldAge) % sniffs == 0) {
        int best = 0x7fffffff;
        for (int n = 0; n < game.cheeseCount; ++n) {
            const Point pos = game.cheeses[n].pos;
            if (!edible(left(n)) || !touches(f.pos, pos, smell))
                continue;
            const int distance = square(pos - f.pos);
            if (distance < best) {
                best = distance;
                rat.cheese = n;
            }
        }
        // The cheese stays where it is, so this need only be worked out once.
        if (rat.cheese >= 0)
            f.velocity = motion(game.cheeses[rat.cheese].pos - f.pos, pace);
    }
    if (rat.cheese < 0) {
        roam(f.pos, f.velocity, f.wanderTicks, pace, size, game.random, tiny ? hz / 2 : hz);
        return;
    }
    // Stop beside it, so that the player can see what is left.
    const Point pos = game.cheeses[rat.cheese].pos;
    if (!rat.eating) {
        if (!touches(f.pos, pos, size + 4)) {
            f.pos = f.pos + f.velocity;
            return;
        }
        rat.eating = true;
        game.sounds |= Chewing;
    }
    if (++rat.chewed < biteTicks)
        return;
    rat.chewed = 0;
    Tile &tile = left(rat.cheese);
    tile = Tile(int(tile) + 1);
    if (edible(tile))
        return;
    // Only the rat that takes the last bite grows.
    f.type = tiny ? FoeType::BigRat : FoeType::GiantRat;
    f.health = fullHealth(f.type);
    f.hurt = UINT32_MAX;
    f.grown = 0;
    f.wanderTicks = 0;
    rat = {};
    game.sounds |= tiny ? Squeak : Squeal;
}
// How a triangle moves each tick, and where a whole glide takes it.
struct Glide {
    int ticks;
    Point step[3]{}, reach[3]{};
    constexpr Glide(int speed, int length) : ticks(length) {
        for (int i = 0; i < 3; ++i) {
            step[i] = motion(at(32 * corners[i].x, 32 * corners[i].y), speed);
            reach[i] = {step[i].x * length, step[i].y * length};
        }
    }
};
constexpr Glide triangleGlide(20, 24), fragmentGlide(32, 18), shardGlide(48, 14);
// Glide towards whichever corner leads closest to Mr Cow or Mr Cat, pause, then choose
// again. Uneven glides keep the pieces of one triangle from moving in step.
void moveTriangle(Foe &f, Game &game) {
    constexpr int pause = 6;
    const Glide &glide = f.type == FoeType::Triangle ? triangleGlide
                         : f.type == FoeType::Shard  ? shardGlide
                                                     : fragmentGlide;
    const int size = radius(f.type);
    ++f.gait;
    if (f.rising) {
        --f.rising;
        f.pos = clear(f.pos + f.velocity, size);
        return;
    }
    if (!f.wanderTicks) {
        f.wanderTicks = pause + glide.ticks + remainder(next(game.random), 6);
        const Point target = game.quarry(f.pos);
        int best = 0x7fffffff;
        for (int i = 0; i < 3; ++i) {
            int distance = square(clear(f.pos + glide.reach[i], size) - target);
            if (distance < best) {
                best = distance;
                f.velocity = glide.step[i];
            }
        }
    }
    if (--f.wanderTicks >= pause)
        f.pos = clear(f.pos + f.velocity, size);
}
// Patrol up and down one side of the field, stopping for nothing.
void moveAI(Foe &f, Game &game) {
    constexpr int patrol = 32;
    ++f.gait;
    if (!f.velocity.y)
        f.velocity.y = stride(patrol);
    const int y = f.pos.y + f.velocity.y;
    f.pos = clear(f.pos + f.velocity, radius(f.type));
    if (f.pos.y != y)
        f.velocity.y = -f.velocity.y;
    // The first grenades come sooner.
    if (!f.wanderTicks)
        f.wanderTicks = throwTicks / 2;
    if (--f.wanderTicks == 0) {
        game.lob(f);
        f.wanderTicks = throwTicks;
    } else if (f.wanderTicks == thinkTicks) {
        game.sounds |= Compute;
        game.say(Phrase::Thinking);
    } else if (f.failing() && !game.speech.faltered && !f.thinking()) {
        game.speech.faltered = true;
        game.say(Phrase::StepBack);
    }
}
void moveGrenade(Foe &f) {
    constexpr int roll = 80; // As fast as Mr Cow walks
    ++f.gait;
    // Once it lands, it carries on in the direction it was thrown.
    if (f.wanderTicks-- == fuseTicks)
        f.velocity = motion({16 * f.velocity.x, 16 * f.velocity.y}, roll);
    bounce(f);
}
// Out of sight before it comes back, so that it never has to be in two places.
void moveRock(Foe &f, Game &game) {
    struct Pace {
        int slowest, range;
    };
    constexpr Pace paces[] = {{15, 11}, {25, 21}, {40, 31}};
    const int size = int(f.type) - int(FoeType::Asteroid);
    ++f.gait;
    while (!f.wanderTicks && !f.velocity.x && !f.velocity.y)
        f.velocity = anyWay(game.random);
    if (!f.wanderTicks) {
        // It has a direction, but not yet a speed.
        f.wanderTicks = 1;
        f.velocity = motion(f.velocity, paces[size].slowest + remainder(next(game.random), paces[size].range));
    }
    if (f.rising)
        --f.rising;
    if (game.sun)
        fall(f.pos, f.velocity, f.grain);
    f.pos = wrap(f.pos + f.velocity, 16 >> size);
}
// A flying saucer crosses the screen, weaving up and down. A small one darts about. Each fires
// whenever its trigger runs out.
void moveSaucer(Foe &f, Game &game) {
    constexpr int cruise = 35, dash = 65;
    if (f.waiting)
        return;
    const bool small = f.type == FoeType::SmallSaucer;
    ++f.gait;
    if (!small) {
        // Four seconds for each weave, which ends at the height where it began
        constexpr int quarter = hz, steepness = 8;
        const int beat = remainder(f.gait, 4 * quarter);
        const int climb = beat < 2 * quarter ? beat - quarter : 3 * quarter - beat;
        f.velocity = {f.velocity.x < 0 ? -stride(cruise) : stride(cruise), climb * steepness};
    } else if (f.gait == 1) {
        f.velocity = motion(at(f.velocity.x < 0 ? -32 : 32, 0), dash);
        f.wanderTicks = hz;
    } else if (!f.wanderTicks--) {
        constexpr Point headings[] = {{32, 0},  {32, 32},   {0, 32},  {-32, 32},
                                      {-32, 0}, {-32, -32}, {0, -32}, {32, -32}};
        const Point old = f.velocity;
        do {
            const Point way = headings[next(game.random) % 8];
            f.velocity = motion(at(way.x, way.y), dash);
        } while (f.velocity.x == old.x && f.velocity.y == old.y);
        f.wanderTicks = 15 + remainder(next(game.random), 21);
    }
    Point step = f.velocity;
    // Climb or dive round the sun, whichever is shorter.
    constexpr int berth = 16, swerve = 100;
    if (game.sun && burns(f.pos, radius(f.type) + berth))
        step.y = f.pos.y < sunSpot.y ? -stride(swerve) : stride(swerve);
    f.pos = wrap(f.pos + step, saucerMargin(f.type));
    // Its lights only start to flash if it can fire. If it no longer can once they finish, they
    // will have to flash again.
    if (f.trigger > lightTicks + 1 || (f.trigger == lightTicks + 1 && game.ready(f))) {
        --f.trigger;
    } else if (f.flashing() && --f.trigger == 0) {
        const bool able = game.ready(f);
        if (able)
            game.shoot(f);
        f.trigger = !able ? lightTicks + 1 : small ? 3 * hz / 2 : 2 * hz;
    }
}

} // namespace
// Loads of them, straight at Mr Cow or Mr Cat. They keep apart as zombies do. Move a whole run
// of them at once, which takes a 68000 far less time than one by one.
int moveGrinners(const Roll &roll, int n, Game &game) {
    constexpr int room = 9, near = room * scale + 16, size = radiusOf(FoeType::Grinner);
    constexpr unsigned turns = 4;
    static constexpr int paces[] = {stride(25), stride(29), stride(33), stride(37)};
    const int gap = 1 + game.neighbour;
    for (; n < roll.count && roll.list[n]->type == FoeType::Grinner; ++n) {
        Foe &f = *roll.list[n];
        const int index = roll.slots[n];
        ++f.gait;
        if ((index + game.fieldAge) % turns == 0 || (!f.velocity.x && !f.velocity.y))
            f.velocity = stepTowards((game.cat.alive ? game.quarry(f.pos) : game.player) - f.pos,
                                     paces[index / turns % 4]);
        f.pos = f.pos + f.velocity;
        const Foe &other = *(index + gap < maxFoes ? &f + gap : &f - (maxFoes - gap));
        if (within(f.pos.x - other.pos.x, near) && within(f.pos.y - other.pos.y, near))
            part(f, other, index, room);
        f.pos = clear(f.pos, size);
    }
    return n;
}
void moveFoe(Foe &f, Game &game, int index) {
    if (f.type == FoeType::Snake) {
        moveSnake(f, game);
        return;
    }
    if (f.type == FoeType::Dog) {
        moveDog(f, game);
        return;
    }
    if (f.type == FoeType::Can) {
        moveCan(f, game);
        return;
    }
    if (isRat(f.type)) {
        moveRat(f, game);
        return;
    }
    if (f.type == FoeType::AI) {
        moveAI(f, game);
        return;
    }
    if (f.type == FoeType::Grenade) {
        moveGrenade(f);
        return;
    }
    if (isRock(f.type)) {
        moveRock(f, game);
        return;
    }
    if (isSaucer(f.type)) {
        moveSaucer(f, game);
        return;
    }
    if (sierpinski(f.type)) {
        moveTriangle(f, game);
        return;
    }
    if (f.rising) {
        --f.rising;
        return;
    }
    if (f.type == FoeType::Zombie || f.type == FoeType::ZombieCalf) {
        moveZombie(f, game, index);
        return;
    }
    int speed = f.type == FoeType::Rustler      ? hunt
                : f.type == FoeType::Sheep      ? trot
                : f.type == FoeType::Mandelbrot ? creep
                                                : charge;
    const Calf *calf = game.targetCalf(f);
    Point target = calf ? calf->pos : game.quarry(f.pos);
    f.velocity = motion(target - f.pos, speed);
    ++f.gait;
    f.pos = clear(f.pos + f.velocity, radius(f.type));
}
} // namespace cow
