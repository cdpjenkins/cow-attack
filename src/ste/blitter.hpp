#pragma once
#include <mint/osbind.h>
#include <stddef.h>
#include <stdint.h>

// The STE's blitter copies and combines blocks of memory faster than its CPU can.
namespace cow {
// The hardware registers can only be reached in supervisor mode. Hold one of
// these while drawing, and make no other use of the operating system meanwhile.
class Supervisor {
    long stack;

  public:
    Supervisor() : stack(Super(0L)) {}
    Supervisor(const Supervisor &) = delete;
    ~Supervisor() { SuperToUser(stack); }
};

struct Blitter {
    uint16_t halftone[16];
    int16_t sourceStep, sourceNext; // Bytes to the next word, and to the next row
    const uint16_t *source;
    uint16_t firstMask, middleMask, lastMask; // Which bits to change
    int16_t targetStep, targetNext;
    uint16_t *target;
    uint16_t across, down; // Words and rows
    uint16_t operation;    // How to combine source and target
    uint16_t control;      // Writing this starts the blitter.
};
static_assert(sizeof(Blitter) == 0x3e);
inline volatile Blitter &blitter() { return *reinterpret_cast<volatile Blitter *>(0xffff8a00); }

// Use the source rather than the halftone pattern, and replace the target with it.
constexpr uint16_t blitCopy = 0x203;
// Go, and keep the CPU off the bus until the block is finished. The longest takes
// about half a millisecond, less than the time between two bytes from the keyboard.
constexpr uint16_t blitStart = 0xc000;
// Shifted artwork needs the word before the first one drawn, if there is one. The
// last word drawn may hold only what was left of the word before it.
constexpr uint16_t blitExtraRead = 0x80, blitSkipLastRead = 0x40;

// For blocks of whole words with the same layout as the screen.
class BlockCopier {
    volatile Blitter &chip = blitter();
    int bytesPerRow;

  public:
    explicit BlockCopier(int rowBytes) : bytesPerRow(rowBytes) {
        chip.sourceStep = 2;
        chip.targetStep = 2;
        chip.firstMask = 0xffff;
        chip.middleMask = 0xffff;
        chip.lastMask = 0xffff;
        chip.operation = blitCopy;
    }
    void copy(const uint16_t *from, uint16_t *to, int words, int rows) {
        const int next = bytesPerRow - 2 * (words - 1);
        chip.sourceNext = next;
        chip.targetNext = next;
        chip.across = words;
        chip.down = rows;
        chip.source = from;
        chip.target = to;
        chip.control = blitStart;
    }
};

// Draw a sprite up to 32 pixels wide and high, one row at a time. The end masks
// hold its shape, so a single blit copies the visible pixels of a row in every
// plane. The blitter steps through the words and planes, and the CPU through the
// rows.
//
// The artwork has two words in each row if it is wide, or else one. It covers one
// more of the screen if the shift, of up to 15 pixels, pushes some of it out.
template <int Planes> void setUpRows(const uint16_t *art, int across, uint16_t setting) {
    auto &chip = blitter();
    chip.operation = blitCopy;
    chip.targetStep = 2 * Planes;
    chip.across = across;
    chip.targetNext = 2 + 2 * Planes - 2 * Planes * across;
    chip.source = art;
    chip.control = setting;
}

// This runs for every row of every sprite, and compiled C++ is far slower. Jump
// into a list of 32 copies of the code for one row, to run just enough of them.
// Each blit moves the source on to the next row. SET_MASKS may use d0 and d7, and has
//   d4 the shift             a1 the next mask    a2 the first and middle end masks
//   d5 sixteen minus that                        a4 the last end mask
#define PAINT_ROWS(ROW_BYTES, SET_MASKS)                                                           \
    asm volatile("move.l %%a6,-(%%sp)\n\t"                                                         \
                 "mulu.w #" #ROW_BYTES ",%%d0\n\t"                                                 \
                 "lea 2f(%%pc),%%a6\n\t"                                                           \
                 "sub.l %%d0,%%a6\n\t"                                                             \
                 "move.l %[go],%%d1\n\t"                                                           \
                 "moveq %[planes],%%d2\n\t"                                                        \
                 "move.l %[next],%%d3\n\t"                                                         \
                 "moveq #16,%%d5\n\t"                                                              \
                 "sub.w %%d4,%%d5\n\t"                                                             \
                 "lea 0xffff8a38.w,%%a0\n\t" /* down */                                            \
                 "lea 0xffff8a28.w,%%a2\n\t" /* firstMask */                                       \
                 "lea 0xffff8a32.w,%%a3\n\t" /* target */                                          \
                 "lea 0xffff8a2c.w,%%a4\n\t" /* lastMask */                                        \
                 "lea 0xffff8a3c.w,%%a5\n\t" /* control */                                         \
                 "jmp (%%a6)\n"                                                                    \
                 "1:\n\t"                                                                          \
                 ".rept 32\n\t"                                                                    \
                 "move.w %%d2,(%%a0)\n\t" SET_MASKS "move.l %%d6,(%%a3)\n\t"                       \
                 "move.b %%d1,(%%a5)\n\t"                                                          \
                 "add.l %%d3,%%d6\n\t"                                                             \
                 ".endr\n"                                                                         \
                 "2:\n\t"                                                                          \
                 ".if 2b-1b-32*" #ROW_BYTES "\n\t"                                                 \
                 ".error \"The size of a row is wrong\"\n\t"                                       \
                 ".endif\n\t"                                                                      \
                 "move.l (%%sp)+,%%a6"                                                             \
                 : "+d"(count), "+d"(to), "+a"(mask)                                               \
                 : "d"(right), [go] "i"(blitStart >> 8), [planes] "i"(Planes),                     \
                   [next] "i"(2 * RowWords)                                                        \
                 : "d1", "d2", "d3", "d5", "d7", "a0", "a2", "a3", "a4", "a5", "cc", "memory")
template <int Planes, int RowWords>
[[gnu::always_inline]] inline void paintSprite(const uint16_t *masks, const uint16_t *art,
                                               uint16_t *target, int rows, bool wide,
                                               uint16_t covered, uint16_t shift) {
    setUpRows<Planes>(art, covered, shift | (covered > 1 + wide ? blitSkipLastRead : 0));
    blitter().sourceNext = 2;
    register uint32_t count asm("d0") = rows;
    register uint32_t right asm("d4") = shift;
    register uint16_t *to asm("d6") = target;
    register const uint16_t *mask asm("a1") = masks;
    if (wide) {
        if (covered == 3)
            PAINT_ROWS(20, "move.l (%%a1)+,%%d0\n\t"
                           "move.w %%d0,%%d7\n\t"
                           "lsr.l %%d4,%%d0\n\t"
                           "move.l %%d0,(%%a2)\n\t"
                           "lsl.w %%d5,%%d7\n\t"
                           "move.w %%d7,(%%a4)\n\t");
        else
            PAINT_ROWS(18, "move.l (%%a1)+,%%d0\n\t"
                           "lsr.l %%d4,%%d0\n\t"
                           "move.w %%d0,(%%a4)\n\t"
                           "swap %%d0\n\t"
                           "move.w %%d0,(%%a2)\n\t");
    } else if (shift <= 8) {
        // Rotating a single word leaves the two end masks in either half. Go
        // whichever way is shorter.
        PAINT_ROWS(20, "moveq #0,%%d0\n\t"
                       "move.w (%%a1)+,%%d0\n\t"
                       "ror.l %%d4,%%d0\n\t"
                       "move.w %%d0,(%%a2)\n\t"
                       "swap %%d0\n\t"
                       "move.w %%d0,(%%a4)\n\t");
    } else {
        PAINT_ROWS(20, "moveq #0,%%d0\n\t"
                       "move.w (%%a1)+,%%d0\n\t"
                       "rol.l %%d5,%%d0\n\t"
                       "move.w %%d0,(%%a4)\n\t"
                       "swap %%d0\n\t"
                       "move.w %%d0,(%%a2)\n\t");
    }
}
#undef PAINT_ROWS

// The same, but only from the first to the last of the words it covers. The rest
// are off the screen. The target is the first word to draw.
template <int Planes, int RowWords>
void paintPart(const uint16_t *masks, const uint16_t *art, uint16_t *target, int rows, bool wide,
               int shift, int first, int last) {
    auto &chip = blitter();
    const int across = last - first + 1, start = first ? first - 1 : 0;
    const bool skip = last == 1 + wide && across > 1;
    const uint16_t setting = shift | (first ? blitExtraRead : 0) | (skip ? blitSkipLastRead : 0);
    setUpRows<Planes>(art + start, across, setting);
    // From the last word read in one plane to the first in the next
    chip.sourceNext = 2 * (1 + wide - (last - skip - start));
    for (; rows; --rows) {
        uint32_t mask = uint32_t(*masks++) << 16;
        if (wide)
            mask |= *masks++;
        const uint16_t words[] = {uint16_t(mask >> shift >> 16), uint16_t(mask >> shift),
                                  uint16_t(mask << (16 - shift))};
        chip.firstMask = words[first];
        if (across == 3)
            chip.middleMask = words[1];
        chip.lastMask = words[last];
        chip.target = target;
        chip.down = Planes;
        chip.control = blitStart | setting;
        target += RowWords;
    }
}
static_assert(offsetof(Blitter, firstMask) == 0x28 && offsetof(Blitter, lastMask) == 0x2c &&
              offsetof(Blitter, target) == 0x32 && offsetof(Blitter, down) == 0x38 &&
              offsetof(Blitter, control) == 0x3c);
} // namespace cow
