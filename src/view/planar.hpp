#pragma once
// Bitplane drawing for the 16- and 256-colour screens.
#include "render.hpp"
#ifdef COW_STE
#include "ste/blitter.hpp"
#endif
#include <string.h>

namespace cow {
// Two neighbouring planes are handled as one Pair.
inline const Pair *pairs(const uint16_t *words) { return reinterpret_cast<const Pair *>(words); }
inline Pair *pairs(uint16_t *words) { return reinterpret_cast<Pair *>(words); }
inline uint32_t both(uint16_t mask) { return uint32_t(mask) << 16 | mask; }

// The empty field, copied back wherever the last frame drew something.
template <int Colours> uint16_t backdrop[Surface<Colours>::words];

template <int Colours> const uint32_t *Surface<Colours>::palette() {
    return Art<Colours>::palette;
}

template <int Colours> void Surface<Colours>::init(uint16_t *buffer) {
    pixels = buffer;
    static bool painted = false;
    if (!painted) {
        painted = true;
        uint16_t *out = backdrop<Colours>;
        for (int y = 0; y < screenHeight; ++y) {
            // Working out every pixel takes a 68000 several seconds.
            if (repeatsRow(y)) {
                memcpy(out, out - stride, stride * sizeof *out);
                out += stride;
                continue;
            }
            for (int x = 0; x < width; x += 16, out += planes)
                for (int i = 0; i < 16; ++i) {
                    unsigned colour = Art<Colours>::inks[int(pastureAt(x + i, y))];
                    for (int p = 0; p < planes; ++p)
                        out[p] = out[p] << 1 | (colour >> p & 1);
                }
        }
    }
    for (auto &row : dirty)
        row = (1u << groups) - 1;
    firstDirty = 0;
    lastDirty = screenHeight;
#ifdef COW_STE
    blockCount = 0;
#endif
}

// Mark the groups holding pixels from <= x < to.
template <int Colours> void Surface<Colours>::touch(int from, int to, int top, int bottom) {
    const uint32_t mask = (2u << ((to - 1) >> 4)) - (1u << (from >> 4));
    firstDirty = least(firstDirty, top);
    lastDirty = most(lastDirty, bottom);
    for (int y = top; y < bottom; ++y)
        dirty[y] |= mask;
}
// The same for a whole sprite.
template <int Colours>
void Surface<Colours>::touchBlock(int from, int to, int top, int bottom) {
#ifdef COW_STE
    if (blockCount < maxBlocks) {
        const int left = from >> 4;
        blocks[blockCount++] = {uint16_t(uint16_t(top) * uint16_t(stride) + left * planes),
                                uint8_t(((to - 1) >> 4) - left + 1), uint8_t(bottom - top)};
        return;
    }
#endif
    touch(from, to, top, bottom);
}

template <int Colours> void Surface<Colours>::restore() {
#ifdef COW_STE
    BlockCopier copier(2 * stride);
    for (const Block *block = blocks, *end = blocks + blockCount; block != end; ++block)
        copier.copy(backdrop<Colours> + block->offset, pixels + block->offset,
                    block->groups * planes, block->rows);
    blockCount = 0;
#endif
    const int first = firstDirty, last = lastDirty;
    firstDirty = screenHeight;
    lastDirty = 0;
    for (int y = first; y < last; ++y) {
        uint32_t mask = dirty[y];
        if (!mask)
            continue;
        dirty[y] = 0;
        auto from = pairs(backdrop<Colours> + y * stride);
        auto to = pairs(pixels + y * stride);
        for (; mask; mask >>= 1, from += planes / 2, to += planes / 2)
            if (mask & 1) {
                to[0] = from[0];
                to[1] = from[1];
                if constexpr (planes == 8) {
                    to[2] = from[2];
                    to[3] = from[3];
                }
            }
    }
}

template <int Colours> bool Surface<Colours>::hudTouched() const {
    for (int y = 0; y < hud; ++y)
        if (dirty[y])
            return true;
    return false;
}
template <int Colours> void Surface<Colours>::keepHud() {
    for (int y = 0; y < hud; ++y)
        dirty[y] = 0;
}

// Colour the masked pixels of one 16-pixel group over h rows.
template <int Colours>
void Surface<Colours>::fill(int group, int y, int h, uint16_t mask, unsigned colour) {
    uint16_t bits[planes];
    for (int p = 0; p < planes; ++p)
        bits[p] = colour >> p & 1 ? mask : 0;
    auto row = pixels + y * stride + group * planes;
    const uint32_t keep = ~both(mask);
    for (; h > 0; --h, row += stride) {
        auto to = pairs(row);
        for (int i = 0; i < planes / 2; ++i)
            to[i] = (to[i] & keep) | pairs(bits)[i];
    }
}

template <int Colours> void Surface<Colours>::box(int x, int y, int w, int h, Ink ink) {
    int a = most(x, 0), b = least(x + w, width);
    int top = most(y, 0), bottom = least(y + h, screenHeight);
    if (a >= b || top >= bottom)
        return;
    touch(a, b, top, bottom);
    const int first = a >> 4, last = (b - 1) >> 4;
    for (int group = first; group <= last; ++group) {
        uint16_t mask = 0xffff;
        if (group == first)
            mask &= 0xffff >> (a & 15);
        if (group == last)
            mask &= 0xffff << (15 - ((b - 1) & 15));
        fill(group, top, bottom - top, mask, Art<Colours>::inks[int(ink)]);
    }
}

// Draw whole glyph rows at once. Text must lie entirely on the screen.
template <int Colours>
void Surface<Colours>::text(int x, int y, const char *str, Ink ink, int size) {
    const unsigned colour = Art<Colours>::inks[int(ink)];
    const int glyphWidth = 3 * size;
    uint32_t wide[8] = {}; // Three glyph bits, scaled and left-aligned
    for (int bits = 0; bits < 8; ++bits)
        for (int i = 0; i < glyphWidth; ++i)
            if (bits & (4 >> (i / size)))
                wide[bits] |= 0x80000000u >> i;
    for (; *str; ++str, x += size * 4) {
        int bits = glyph(*str);
        if (!bits)
            continue;
        const int group = x >> 4;
        for (int row = 0; row < 5; ++row) {
            uint32_t mask = wide[bits >> (12 - 3 * row) & 7] >> (x & 15);
            if (!mask)
                continue;
            int top = y + row * size;
            touch(x, x + glyphWidth, top, top + size);
            if (mask >> 16)
                fill(group, top, size, mask >> 16, colour);
            if (mask & 0xffff)
                fill(group + 1, top, size, mask & 0xffff, colour);
        }
    }
}

template <int Colours>
void Surface<Colours>::sprite(const Frame<Colours> &frame, Point pos) {
    const int x = pos.x - frame.originX, y = pos.y - frame.originY;
    const int a = most(x, 0), b = least(x + frame.w, width);
    const int top = most(y, 0), bottom = least(y + frame.h, height);
    if (a >= b || top >= bottom)
        return;
    touchBlock(a, b, top + hud, bottom + hud);
    // Draw each 16-pixel strip in turn. A shifted strip can straddle two groups, either of which may be off
    // screen. The mask discards bits shifted across from the paired plane.
    const int shift = x & 15;
    int group = x >> 4;
    auto strip = frame.rows + (top - y) * (planes + 1);
#ifdef COW_STE
    // The blitter draws anything that is not cut off at the side of the screen.
    if (x >= 0 && x + frame.w <= width) {
        StripPainter<planes> painter(2 * stride, shift);
        auto screen = pixels + (top + hud) * stride + group * planes;
        for (int left = frame.w; left > 0; left -= 16) {
            painter.paint(strip, screen, least(left, 16), bottom - top);
            screen += planes;
            strip += frame.h * (planes + 1);
        }
        return;
    }
#endif
    for (int left = frame.w; left > 0; left -= 16, ++group, strip += frame.h * (planes + 1)) {
        const bool near = group >= 0 && group < groups;
        const bool far = shift + least(left, 16) > 16 && group >= -1 && group + 1 < groups;
        auto row = strip;
        auto screen = pixels + (top + hud) * stride + group * planes;
        if (near && far) {
            // Nearly every sprite straddles two groups, so read its artwork only
            // once for both. Unrolling this is slower on the Falcon.
            for (int n = bottom - top; n; --n, screen += stride) {
                const uint16_t mask = *row++;
                const uint32_t here = both(mask >> shift), beyond = both(mask << (16 - shift));
                const auto from = pairs(row);
                const auto to = pairs(screen), next = to + planes / 2;
                for (int i = 0; i < planes / 2; ++i) {
                    const uint32_t art = from[i];
                    to[i] = (to[i] & ~here) | (art >> shift & here);
                    next[i] = (next[i] & ~beyond) | (art << (16 - shift) & beyond);
                }
                row += planes;
            }
            continue;
        }
        for (int n = bottom - top; n; --n, screen += stride) {
            const uint16_t mask = *row++;
            const auto first = pairs(row), end = pairs(row += planes);
            if (near) {
                const uint32_t draw = both(mask >> shift);
                auto to = pairs(screen);
                for (auto from = first; from != end; ++to)
                    *to = (*to & ~draw) | (*from++ >> shift & draw);
            }
            if (far) {
                const uint32_t draw = both(mask << (16 - shift));
                auto to = pairs(screen + planes);
                for (auto from = first; from != end; ++to)
                    *to = (*to & ~draw) | (*from++ << (16 - shift) & draw);
            }
        }
    }
}
} // namespace cow
