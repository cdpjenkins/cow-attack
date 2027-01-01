#pragma once
// Bitplane drawing for the 16- and 256-colour screens.
#include "render.hpp"
#ifdef COW_STE
#include "ste/blitter.hpp"
#endif

namespace cow {
// Two neighbouring planes are handled as one Pair.
inline const Pair *pairs(const uint16_t *words) { return reinterpret_cast<const Pair *>(words); }
inline Pair *pairs(uint16_t *words) { return reinterpret_cast<Pair *>(words); }
inline uint32_t both(uint16_t mask) { return uint32_t(mask) << 16 | mask; }

template <int Colours> uint16_t Surface<Colours>::backdrop[words];

template <int Colours> const uint32_t *Surface<Colours>::palette() {
    return Art<Colours>::palette;
}

template <int Colours> void Surface<Colours>::init(uint16_t *buffer) {
    pixels = buffer;
    for (auto &row : dirty)
        row = (1u << groups) - 1;
#ifdef COW_STE
    firstDirty = 0;
    lastDirty = screenHeight;
    blockCount = 0;
#endif
}

// Mark the groups holding pixels from <= x < to.
template <int Colours> void Surface<Colours>::touch(int from, int to, int top, int bottom) {
#ifdef COW_STE
    // The blitter is quicker for anything big. The status bar needs its own marks.
    if (bottom - top >= 8 && top >= hud && blockCount < maxBlocks) {
        const int first = from >> 4;
        blocks[blockCount++] = {uint16_t(times(top, stride) + first * planes),
                                uint8_t((((to - 1) >> 4) - first + 1) * planes),
                                uint8_t(bottom - top)};
        return;
    }
#endif
    const uint32_t mask = (2u << ((to - 1) >> 4)) - (1u << (from >> 4));
#ifdef COW_STE
    firstDirty = least(firstDirty, top);
    lastDirty = most(lastDirty, bottom);
#endif
    for (int y = top; y < bottom; ++y)
        dirty[y] |= mask;
}

template <int Colours> void Surface<Colours>::restore() {
#ifdef COW_STE
    BlockCopier copier(2 * stride);
    for (const Block *block = blocks, *end = blocks + blockCount; block != end; ++block)
        copier.copy(backdrop + block->offset, pixels + block->offset,
                    block->words, block->rows);
    blockCount = 0;
    const int first = firstDirty, last = lastDirty;
    firstDirty = screenHeight;
    lastDirty = 0;
#else
    constexpr int first = 0, last = screenHeight;
#endif
    for (int y = first; y < last; ++y) {
        uint32_t mask = dirty[y];
        if (!mask)
            continue;
        dirty[y] = 0;
        auto from = pairs(backdrop + y * stride);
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
    if (!keep) {
        // Nothing of what is there will show, so there is no need to read it.
        for (; h > 0; --h, row += stride) {
            auto to = pairs(row);
            for (int i = 0; i < planes / 2; ++i)
                to[i] = pairs(bits)[i];
        }
        return;
    }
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

// Text must lie entirely on the screen.
template <int Colours>
void Surface<Colours>::text(int x, int y, const char *str, Ink ink, int size) {
    const unsigned colour = Art<Colours>::inks[int(ink)];
    const int glyphWidth = 3 * size;
    uint32_t wide[8] = {}; // Three glyph bits, scaled and left-aligned
    for (uint32_t bits = 0; bits < 8; ++bits) {
        if (size == 1) {
            wide[bits] = bits << 29;
            continue;
        }
        for (int i = 0; i < glyphWidth; ++i)
            if (bits & (4 >> (i / size)))
                wide[bits] |= 0x80000000u >> i;
    }
    // Gather each row of the whole text first, as several letters share a group.
    uint16_t line[5][groups + 1];
    const int start = x, first = x >> 4;
    int end = x;
    for (const char *c = str; *c; ++c)
        end += size * 4;
    if (end == start)
        return;
    const int last = (end - size - 1) >> 4;
    for (auto &row : line)
        for (int group = first; group <= last + 1; ++group)
            row[group] = 0;
    for (; *str; ++str, x += size * 4) {
        int bits = glyph(*str);
        uint16_t *row = line[4] + (x >> 4);
        for (; bits; bits >>= 3, row -= groups + 1) {
            const uint32_t mask = wide[bits & 7] >> (x & 15);
            row[0] |= mask >> 16;
            row[1] |= mask;
        }
    }
    touch(start, end - size, y, y + 5 * size);
    for (int row = 0; row < 5; ++row, y += size)
        for (int group = first; group <= last; ++group)
            if (const uint16_t mask = line[row][group])
                fill(group, y, size, mask, colour);
}

// Box and text take a 68000 about ten times as long for a single digit.
template <int Colours>
void Surface<Colours>::figure(int x, int y, int digit, Ink ink) {
    const unsigned on = Art<Colours>::inks[int(ink)], off = Art<Colours>::inks[int(Ink::Panel)];
    uint16_t lit[planes], unlit[planes];
    for (int p = 0; p < planes; ++p) {
        lit[p] = on >> p & 1 ? 0xffff : 0;
        unlit[p] = off >> p & 1 ? 0xffff : 0;
    }
    const int shift = x & 15;
    const uint32_t cell = 0xe0000000u >> shift; // It may straddle two groups.
    const uint32_t here = both(cell >> 16), beyond = both(cell);
    const unsigned bits = glyph('0' + digit);
    auto row = pixels + y * stride + (x >> 4) * planes;
    for (int down = 12; down >= 0; down -= 3, row += stride) {
        const uint32_t shape = uint32_t(bits >> down & 7) << 29 >> shift;
        const auto paint = [&](Pair *to, uint32_t mask, uint32_t draw) {
            for (int i = 0; i < planes / 2; ++i)
                to[i] = (to[i] & ~mask) | (pairs(lit)[i] & draw) | (pairs(unlit)[i] & (mask ^ draw));
        };
        paint(pairs(row), here, both(shape >> 16));
        if (beyond)
            paint(pairs(row + planes), beyond, both(shape));
    }
}

// Calling box for every pixel would take a 68000 most of a frame.
template <int Colours>
void Surface<Colours>::beam(Line line, Ink core, Ink halo, bool glowing) {
    if (!line.inside())
        return;
    struct Paint {
        uint16_t bits[planes];
        Paint(Ink ink) {
            for (int p = 0; p < planes; ++p)
                bits[p] = Art<Colours>::inks[int(ink)] >> p & 1 ? 0xffff : 0;
        }
        void operator()(uint16_t *group, uint16_t mask) const {
            const uint32_t draw = both(mask);
            auto to = pairs(group);
            for (int i = 0; i < planes / 2; ++i)
                to[i] = (to[i] & ~draw) | (pairs(bits)[i] & draw);
        }
    };
    const Paint middle(core), edge(halo);
    const bool flat = line.flat();
    const int down = line.sy * stride;
    const int start = line.y + hud;
    uint16_t *row = pixels + times(start, stride);
    uint32_t *marks = dirty + start;
    bool more;
    do {
        const int16_t x = line.x, y = line.y;
        const bool glow = glowing && line.roomy();
        const int16_t group = x >> 4;
        uint16_t *const here = row + group * planes;
        uint16_t mask = 0x8000 >> (x & 15);
        uint32_t mark = 1u << group;
        if (flat) {
            // Draw neighbours in the same row and group together.
            while ((more = line.step()) && line.y == y && line.x >> 4 == group &&
                   (glowing && line.roomy()) == glow)
                mask |= 0x8000 >> (line.x & 15);
            if (glow) {
                edge(here - stride, mask);
                edge(here + stride, mask);
                marks[-1] |= mark;
                marks[1] |= mark;
            }
        } else {
            if (glow) {
                // A pixel on each side, either of which may be in the next group
                uint16_t sides = mask << 1 | mask >> 1;
                if (mask & 0x8000) {
                    edge(here - planes, 1);
                    mark |= mark >> 1;
                } else if (mask & 1) {
                    edge(here + planes, 0x8000);
                    mark |= mark << 1;
                }
                edge(here, sides);
            }
            more = line.step();
        }
        middle(here, mask);
        *marks |= mark;
        if (line.y != y) {
            row += down;
            marks += line.sy;
        }
    } while (more);
#ifdef COW_STE
    // Include the glow. The line may have stopped just off the field.
    const int end = marks - dirty;
    firstDirty = least(firstDirty, most(least(start, end) - 1, 0));
    lastDirty = most(lastDirty, least(most(start, end) + 2, screenHeight));
#endif
}

#ifdef COW_STE
template <int Colours>
void Surface<Colours>::sprite(const Frame<Colours> &frame, Point pos) {
    const int x = pos.x - frame.originX, y = pos.y - frame.originY;
    const uint16_t w = frame.w, h = frame.h;
    if (unsigned(x) > unsigned(width - w) || unsigned(y) > unsigned(height - h) ||
        blockCount == maxBlocks) {
        spritePart(frame, x, y);
        return;
    }
    const uint16_t shift = x & 15, covered = uint16_t(shift + w + 15) >> 4;
    const uint16_t offset = times(y + hud, stride) + (uint16_t(x) >> 4) * planes;
    blocks[blockCount++] = {offset, uint8_t(covered * planes), uint8_t(h)};
    const bool wide = w > 16;
    const uint16_t *masks = frame.rows, *art = masks + h;
    if (wide)
        art += h;
    paintSprite<planes, stride>(masks, art, pixels + offset, h, wide, covered, shift);
}
// Paint one group of one row, and step to the next of each.
[[gnu::always_inline]] inline void paintGroup(Pair *&to, const Pair *&from) {
    uint32_t keep, seen;
    asm volatile("move.l (%[from])+,%[keep]\n\t"
                 "move.l (%[to]),%[seen]\n\t"
                 "and.l %[keep],%[seen]\n\t"
                 "or.l (%[from])+,%[seen]\n\t"
                 "move.l %[seen],(%[to])+\n\t"
                 "and.l (%[to]),%[keep]\n\t"
                 "or.l (%[from])+,%[keep]\n\t"
                 "move.l %[keep],(%[to])+"
                 : [to] "+a"(to), [from] "+a"(from), [keep] "=&d"(keep), [seen] "=&d"(seen)
                 :
                 : "cc", "memory");
}
// The copies are made when they are first needed, as they would make the program bigger.
template <int Colours>
auto Surface<Colours>::shifted(const Frame<Colours> &frame) -> const Shifted & {
    static Shifted kept[4];
    static int oldest;
    for (const Shifted &copy : kept)
        if (copy.source == frame.rows)
            return copy;
    Shifted &copy = kept[oldest];
    oldest = (oldest + 1) % 4;
    copy.source = frame.rows;
    const uint16_t *masks = frame.rows, *art = masks + frame.h;
    constexpr uint16_t blank[planes]{};
    for (int row = 0; row < Shifted::size; ++row, art += planes)
        for (int shift = 0; shift < 16; ++shift) {
            const bool drawn = row < frame.h, two = shift > Shifted::size;
            const uint16_t mask = drawn ? masks[row] : 0, *const line = drawn ? art : blank;
            Pair *to = two ? copy.wide[shift - Shifted::size - 1][row] : copy.narrow[shift][row];
            for (int group = 0; group <= two; ++group) {
                const auto part = [&](uint16_t bits) -> uint16_t {
                    return group ? bits << (16 - shift) : bits >> shift;
                };
                *to++ = ~both(part(mask));
                *to++ = uint32_t(part(line[0])) << 16 | part(line[1]);
                *to++ = uint32_t(part(line[2])) << 16 | part(line[3]);
            }
        }
    return copy;
}
template <int Colours> void Surface<Colours>::prepare(const Frame<Colours> &frame) { shifted(frame); }
// Draw one small picture in many places. The blitter takes too long to set up for each one.
template <int Colours>
void Surface<Colours>::crowd(const Frame<Colours> &frame, const Point *spots, int count) {
    static_assert(planes == 4);
    constexpr int size = Shifted::size, down = stride / 2;
    const Shifted &copy = shifted(frame);
    const int originX = frame.originX, originY = frame.originY;
    for (; count; --count, ++spots) {
        const int x = spots->x - originX, y = spots->y - originY;
        if (unsigned(x) > unsigned(width - size) || unsigned(y) > unsigned(height - size) ||
            blockCount == maxBlocks) {
            sprite(frame, *spots);
            continue;
        }
        const uint16_t shift = x & 15;
        const uint16_t offset = times(y + hud, stride) + (uint16_t(x) >> 4) * planes;
        Pair *to = pairs(pixels + offset);
        const bool two = shift > size;
        blocks[blockCount++] = {offset, uint8_t(two ? 2 * planes : planes), size};
        if (two) {
            const Pair *from = copy.wide[shift - size - 1][0];
#pragma GCC unroll 8
            for (int n = 0; n < size; ++n, to += down - planes) {
                paintGroup(to, from);
                paintGroup(to, from);
            }
        } else {
            const Pair *from = copy.narrow[shift][0];
#pragma GCC unroll 8
            for (int n = 0; n < size; ++n, to += down - planes / 2)
                paintGroup(to, from);
        }
    }
}
// Leave out what is off the field.
template <int Colours>
void Surface<Colours>::spritePart(const Frame<Colours> &frame, int x, int y) {
    const int top = most(y, 0), bottom = least(y + frame.h, height);
    const int shift = x & 15, group = x >> 4, covered = (shift + frame.w + 15) >> 4;
    const int first = most(-group, 0), last = least(covered, groups - group) - 1;
    if (first > last || top >= bottom)
        return;
    touch(most(x, 0), least(x + frame.w, width), top + hud, bottom + hud);
    const bool wide = frame.w > 16;
    const auto masks = frame.rows + ((top - y) << wide);
    const auto art = frame.rows + ((frame.h + (top - y) * planes) << wide);
    const auto target = pixels + (top + hud) * stride + (group + first) * planes;
    paintPart<planes, stride>(masks, art, target, bottom - top, wide, shift, first, last);
}
#else
template <int Colours>
void Surface<Colours>::sprite(const Frame<Colours> &frame, Point pos) {
    const int x = pos.x - frame.originX, y = pos.y - frame.originY;
    const int a = most(x, 0), b = least(x + frame.w, width);
    const int top = most(y, 0), bottom = least(y + frame.h, height);
    if (a >= b || top >= bottom)
        return;
    touch(a, b, top + hud, bottom + hud);
    // Draw each 16-pixel strip in turn. A shifted strip can straddle two groups, either of which may be off
    // screen. The mask discards bits shifted across from the paired plane.
    const int shift = x & 15;
    int group = x >> 4;
    auto strip = frame.rows + (top - y) * (planes + 1);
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
template <int Colours>
void Surface<Colours>::crowd(const Frame<Colours> &frame, const Point *spots, int count) {
    for (; count; --count)
        sprite(frame, *spots++);
}
template <int Colours> void Surface<Colours>::prepare(const Frame<Colours> &) {}
#endif
} // namespace cow
