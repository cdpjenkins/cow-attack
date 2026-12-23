#pragma once
// Bitplane drawing for the 16- and 256-colour screens.
#include "render.hpp"
#include <string.h>

namespace cow {
// The empty field, copied back wherever the last frame drew something.
template <int Colours> uint16_t backdrop[Surface<Colours>::words];

inline Ink pastureAt(int x, int y) {
    if (y < hud)
        return Ink::Panel;
    if (y == hud || y == screenHeight - 1)
        return Ink::Mint;
    if (x == 0 || x == width - 1)
        return Ink::Blade;
    int row = (y - 24) % 21;
    if (y < 24 || row > 3)
        return Ink::Pasture;
    // Each tuft is three pixels tall on the right and two on the left.
    int across = x - 10 - (y - row + 2) % 5 * 6;
    if (across < 0)
        return Ink::Pasture;
    across %= 38;
    return (row <= 2 && across == 3) || (row >= 2 && across < 2) ? Ink::Blade : Ink::Pasture;
}

template <int Colours> const uint32_t *Surface<Colours>::palette() {
    return Art<Colours>::palette;
}

template <int Colours> void Surface<Colours>::init(uint16_t *buffer) {
    pixels = buffer;
    static bool painted = false;
    if (!painted) {
        painted = true;
        uint16_t *out = backdrop<Colours>;
        for (int y = 0; y < screenHeight; ++y)
            for (int x = 0; x < width; x += 16, out += planes)
                for (int i = 0; i < 16; ++i) {
                    unsigned colour = Art<Colours>::inks[int(pastureAt(x + i, y))];
                    for (int p = 0; p < planes; ++p)
                        out[p] = out[p] << 1 | (colour >> p & 1);
                }
    }
    for (int y = 0; y < screenHeight; ++y) {
        left[y] = 0;
        right[y] = width;
    }
}

template <int Colours> void Surface<Colours>::restore() {
    for (int y = 0; y < screenHeight; ++y) {
        if (left[y] >= right[y])
            continue;
        int first = left[y] >> 4, last = (right[y] + 15) >> 4;
        auto from = backdrop<Colours> + y * stride + first * planes;
        auto to = pixels + y * stride + first * planes;
        for (int n = last - first; n; --n, from += planes, to += planes)
            memcpy(to, from, planes * 2);
        clean(y);
    }
}

// Colour the masked pixels of one 16-pixel group over h rows.
template <int Colours>
void Surface<Colours>::fill(int group, int y, int h, uint16_t mask, unsigned colour) {
    uint16_t bits[planes];
    for (int p = 0; p < planes; ++p)
        bits[p] = colour >> p & 1 ? mask : 0;
    auto to = pixels + y * stride + group * planes;
    if (mask == 0xffff) {
        for (; h > 0; --h, to += stride)
            memcpy(to, bits, sizeof bits);
        return;
    }
    const uint16_t keep = ~mask;
    for (; h > 0; --h, to += stride)
        for (int p = 0; p < planes; ++p)
            to[p] = (to[p] & keep) | bits[p];
}

template <int Colours> void Surface<Colours>::box(int x, int y, int w, int h, Ink ink) {
    int a = most(x, 0), b = least(x + w, width);
    int top = most(y, 0), bottom = least(y + h, screenHeight);
    if (a >= b || top >= bottom)
        return;
    for (int j = top; j < bottom; ++j)
        touch(j, a, b);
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
            for (int j = top; j < top + size; ++j)
                touch(j, x, x + glyphWidth);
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
    for (int row = top + hud; row < bottom + hud; ++row)
        touch(row, a, b);
    // A shifted sprite can straddle two groups, either of which may be off screen.
    const int shift = x & 15, group = x >> 4;
    const bool near = group >= 0, far = shift + frame.w > 16 && group + 1 < groups;
    auto from = frame.rows + (top - y) * (planes + 1);
    auto to = pixels + (top + hud) * stride + group * planes;
    for (int n = bottom - top; n; --n, to += stride) {
        const uint32_t keep = ~((uint32_t(*from++) << 16) >> shift);
        if (near && far) {
            for (int p = 0; p < planes; ++p) {
                uint32_t bits = (uint32_t(*from++) << 16) >> shift;
                to[p + planes] = (to[p + planes] & keep) | bits;
                to[p] = (to[p] & (keep >> 16)) | (bits >> 16);
            }
        } else if (near) {
            for (int p = 0; p < planes; ++p)
                to[p] = (to[p] & (keep >> 16)) | (*from++ >> shift);
        } else {
            for (int p = 0; p < planes; ++p) {
                uint32_t bits = (uint32_t(*from++) << 16) >> shift;
                to[p + planes] = (to[p + planes] & keep) | bits;
            }
        }
    }
}
} // namespace cow
