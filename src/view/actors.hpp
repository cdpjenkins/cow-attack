#pragma once
#include "view.hpp"

namespace cow {
// Clockwise from north. Compare against half-sector boundaries in the
// first octant, then reflect. Inputs are game velocities or field deltas.
inline int heading(Point d, int sectors) {
    int x = d.x < 0 ? -d.x : d.x;
    int y = d.y < 0 ? -d.y : d.y;
    if (!x && !y)
        return 0;
    uint32_t major = x > y ? x : y, minor = x > y ? y : x;
    int a = 0;
    if (sectors == 8) {
        a = minor * 4096 >= product(major, 1697);
    } else {
        constexpr int slope[] = {403, 1243, 2189, 3362};
        while (a < 4 && minor * 4096 >= product(major, slope[a]))
            ++a;
    }
    if (x > y)
        a = sectors / 4 - a;
    if (d.y > 0)
        a = sectors / 2 - a;
    return d.x < 0 && a ? sectors - a : a;
}

inline Point anchor(const Placement &frame, Point pos) {
    return {pos.x + frame.anchorX - frame.originX, pos.y + frame.anchorY - frame.originY};
}

// Weapon artwork carries both the pivot (origin) and the muzzle (anchor).
template <int Colours>
Point drawRider(Canvas<Colours> &canvas, Point pos, const Frame<Colours> &body,
                const Clip<Frame<Colours>> &weapon, Point aim) {
    canvas.sprite(body, pos);
    auto mount = anchor(body, pos);
    const auto &gun = *weapon.sample(heading(aim, weapon.directions), 0);
    canvas.sprite(gun, mount);
    return anchor(gun, mount);
}
} // namespace cow
