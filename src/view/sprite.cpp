#include "view.hpp"

namespace cow {
// Coordinates are relative to the playfield, excluding the HUD. Runs consume
// consecutive source pixels even when a row or part of a run is clipped.
void Canvas::sprite(const Frame &frame, Point pos) {
    int x = pos.x - frame.originX, y = pos.y - frame.originY;
    const uint16_t *source = frame.pixels;
    if (!frame.runs) {
        int a = x < 0 ? 0 : x;
        int b = x + frame.w > width ? width : x + frame.w;
        if (a >= b)
            return;
        for (int j = y < 0 ? -y : 0; j < frame.h && y + j < height; ++j) {
            int row = y + j + hud;
            if (a < left[row])
                left[row] = a;
            if (b > right[row])
                right[row] = b;
            auto data = source + j * frame.w + (a - x);
            auto dest = pixels + row * width + a;
            for (int k = 0; k < b - a; ++k)
                if (data[k] != frame.key)
                    dest[k] = data[k];
        }
        return;
    }
    for (unsigned i = 0; i < frame.count; ++i) {
        const Run &run = frame.runs[i];
        int row = y + run.y;
        int a = x + run.x, b = a + run.count;
        auto data = source;
        source += run.count;
        if (row < 0 || row >= height || b <= 0 || a >= width)
            continue;
        if (a < 0) {
            data -= a;
            a = 0;
        }
        if (b > width)
            b = width;
        row += hud;
        if (a < left[row])
            left[row] = a;
        if (b > right[row])
            right[row] = b;
        auto dest = pixels + row * width + a;
        for (int j = a; j < b; ++j)
            *dest++ = *data++;
    }
}
} // namespace cow
