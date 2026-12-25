#pragma once
#include <stdint.h>

namespace cow {
// The STE keeps each component's lowest bit above the three ST bits.
inline uint16_t steColour(uint32_t rgb) {
    auto component = [&](int shift) {
        unsigned c = rgb >> shift & 15;
        return c >> 1 | (c & 1) << 3;
    };
    return component(16) << 8 | component(8) << 4 | component(0);
}
} // namespace cow
