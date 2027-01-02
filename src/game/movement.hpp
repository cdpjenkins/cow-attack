#pragma once
#include "arithmetic.hpp"
#include "game.hpp"
namespace cow {
constexpr int body = 6, bigBody = 8, catBody = 5;
constexpr int rollSpeed = 36, launchSpeed = 160;
constexpr int widest = 12;
// How far past the edge a flying saucer is out of sight
constexpr int saucerMargin(FoeType type) { return type == FoeType::Saucer ? 12 : 8; }
constexpr int strikeRange = 48; // How far a snake lunges
constexpr int radiusOf(FoeType type) {
    return type == FoeType::Mandelbrot || type == FoeType::Triangle || type == FoeType::AI ||
                   type == FoeType::Asteroid
               ? 12
           : type == FoeType::GiantRat                              ? 10
           : type == FoeType::Fragment || type == FoeType::BigRat ||
                     type == FoeType::Boulder
               ? 7
           : type == FoeType::ZombieCalf || type == FoeType::Shard || type == FoeType::Rat ||
                   type == FoeType::Grenade || type == FoeType::Pebble ||
                   type == FoeType::Grinner
               ? 4
           : type == FoeType::Saucer      ? 8
           : type == FoeType::SmallSaucer ? 5
               : body;
}
// Look the radius up, as the rules need it for every pair of things that could touch.
struct Radii {
    uint8_t of[int(FoeType::Shard) + 1]{};
    constexpr Radii() {
        for (int i = 0; i <= int(FoeType::Shard); ++i)
            of[i] = radiusOf(FoeType(i));
    }
};
inline constexpr Radii radii;
constexpr int radius(FoeType type) { return radii.of[int(type)]; }
// The corners of a triangle, where its pieces lie and the only ways it can go.
constexpr Point corners[] = {{0, -1}, {-1, 1}, {1, 1}};
void moveFoe(Foe &f, Game &game, int index);
// Start with the nth foe. Return the number of the first that is not a grinner.
int moveGrinners(const Roll &roll, int n, Game &game);
inline uint32_t next(uint32_t &state) {
#if defined(__mc68000__) && !defined(__mc68020__)
    // The same product from 16-bit halves
    const uint16_t low = state, high = state >> 16;
    const uint16_t upper = low * uint16_t(25) + high * uint16_t(26125);
    state = uint32_t(low) * uint16_t(26125) + (uint32_t(upper) << 16) + 1013904223u;
    static_assert(25 * 65536 + 26125 == 1664525);
#else
    state = state * 1664525u + 1013904223u;
#endif
    return state >> 8;
}
// Use sixteenth-pixel distances so the largest squared field diagonal fits in 32 bits.
inline int square(Point d) {
    int x = d.x / 16, y = d.y / 16;
    return times(x, x) + times(y, y);
}
// Most pairs are far apart, so rule them out before multiplying.
inline bool within(int distance, int reach) { return distance < reach && distance > -reach; }
// A square around a point, to rule out distant things more quickly still.
struct Box {
    Point corner;
    uint32_t side;
    Box(Point centre, int reach)
        : corner(centre - at(reach + 1, reach + 1)), side(2 * (reach + 1) * scale) {}
    bool contains(Point p) const {
        return uint32_t(p.x - corner.x) <= side && uint32_t(p.y - corner.y) <= side;
    }
};
inline bool touches(Point a, Point b, int radius) {
    const Point d = a - b;
    const int reach = radius * scale + 16;
    return within(d.x, reach) && within(d.y, reach) && square(d) <= radius * radius * 256;
}
// The root rounds down to a whole unit, so a short vector could step up to 41%
// too far. Doubling it until one component reaches 1024 keeps the error below
// 0.1% without changing its direction. Scaled products stay within 32 bits.
constexpr int stride(int speed) { return over(speed * scale, hz); }
constexpr Point stepTowards(Point d, int stride) {
    int x = d.x / 16, y = d.y / 16;
    if (!x && !y)
        return {};
    while (x > -1024 && x < 1024 && y > -1024 && y < 1024) {
        x *= 2;
        y *= 2;
    }
    int length = root(times(x, x) + times(y, y));
    return {over(times(x, stride), length), over(times(y, stride), length)};
}
constexpr Point motion(Point d, int speed) { return stepTowards(d, stride(speed)); }
inline int clamp(int v, int low, int high) { return v < low ? low : v > high ? high : v; }
// Whether something of this radius would be in a hedge, and where it would stop.
constexpr bool blockedAcross(int x, int radius) {
    return x < (west + radius) * scale || x > (east - radius) * scale;
}
constexpr bool blockedDown(int y, int radius) {
    return y < (north + radius) * scale || y > (south - radius) * scale;
}
inline Point clear(Point p, int radius) {
    return {clamp(p.x, (west + radius) * scale, (east - radius) * scale),
            clamp(p.y, (north + radius) * scale, (south - radius) * scale)};
}
// Leave one side of the screen and come back on the other, once this many pixels past it.
inline Point wrap(Point p, int margin) {
    const int across = (width + 2 * margin) * scale, down = (height + 2 * margin) * scale;
    const int edge = margin * scale;
    p.x += p.x < -edge ? across : p.x >= across - edge ? -across : 0;
    p.y += p.y < -edge ? down : p.y >= down - edge ? -down : 0;
    return p;
}
// The pull of the sun for each sixteenth of a pixel from it, in 1/16384 of a unit, at every
// half pixel of distance. It gets weaker with the square of the distance.
struct Gravity {
    static constexpr int reach = 416, fraction = 14;
    int16_t of[reach]{};
    constexpr Gravity() {
        for (int i = 0; i < reach; ++i) {
            const int64_t n = 2 * i + 1, pull = 3221225472ll / (n * n * n);
            of[i] = pull > INT16_MAX ? INT16_MAX : int16_t(pull);
        }
    }
};
inline constexpr Gravity gravity;
// Let the sun pull on something for a tick.
inline void fall(Point pos, Point &velocity, Grain &grain) {
    const Point d = sunSpot - pos;
    const int slot = root(square(d)) >> 3, pull = gravity.of[slot < Gravity::reach ? slot : Gravity::reach - 1];
    constexpr int half = 1 << (Gravity::fraction - 1);
    const auto add = [&](int distance, int &speed, int16_t &rest) {
        const int total = rest + times(distance / 16, pull), whole = (total + half) >> Gravity::fraction;
        speed += whole;
        rest = total - (whole << Gravity::fraction);
    };
    add(d.x, velocity.x, grain.x);
    add(d.y, velocity.y, grain.y);
}
// The speed that keeps something going round the sun in a circle, always the same way round
inline Point orbit(Point pos) {
    const Point d = pos - sunSpot;
    const int distance = root(square(d));
    // Right in the middle there is no orbit, and the sum would not fit.
    return distance >= 4 ? stepTowards({-d.y, d.x}, root(quotient(201326592, distance))) : Point{};
}
inline bool burns(Point pos, int margin = 0) { return touches(pos, sunSpot, sunRadius + margin); }
// Wander about, turning every so often: after two calm spells on average.
inline void roam(Point &pos, Point &velocity, int &turns, int speed, int radius, uint32_t &rng,
                 int calm = hz) {
    constexpr Point headings[] = {{1, 0},  {1, 1},   {0, 1},  {-1, 1},
                                  {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
    if (!turns) {
        Point old = velocity;
        do {
            Point p = headings[next(rng) % 8];
            velocity = motion(at(p.x * 32, p.y * 32), speed);
        } while (velocity.x == old.x && velocity.y == old.y);
        turns = calm + remainder(next(rng), 2 * calm + 1);
    }
    --turns;
    Point p = pos + velocity;
    if (blockedAcross(p.x, radius))
        velocity.x = -velocity.x;
    if (blockedDown(p.y, radius))
        velocity.y = -velocity.y;
    pos = pos + velocity;
}
// Any direction. Each number has its own statement, because compilers differ in which argument
// of a call they work out first, and every machine must play the same game.
inline Point anyWay(uint32_t &random) {
    const int x = remainder(next(random), 65) - 32;
    const int y = remainder(next(random), 65) - 32;
    return at(x, y);
}
} // namespace cow
