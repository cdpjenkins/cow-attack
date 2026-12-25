#pragma once
#include "game.hpp"
namespace cow {
constexpr int body = 6, bigBody = 8;
constexpr int rollSpeed = 36, launchSpeed = 160;
constexpr int radius(FoeType type) {
    return type == FoeType::Mandelbrot || type == FoeType::Triangle ? 12
           : type == FoeType::Fragment                              ? 7
           : type == FoeType::ZombieCalf || type == FoeType::Shard  ? 4
                                                                    : body;
}
// The corners of a triangle, where its pieces lie and the only ways it can go.
constexpr Point corners[] = {{0, -1}, {-1, 1}, {1, 1}};
void moveFoe(Foe &f, Game &game);
inline uint32_t next(uint32_t &state) {
    state = state * 1664525u + 1013904223u;
    return state >> 8;
}
// Use sixteenth-pixel distances so the largest squared field diagonal fits in 32 bits.
inline int square(Point d) {
    int x = d.x / 16, y = d.y / 16;
    return x * x + y * y;
}
// Most pairs are far apart, so rule them out before multiplying.
inline bool within(int distance, int reach) { return distance < reach && distance > -reach; }
inline bool touches(Point a, Point b, int radius) {
    const Point d = a - b;
    const int reach = radius * scale + 16;
    return within(d.x, reach) && within(d.y, reach) && square(d) <= radius * radius * 256;
}
// Work out the integer part of the root one bit at a time, without multiplying.
inline int root(int n) {
    int r = 0;
    for (int bit = 4096 * 4096; bit; bit >>= 2) {
        const int trial = r + bit;
        r >>= 1;
        if (trial <= n) {
            n -= trial;
            r += bit;
        }
    }
    return r;
}
// The root rounds down to a whole unit, so a short vector could step up to 41%
// too far. Doubling it until one component reaches 1024 keeps the error below
// 0.1% without changing its direction. Scaled products stay within 32 bits.
inline Point motion(Point d, int speed) {
    int x = d.x / 16, y = d.y / 16;
    if (!x && !y)
        return {};
    while (x > -1024 && x < 1024 && y > -1024 && y < 1024) {
        x *= 2;
        y *= 2;
    }
    int length = root(x * x + y * y);
    int step = speed * scale / hz;
    return {x * step / length, y * step / length};
}
inline int clamp(int v, int low, int high) { return v < low ? low : v > high ? high : v; }
inline void roam(Point &pos, Point &velocity, int &turns, int speed, int radius, uint32_t &rng) {
    constexpr Point headings[] = {{1, 0},  {1, 1},   {0, 1},  {-1, 1},
                                  {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
    if (!turns) {
        Point old = velocity;
        do {
            Point p = headings[next(rng) % 8];
            velocity = motion(at(p.x * 32, p.y * 32), speed);
        } while (velocity.x == old.x && velocity.y == old.y);
        turns = hz + next(rng) % (2 * hz + 1);
    }
    --turns;
    Point p = pos + velocity;
    if (p.x < radius * scale || p.x > (width - radius) * scale)
        velocity.x = -velocity.x;
    if (p.y < radius * scale || p.y > (height - radius) * scale)
        velocity.y = -velocity.y;
    pos = pos + velocity;
}
} // namespace cow
