#pragma once
#include "view/view.hpp"

namespace cow {
// Draw a beam the slow way, with a box for every pixel, to compare with the quick one.
template <typename Surface>
void boxBeam(Surface &surface, Point from, Point to, Ink core, Ink halo, bool glowing) {
    int x = from.x, y = from.y;
    const int sx = to.x > x ? 1 : -1, sy = to.y > y ? 1 : -1;
    const int dx = (to.x - x) * sx, dy = (to.y - y) * sy;
    int error = dx - dy;
    while (x >= 0 && x < width && y >= 0 && y < height) {
        if (glowing && x && y && x < width - 1 && y < height - 1) {
            if (dx >= dy)
                surface.box(x, y + hud - 1, 1, 3, halo);
            else
                surface.box(x - 1, y + hud, 3, 1, halo);
        }
        surface.box(x, y + hud, 1, 1, core);
        if (x == to.x && y == to.y)
            break;
        const int twice = 2 * error;
        if (twice > -dy) {
            error -= dy;
            x += sx;
        }
        if (twice < dx) {
            error += dx;
            y += sy;
        }
    }
}

// Beams of every slope from all over the field, half of them close to an edge
struct TestBeam {
    Point from, to;
    bool glowing;
    explicit TestBeam(int n) : glowing(n % 3) {
        uint32_t seed = n * 2654435761u;
        auto random = [&](int range) {
            seed = seed * 1664525 + 1013904223;
            return int((seed >> 16) % uint32_t(range));
        };
        from = {random(width), random(height)};
        if (n % 4 == 0)
            from.x = n % 8 ? random(4) : width - 1 - random(4);
        if (n % 4 == 1)
            from.y = n % 8 == 1 ? random(4) : height - 1 - random(4);
        to = {from.x + random(193) - 96, from.y + random(193) - 96};
        if (n % 16 == 2)
            to.x = from.x;
        if (n % 16 == 6)
            to.y = from.y;
    }
};
} // namespace cow
