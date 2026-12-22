#pragma once
#include <stdint.h>

namespace cow {
struct Run {
    uint8_t x, y, count;
};
struct Frame {
    const Run *runs; // null for a rectangular colour-key bitmap
    const uint16_t *pixels;
    uint16_t count;
    uint8_t originX, originY, anchorX, anchorY, w, h;
    uint16_t key;
};

// Frames are direction-major. A one-shot returns nullptr after its last tick.
struct Clip {
    const Frame *frames;
    uint16_t directions, length, ticks;
    bool loop;
    unsigned duration() const { return length * ticks; }
    const Frame *sample(unsigned direction, uint32_t age) const {
        if (direction >= directions)
            return nullptr;
        unsigned index = age / ticks;
        if (index >= length) {
            if (!loop)
                return nullptr;
            index %= length;
        }
        return frames + direction * length + index;
    }
};
} // namespace cow
