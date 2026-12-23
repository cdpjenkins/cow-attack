#pragma once
#include "view.hpp"

namespace cow {
// Turn a bitplane screen into one colour index per pixel.
template <int Colours> void decode(const uint16_t *words, uint8_t *out) {
    constexpr int planes = Surface<Colours>::planes;
    for (int n = 0; n < Surface<Colours>::words; n += planes, words += planes)
        for (int bit = 15; bit >= 0; --bit) {
            unsigned index = 0;
            for (int p = 0; p < planes; ++p)
                index |= (words[p] >> bit & 1u) << p;
            *out++ = index;
        }
}
} // namespace cow
