#pragma once
// The drawing order shared by every colour depth. Only the file that
// instantiates a Canvas should include this, along with its artwork.
#include "actors.hpp"
#include "game/level.hpp"
#include <string.h>
namespace cow {
// The font only has capitals.
inline void capitals(char *to, const char *from) {
    do
        *to++ = *from >= 'a' && *from <= 'z' ? *from - 'a' + 'A' : *from;
    while (*from++);
}
// The items in use, in order. Finding them is a function of its own to keep the
// loop tight, as there are many places to check and few usually hold anything.
template <typename Item, int Size> struct InUse {
    const Item *list[Size];
    template <typename Test> [[gnu::noinline]] InUse(const Item (&items)[Size], Test test) {
        const Item **out = list;
        for (const Item &item : items)
            if (test(item))
                *out++ = &item;
        end_ = out;
    }
    const Item *const *begin() const { return list; }
    const Item *const *end() const { return end_; }

  private:
    const Item *const *end_;
};

template <int Colours> void Canvas<Colours>::init(uint16_t *buffer) {
    prevScore = -1;
    memset(&shown, 0xff, sizeof shown);
    spoken = Phrase::None; // Painting every tile wipes away any words.
    static bool painted = false;
    if (!painted) {
        painted = true;
        // Boxes also mark what they cover, but this surface is about to be reset.
        Surface<Colours>::init(this->backdrop);
        box(0, 0, width, hud, Ink::Panel);
        box(0, hud, width, height, Ink::Pasture);
        border(0, hud, width, height);
    }
    Surface<Colours>::init(buffer);
}
// Draw the part of the line around the field that crosses an area.
template <int Colours> void Canvas<Colours>::border(int x, int y, int w, int h) {
    if (x == 0)
        box(0, y, 1, h, Ink::Blade);
    if (x + w == width)
        box(width - 1, y, 1, h, Ink::Blade);
    if (y == hud)
        box(x, hud, w, 1, Ink::Mint);
    if (y + h >= screenHeight)
        box(x, screenHeight - 1, w, 1, Ink::Mint);
}
// Paint a tile on the clean copy, and have the next restore bring it to this page.
template <int Colours> void Canvas<Colours>::tile(int column, int row, Tile kind) {
    constexpr int rowWords = Surface<Colours>::words / screenHeight, across = rowWords / tileColumns;
    const int x = column * tileSize, y = hud + row * tileSize;
    const int rows = least(tileSize, screenHeight - y);
    auto from = reinterpret_cast<const Pair *>(Art<Colours>::tiles) +
                times(int(kind), tileSize * across / 2);
    auto to = reinterpret_cast<Pair *>(this->backdrop) + times(y, rowWords / 2) + column * (across / 2);
    for (int n = rows; n; --n, to += rowWords / 2, from += across / 2)
        for (int i = 0; i < across / 2; ++i)
            to[i] = from[i];
    this->touch(x, x + tileSize, y, y + rows);
    uint16_t *const page = this->pixels;
    this->pixels = this->backdrop;
    border(x, y, tileSize, tileSize);
    this->pixels = page;
}
// Write in the bottom hedge, where nobody walks. The words go on the clean copy like a tile,
// so they take no time until they change, and whatever passes over them does no harm.
template <int Colours> void Canvas<Colours>::speak(Phrase phrase) {
    static constexpr const char *words[] = {"",
                                            "HERE'S THE KICKER",
                                            "YOU'RE ABSOLUTELY RIGHT!",
                                            "I APOLOGISE FOR THE CONFUSION",
                                            "LET'S TAKE A STEP BACK",
                                            "THINKING...",
                                            "WOULD YOU LIKE ME TO TRY AGAIN?",
                                            "I HOPE THIS HELPS!"};
    static_assert(sizeof words / sizeof *words == int(Phrase::Count));
    if (phrase == spoken)
        return;
    const auto left = [](const char *text) { return (width - 4 * int(strlen(text)) + 1) / 2; };
    // Grow the hedge back over the old words.
    if (const char *old = words[int(spoken)]; *old) {
        const int from = (left(old) - 3) / tileSize;
        for (int column = from; column < tileColumns - from; ++column)
            tile(column, tileRows - 1, shown.tiles[(tileRows - 1) * tileColumns + column]);
    }
    spoken = phrase;
    const char *text = words[int(phrase)];
    if (!*text)
        return;
    uint16_t *const page = this->pixels;
    this->pixels = this->backdrop;
    const int x = left(text), y = screenHeight - 8;
    box(x - 3, y, width - 2 * (x - 3), 7, Ink::Panel);
    this->text(x, y + 1, text, phrase == Phrase::Thinking ? Ink::Gold : Ink::Mint);
    this->pixels = page;
}
// Hardly any frame changes a tile, so find that out quickly, four at a time.
inline bool sameField(const Field &a, const Field &b) {
    static_assert(tileCount % 4 == 0);
    auto left = reinterpret_cast<const Pair *>(a.tiles), right = reinterpret_cast<const Pair *>(b.tiles);
    for (uint16_t n = tileCount / 4; n; --n)
        if (*left++ != *right++)
            return false;
    return true;
}
template <int Colours> void Canvas<Colours>::lay(const Field &field, int limit) {
    if (sameField(field, shown))
        return;
    const Tile *kind = field.tiles;
    for (int row = 0; row < tileRows && limit > 0; ++row)
        for (int column = 0; column < tileColumns; ++column, ++kind) {
            Tile &before = shown.tiles[kind - field.tiles];
            if (before == *kind)
                continue;
            tile(column, row, before = *kind);
            if (!--limit)
                break;
        }
    // So many changes can restore the whole screen, which wipes the status bar.
    if (this->hudTouched())
        prevScore = -1;
}
template <int Colours>
void Canvas<Colours>::number(int x, int y, int n, int digits, Ink ink) {
    char value[10] = {};
    for (int i = digits - 1; i >= 0; --i) {
        const int tens = quotient(n, 10);
        value[i] = '0' + n - times(tens, 10);
        n = tens;
    }
    text(x, y, value, ink);
}
// Show a fraction of a gauge, centred on x with its top at y in the field.
template <int Colours>
void Canvas<Colours>::bar(int x, int y, int w, int value, int full, Ink ink) {
    y = hud + most(1, y);
    box(x - w / 2 - 1, y, w + 2, 4, Ink::Panel);
    box(x - w / 2, y + 1, over(times(w, value), full), 2, ink);
}
template <int Colours> void Canvas<Colours>::drawSnake(const Foe &foe) {
    using art = Art<Colours>;
    const auto &s = foe.snake;
    unsigned side = s.lock.x > s.start.x;
    const Frame<Colours> *frame = nullptr;
    switch (s.state) {
    case SnakeState::Wandering:
        frame = art::slither.sample(heading(foe.velocity, 8), s.age);
        break;
    case SnakeState::Preparing: {
        frame = art::coil.sample(side, s.age);
        // Fixed corners mark the original target, even after it moves.
        auto p = s.lock.pixels();
        Ink color = s.age % 4 < 2 ? Ink::Gold : Ink::Coral;
        for (int dx = -1; dx <= 1; dx += 2)
            for (int dy = -1; dy <= 1; dy += 2) {
                int x = p.x + 9 * dx, y = most(hud, p.y + hud + 9 * dy);
                box(x - (dx > 0 ? 3 : 0), y, 4, 1, color);
                box(x, y - (dy > 0 ? 3 : 0), 1, 4, color);
            }
        break;
    }
    case SnakeState::Striking:
        frame = art::strike.sample(heading(s.lock - s.start, 8), s.age);
        break;
    case SnakeState::Recovering:
        frame = art::rest.sample(side, s.age);
        break;
    case SnakeState::Eating:
        frame = art::eat.sample(side, s.age);
        break;
    }
    if (frame)
        sprite(*frame, foe.pos.pixels());
}

template <int Colours> void Canvas<Colours>::drawCan(const Foe &foe) {
    using art = Art<Colours>;
    const unsigned d = heading(foe.velocity, 8);
    switch (foe.can.state) {
    case CanState::Rolling:
        sprite(*art::can.sample(d, foe.gait), foe.pos.pixels());
        break;
    case CanState::Shaken: {
        // Point out where it will go.
        for (int i = 2; i < 6; ++i) {
            auto p = (foe.pos + Point{foe.velocity.x * i, foe.velocity.y * i}).pixels();
            if (p.x > 0 && p.x < width - 1 && p.y > 0 && p.y < height - 1)
                box(p.x, p.y + hud, 2, 2, foe.can.age % 4 < 2 ? Ink::Gold : Ink::White);
        }
        int shake = foe.can.age / 2 % 2 ? 1 : -1;
        sprite(*art::can_shaken.sample(d, foe.can.age), foe.pos.pixels() + Point{shake, 0});
        break;
    }
    case CanState::Launched:
        for (int i = 2; i >= 0; --i) {
            Point back{foe.velocity.x * (i + 2), foe.velocity.y * (i + 2)};
            sprite(*art::foam.sample(0, i), (foe.pos - back).pixels());
        }
        sprite(*art::can_launched.sample(d, foe.can.age), foe.pos.pixels());
        break;
    }
}

template <int Colours> void Canvas<Colours>::drawZombie(const Foe &foe) {
    using art = Art<Colours>;
    const auto &clip = foe.type == FoeType::ZombieCalf ? art::zombie_calf
                       : foe.hurt < 3                  ? art::zombie_hurt
                                                       : art::zombie;
    sprite(*(foe.rising ? art::grave.sample(0, riseTicks - foe.rising)
                        : clip.sample(heading(foe.velocity, 8), foe.gait)),
           foe.pos.pixels());
}

template <int Colours> void Canvas<Colours>::drawRat(const Foe &foe) {
    using art = Art<Colours>;
    // Flicker between the old and new sizes, ending on the new one.
    const bool before = foe.grown < resizeTicks && foe.grown / 2 % 2 == 0;
    const bool hurt = foe.hurt < 3;
    const auto &big = hurt ? art::big_rat_hurt : art::big_rat;
    const auto &clip = foe.type == FoeType::GiantRat ? (before ? big : hurt ? art::giant_rat_hurt : art::giant_rat)
                       : foe.type == FoeType::BigRat ? (before ? art::rat : big)
                                                     : art::rat;
    sprite(*clip.sample(heading(foe.velocity, 8), foe.gait), foe.pos.pixels());
}

template <int Colours> void Canvas<Colours>::drawGrenade(const Foe &foe) {
    using art = Art<Colours>;
    const Point p = foe.pos.pixels();
    const int left = foe.wanderTicks;
    if (foe.airborne()) {
        // Mark where it will land. It stays where it can be shot, above a shadow.
        const int ticks = left - fuseTicks;
        const Point q = (foe.pos + Point{foe.velocity.x * ticks, foe.velocity.y * ticks}).pixels();
        const Ink ink = left % 4 < 2 ? Ink::Gold : Ink::Coral;
        box(q.x - 5, q.y + hud, 3, 1, ink);
        box(q.x + 3, q.y + hud, 3, 1, ink);
        box(q.x, q.y + hud - 5, 1, 3, ink);
        box(q.x, q.y + hud + 3, 1, 3, ink);
        const int drop = times(ticks, lobTicks - ticks) / 12;
        if (p.y + drop < height - 1)
            box(p.x - 2, p.y + hud + drop, 4, 2, Ink::Shadow);
        sprite(*art::grenade.sample(0, foe.gait), p);
        return;
    }
    // Flash faster as the fuse burns down.
    const int beat = left > hz ? 8 : left > hz / 2 ? 4 : 2;
    sprite(*(left % beat < beat / 2 ? art::grenade_lit : art::grenade).sample(0, foe.gait), p);
}

template <int Colours> const Clip<Frame<Colours>> &weaponSprite(Weapon weapon, bool big = false) {
    using art = Art<Colours>;
    static constexpr const Clip<Frame<Colours>> *guns[][2] = {{&art::plasma, &art::big_plasma},
                                                              {&art::laser, &art::big_laser}};
    static_assert(sizeof guns / sizeof *guns == weaponCount);
    return *guns[int(weapon)][big];
}

// Every light flashes before a shot.
template <int Colours> void Canvas<Colours>::drawSaucer(const Foe &foe) {
    using art = Art<Colours>;
    const bool small = foe.type == FoeType::SmallSaucer, firing = foe.flashing();
    const auto &clip = firing           ? (small ? art::saucer_small_firing : art::saucer_firing)
                       : small          ? art::saucer_small
                       : foe.hurt < 3   ? art::saucer_hurt
                                        : art::saucer;
    sprite(*clip.sample(0, firing ? lightTicks - foe.trigger : foe.gait), foe.pos.pixels());
}

template <int Colours> void Canvas<Colours>::drawBeam(const Beam &beam) {
    const Ink core = beam.ticks > 1 ? Ink::White : beam.strong ? Ink::Gold : Ink::Pink;
    const Ink halo = beam.strong ? Ink::Gold : Ink::Glow;
    this->beam(Line(beam.start.pixels(), beam.end.pixels()), core, halo, beam.ticks == beamTicks);
}

template <int Colours> void Canvas<Colours>::render(const Game &g) {
    using art = Art<Colours>;
    // A new page needs every tile at once. After that a new level wipes in from the
    // top, as painting it all in one frame would interrupt the sound.
    const bool fresh = shown.tiles[0] >= Tile::Count;
    lay(g.field, fresh ? tileCount : g.phase == Phase::Playing ? tilesPerFrame : 2 * tilesPerFrame);
    speak(g.speech.phrase);
    this->restore();

    if (g.pickup.available()) {
        // Its rim alternates between gold and white. Only lasers are ever left lying about.
        const bool white = remainder(g.fieldAge, hz) >= 13;
        sprite(*art::laser_pickup.sample(0, white), g.pickup.pos.pixels());
    }
    if (g.grass.available)
        sprite(*art::grass.sample(0, g.fieldAge), g.grass.pos.pixels());
    if (g.cup.available)
        sprite(*art::tea.sample(0, g.fieldAge), g.cup.pos.pixels());
    for (int i = 0; i < maxCalves; ++i) {
        const auto &c = g.calves[i];
        if (!c.alive)
            continue;
        int d = c.velocity.x || c.velocity.y ? heading(c.velocity, 8) : 4;
        if (g.space) // Turn head over heels.
            d = (g.fieldAge / 10 + i * 3) % 8;
        sprite(*(g.space ? art::calf_floating : art::calf).sample(d, g.fieldAge + i * 5), c.pos.pixels());
    }
    if (g.sun) {
        // A stand-in until the sun has a picture. The dots show where his jet can no longer
        // beat its pull.
        const auto [x, y] = sunSpot.pixels();
        constexpr int danger = 32;
        for (int i = -sunRadius; i < sunRadius; ++i) {
            const int half = root(sunRadius * sunRadius - i * i);
            box(x - half, hud + y + i, 2 * half, 1, Ink::Gold);
        }
        for (int i = 0; i < 16; ++i) {
            constexpr int across[] = {32, 30, 23, 12, 0};
            const int q = i % 4, a = across[q], b = across[4 - q];
            const int dx = i < 4 ? a : i < 8 ? -b : i < 12 ? -a : b, dy = i < 4 ? b : i < 8 ? a : i < 12 ? -b : -a;
            static_assert(across[0] == danger);
            box(x + dx, hud + y + dy, 1, 1, Ink::Coral);
        }
    }
    const InUse foes(g.foes, [](const Foe &f) { return f.alive; });
    // Mark each calf that is a target, only once however many foes are after it.
    enum : uint8_t { Unmarked, DogMark, RustlerMark };
    uint8_t marks[maxCalves]{};
    for (const Foe *foe : foes)
        if (foe->type == FoeType::Dog || foe->type == FoeType::Rustler)
            if (const Calf *target = g.targetCalf(*foe))
                marks[target - g.calves] = foe->type == FoeType::Dog ? DogMark : RustlerMark;
    for (int i = 0; i < maxCalves; ++i)
        if (marks[i]) {
            auto [x, y] = g.calves[i].pos.pixels();
            // Keep the warning inside the pasture even at the top edge.
            sprite(*art::mark.sample(0, marks[i] - DogMark), {x, y + (y < 15 ? 6 : -13)});
        }
    // There are so many grinners that they come first, and are drawn together. They all rock
    // to the same beat, so they share one picture.
    const Frame<Colours> *face = nullptr;
    Point spots[maxFoes];
    int grinners = 0;
    for (const Foe *foe : foes) {
        const Foe &f = *foe;
        if (f.waiting)
            continue;
        if (f.type == FoeType::Grinner) {
            if (!face) {
                face = art::grinner.sample(0, f.gait);
                // They stand still until play starts, which is the time to see to the rest.
                if (g.phase == Phase::Ready)
                    this->prepare(*art::grinner.sample(0, g.poseAge));
            }
            spots[grinners++] = f.pos.pixels();
            continue;
        }
        if (f.type == FoeType::Snake) {
            drawSnake(f);
            continue;
        }
        if (f.type == FoeType::Can) {
            drawCan(f);
            continue;
        }
        if (f.type == FoeType::Zombie || f.type == FoeType::ZombieCalf) {
            drawZombie(f);
            continue;
        }
        auto p = f.pos.pixels();
        if (int full = fullHealth(f.type); f.health < full) {
            bool large = f.type == FoeType::Mandelbrot || f.type == FoeType::Triangle ||
                         f.type == FoeType::GiantRat || f.type == FoeType::AI;
            bar(p.x, p.y - (large ? 20 : 13), large ? 24 : 12, f.health, full, Ink::Coral);
        }
        if (f.type == FoeType::AI) {
            if (f.failing())
                sprite(*art::smoke.sample(0, f.gait), {p.x + 5, p.y - 19});
            const auto *pose = art::ai.sample(0, f.gait);
            if (f.hurt < 2)
                pose = art::ai_hurt.sample(0, 0);
            else if (f.thinking())
                pose = art::ai_thinking.sample(0, thinkTicks - f.wanderTicks);
            else if (f.throwing())
                pose = art::ai_throwing.sample(0, 0);
            sprite(*pose, p);
            continue;
        }
        if (f.type == FoeType::Grenade) {
            drawGrenade(f);
            continue;
        }
        if (isRat(f.type)) {
            drawRat(f);
            continue;
        }
        if (f.type == FoeType::Mandelbrot) {
            sprite(*(f.hurt < 2 ? art::mandelbrot_hurt : art::mandelbrot).sample(0, f.gait), p);
            continue;
        }
        if (isRock(f.type)) {
            const auto &rock = f.type == FoeType::Asteroid  ? art::asteroid
                               : f.type == FoeType::Boulder ? art::boulder
                                                            : art::pebble;
            sprite(*rock.sample(0, f.gait), p);
            continue;
        }
        if (isSaucer(f.type)) {
            drawSaucer(f);
            continue;
        }
        if (sierpinski(f.type)) {
            const bool hurt = f.hurt < 3;
            const auto &glass = f.type == FoeType::Shard      ? art::shard
                                : f.type == FoeType::Fragment ? (hurt ? art::fragment_hurt : art::fragment)
                                : hurt                        ? art::triangle_hurt
                                                              : art::triangle;
            sprite(*glass.sample(0, f.gait), p);
            continue;
        }
        Point direction = f.velocity;
        if (!direction.x && !direction.y) {
            const auto *target = g.targetCalf(f);
            direction = (target ? target->pos : g.player) - f.pos;
        }
        const auto &clip = f.type == FoeType::Dog      ? art::dog
                          : f.type == FoeType::Sheep   ? (f.hurt < 3 ? art::sheep_hurt : art::sheep)
                          : f.type == FoeType::Rustler ? art::rustler
                                                       : art::stampeder;
        sprite(*clip.sample(heading(direction, 8), f.gait), p);
    }
    if (grinners)
        this->crowd(*face, spots, grinners);
    if (g.beam.ticks)
        drawBeam(g.beam);
    constexpr unsigned longestBurst =
        most(most(art::saucer_burst.duration(), most(art::can_burst.duration(), art::splat.duration())),
             most(most(art::shatter.duration(), art::slop_burst.duration()), most(most(art::pop.duration(), art::boom.duration()), art::explosion.duration())));
    const InUse bursts(g.blasts, [](const VisualEvent &b) { return b.age < longestBurst; });
    for (const auto *burst : bursts) {
        const FoeType type = g.foes[burst - g.blasts].type;
        const auto &clip = type == FoeType::Can ? art::can_burst
                           : type == FoeType::Zombie || type == FoeType::ZombieCalf
                               ? art::splat
                           : sierpinski(type)     ? art::shatter
                           : type == FoeType::Grenade ? art::slop_burst
                           : type == FoeType::Grinner ? art::pop
                           : isSaucer(type)           ? art::saucer_burst
                           : type == FoeType::Asteroid || (fullHealth(type) > 1 && !isRat(type)) ? art::boom
                                                                  : art::explosion;
        if (auto frame = clip.sample(0, burst->age))
            sprite(*frame, burst->pos.pixels());
    }
    const InUse flying(g.shrapnel, [](const Shrapnel &s) { return s.ticksLeft > 0; });
    for (const auto *piece : flying) {
        sprite(*(piece->bullet() ? art::saucer_bullet : piece->slop ? art::slop : art::shrapnel).sample(0, piece->ticksLeft), piece->pos.pixels());
    }
    for (const auto &s : g.shots)
        if (s.active)
            sprite(*(s.feline ? art::cat_bolt : s.strong ? art::strong : art::bolt).sample(0, 0),
                   s.pos.pixels());
    if (g.cat.alive) {
        const Cat &cat = g.cat;
        const bool still = !cat.velocity.x && !cat.velocity.y;
        const auto *pose = (still ? art::cat_sitting : art::cat_running).sample(heading(cat.facing, 8), cat.gait);
        const Point aim = g.phase == Phase::Ready ? g.aim - cat.pos : cat.direction;
        const auto muzzle = drawRider(*this, cat.pos.pixels(), *pose, art::cat_gun, aim);
        if (auto flash = art::flash.sample(0, cat.flash))
            sprite(*flash, muzzle);
    } else if (auto frame = art::cat_puff.sample(0, g.catDeath.age)) {
        sprite(*frame, g.catDeath.pos.pixels());
    }
    const Frame<Colours> *impact = nullptr;
    if (g.death.age < art::hit.duration() + art::death.duration()) {
        int d = heading(g.lastFacing, 8);
        impact = g.death.age < art::hit.duration()
                     ? art::hit.sample(d, g.death.age)
                     : art::death.sample(d, g.death.age - art::hit.duration());
    }
    if (impact) {
        sprite(*impact, g.death.pos.pixels());
    } else {
        // Flicker between the old and new sizes, ending on the new one.
        bool resizing = g.resized < resizeTicks;
        bool big = (g.tea > 0) != (resizing && g.resized / 2 % 2);
        const auto &pose = g.space     ? art::floating
                           : g.walking ? (big ? art::big_walk : art::walk)
                                       : (big ? art::big_idle : art::idle);
        auto body = pose.sample(heading(g.facing, 8), g.poseAge);
        Point aim = g.phase == Phase::Ready ? g.aim - g.player : g.direction;
        Point pos = g.player.pixels();
        if (g.grazing) {
            Point tuft = g.grass.pos.pixels();
            bool bite = (g.poseAge / 4) % 2;
            if (bite) {
                pos.x += (tuft.x - pos.x) / 4;
                pos.y += (tuft.y - pos.y) / 4;
            }
            sprite(*art::grass.sample(0, g.fieldAge), tuft);
            bar(tuft.x, tuft.y - 16, 16, hz - g.grazing, hz, Ink::Mint);
        }
        // Then blink until he can be hurt again.
        bool hidden = g.phase == Phase::Playing && g.safe && !resizing && g.safe % 4 < 2;
        if (!hidden) {
            const auto &gun = weaponSprite<Colours>(g.arsenal.selected, big);
            const auto draw = [&](Point pos) {
                // A jet pushes him along in space.
                if (g.space && g.walking) {
                    const int gap = g.facing.x && g.facing.y ? 9 : 13;
                    sprite(*art::jet.sample(heading(g.facing, 8), g.poseAge),
                           {pos.x - gap * g.facing.x, pos.y - gap * g.facing.y});
                }
                auto muzzle = drawRider(*this, pos, *body, gun, aim);
                if (auto flash = art::flash.sample(0, g.flashAge))
                    sprite(*flash, muzzle);
            };
            draw(pos);
            // Show the rest of him on the far side as he crosses an edge.
            if (g.space) {
                constexpr int edge = 24; // Counting the jet
                const int x = pos.x < edge ? width : pos.x >= width - edge ? -width : 0;
                const int y = pos.y < edge ? height : pos.y >= height - edge ? -height : 0;
                if (x)
                    draw({pos.x + x, pos.y});
                if (y)
                    draw({pos.x, pos.y + y});
                if (x && y)
                    draw({pos.x + x, pos.y + y});
            }
        }
        // Blink for the last two seconds of the tea.
        if (g.tea) {
            bool shown = g.tea > 2 * hz || g.tea % 8 >= 4;
            bar(pos.x, pos.y + (pos.y < height - 20 ? 14 : -18), 16, shown ? g.tea : 0, teaTicks,
                Ink::Gold);
        }
    }
    for (const auto &e : g.effects) {
        if (!e.ticks)
            continue;
        auto p = e.pos.pixels();
        int age = calfEffectTicks - e.ticks;
        if (e.saved)
            p.y = most(5, p.y - age);
        if (auto frame = (e.saved ? art::rescue : art::loss).sample(0, age))
            sprite(*frame, p);
    }
    if (g.extraLife.age < hz) {
        auto [x, y] = g.extraLife.pos.pixels();
        x = most(1, least(width - 29, x - 14));
        y = hud + most(1, y - 16 - int(g.extraLife.age) / 2);
        box(x - 1, y - 1, 30, 7, Ink::Panel);
        box(x, y + 2, 3, 1, Ink::Gold);
        box(x + 1, y + 1, 1, 3, Ink::Gold);
        text(x + 4, y, "1 LIFE", Ink::Gold);
    }
    // The simulation already accepts Enter. Only delay the panel, so it
    // cannot obscure an impact at the centre of the field.
    if (!impact && g.phase == Phase::Ready) {
        box(77, 42, 166, 23, Ink::Mint);
        box(78, 43, 164, 21, Ink::Panel);
        text(101, 46, "COW ATTACK", Ink::Gold, 3);
        const auto centred = [this](int y, const char *words, Ink ink, int size = 1) {
            const int x = (width - (4 * int(strlen(words)) - 1) * size) / 2;
            text(x, y, words, ink, size);
            // Join two hyphens into a dash.
            for (int i = 0; words[i]; ++i)
                if (words[i] == '-' && words[i + 1] == '-')
                    box(x + (4 * i + 3) * size, y + 2 * size, size, size, ink);
        };
        const Level &level = levels().levels[g.level];
        char title[12 + Level::longestName] = "LEVEL ";
        char *end = title + 6;
        if (g.level >= 9)
            *end++ = '0' + (g.level + 1) / 10;
        *end++ = '0' + (g.level + 1) % 10;
        for (int i = 0; i < 3; ++i)
            *end++ = ' ';
        capitals(end, level.name);
        centred(68, title, Ink::White, 2);
        box(68, 120, 184, 25, Ink::Panel);
        // Once Mr Cow has eaten the grass, it is gone for good.
        if (level.grass && !g.grass.available) {
            centred(124, "GRASS GONE   RESCUE THE CALVES", Ink::Gold);
        } else {
            constexpr Ink inks[] = {Ink::Gold, Ink::White, Ink::Violet};
            char hint[1 + Level::longestHint];
            capitals(hint, level.hint);
            centred(124, hint, inks[int(level.hintColour)]);
        }
        text(105, 134, "ENTER TO START", Ink::Mint, 2);
        if (g.level == 0)
            text(80, 179, "WASD OR ARROWS TO MOVE   MOUSE TO AIM", Ink::White);
        else if (g.cup.available)
            text(78, 179, "DRINK THE TEA TO GROW AND SURVIVE ONE HIT", Ink::Gold);
        else if (g.pickup.available())
            text(76, 179, "TOUCH THE LASER   SPACE TO SWITCH WEAPONS", Ink::Gold);
        else if (g.arsenal.owned[int(Weapon::Laser)])
            text(112, 179, "SPACE TO SWITCH WEAPONS", Ink::Gold);
    } else if (!impact && g.phase != Phase::Playing) {
        const char *title = g.phase == Phase::Over    ? "GAME OVER"
                            : g.phase == Phase::Clear ? "FIELD CLEAR"
                                                      : "VICTORY";
        int n = 0;
        while (title[n])
            ++n;
        // One more line if this level has Mr Cat
        const bool feline = g.phase != Phase::Over && levels().levels[g.level].cat;
        const int extra = feline ? 11 : 0;
        box(54, 71, 216, 76 + extra, Ink::Shadow);
        box(52, 68, 216, 76 + extra, Ink::Mint);
        box(54, 70, 212, 72 + extra, Ink::Panel);
        if (feline && g.cat.alive) {
            text(122, 125, "MR CAT SURVIVED", Ink::White);
            number(186, 125, catBonus, 3, Ink::Gold);
        } else if (feline) {
            text(122, 125, "MR CAT WILL BE BACK", Ink::Pink);
        }
        text(162 - 8 * n, 77, title, Ink::Gold, 4);
        if (g.phase != Phase::Over) {
            text(98, 103, "SAVED", Ink::White);
            number(122, 103, g.saved, 1, Ink::Mint);
            text(146, 103, "LOST", Ink::White);
            number(166, 103, g.lost, 1, g.lost ? Ink::Pink : Ink::White);
            text(186, 103, "BONUS", Ink::White);
            number(210, 103, g.lost ? 0 : 1000, g.lost ? 1 : 4, Ink::Gold);
            if (g.lost)
                text(92, 114, "SAVE EVERY CALF FOR THE 1000 BONUS", Ink::Pink);
            else
                text(132, 114, "PERFECT RESCUE", Ink::Mint);
        } else
            text(118, 107, "THE HERD NEEDS YOU", Ink::Pink);
        text(104, 125 + extra, g.phase == Phase::Clear ? "ENTER FOR NEXT" : "ENTER TO RETRY", Ink::Mint, 2);
    }
    if (g.phase == Phase::Playing || g.phase == Phase::Ready)
        sprite(*art::crosshair.sample(0, 0), g.aim.pixels());
    status(g);
}

// Update a number in the status bar. Leave the digits that are the same as before, or
// draw them all if that is negative.
template <int Colours>
void Canvas<Colours>::counter(int x, int value, int before, int digits, Ink ink) {
    for (x += 4 * (digits - 1); digits && value != before; --digits, x -= 4) {
        const int tens = quotient(value, 10), digit = value - times(tens, 10);
        value = tens;
        if (before >= 0) {
            const int oldTens = quotient(before, 10), old = before - times(oldTens, 10);
            before = oldTens;
            if (digit == old)
                continue;
        }
        this->figure(x, 5, digit, ink);
    }
}

template <int Colours> void Canvas<Colours>::status(const Game &g) {
    const bool damaged = this->hudTouched();
    const int enemies = g.enemies();
    if (prevScore == g.score && prevLives == g.lives && prevEnemies == enemies &&
        prevLost == g.lost && prevSaved == g.saved && prevLevel == g.level && !damaged)
        return;
    const int exposed = g.exposed();
    const bool all = damaged || prevScore < 0 || prevLevel != g.level;
    if (all) {
        prevScore = prevLives = prevEnemies = prevLost = prevSaved = prevExposed = -1;
        box(0, 0, width, hud, Ink::Panel);
        text(5, 5, "LV", Ink::Mint);
        number(16, 5, g.level + 1, g.level < 9 ? 1 : 2, Ink::White);
        text(30, 5, "LIVES", Ink::Mint);
        text(69, 5, "SCORE", Ink::Mint);
        text(128, 5, "FOES", Ink::Coral);
        text(166, 5, "SAVED", Ink::Mint);
        text(208, 5, "LOST", Ink::Pink);
    }
    counter(54, g.lives, prevLives, 1, Ink::White);
    counter(93, g.score, prevScore, 6, Ink::Gold);
    counter(192, g.saved, prevSaved, 1, Ink::White);
    counter(230, g.lost, prevLost, 1, Ink::White);
    // A different number of digits moves whatever is next to it.
    const int digits = enemies > 9 ? 2 : 1;
    const bool moved = all || digits != (prevEnemies > 9 ? 2 : 1);
    if (moved && !all)
        box(150, 5, 7, 5, Ink::Panel);
    counter(150, enemies, moved ? -1 : prevEnemies, digits, Ink::White);

    // Say what is left to do.
    enum Goal { Shoot, Save, Both };
    auto goal = [](int foes, int calves) {
        return foes > 0 && calves == 0 ? Shoot : foes == 0 && calves > 0 ? Save : Both;
    };
    const Goal now = goal(enemies, exposed);
    // Start the message again if any of its words change.
    const bool reworded = moved || now != goal(prevEnemies, prevExposed) ||
                          (now == Shoot && (enemies == 1) != (prevEnemies == 1)) ||
                          (now == Save && (exposed == 1) != (prevExposed == 1));
    if (reworded && !all)
        box(242, 5, 60, 5, Ink::Panel);
    const int before = reworded ? -1 : now == Shoot ? prevEnemies : prevExposed;
    if (now == Shoot) {
        if (reworded) {
            text(242, 5, "SHOOT", Ink::Gold);
            text(270 + 4 * digits, 5, enemies == 1 ? "FOE" : "FOES", Ink::Gold);
        }
        counter(266, enemies, before, digits, Ink::White);
    } else if (now == Save) {
        if (reworded) {
            text(242, 5, "RESCUE", Ink::Gold);
            text(278, 5, exposed == 1 ? "CALF" : "CALVES", Ink::Gold);
        }
        counter(270, exposed, before, 1, Ink::White);
    } else {
        if (reworded)
            text(247, 5, "IN DANGER", Ink::Gold);
        counter(289, exposed, before, 1, Ink::White);
    }
    prevScore = g.score;
    prevLives = g.lives;
    prevEnemies = enemies;
    prevLost = g.lost;
    prevSaved = g.saved;
    prevLevel = g.level;
    prevExposed = exposed;
    this->keepHud();
}
} // namespace cow
