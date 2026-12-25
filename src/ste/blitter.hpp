#pragma once
#include <mint/osbind.h>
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

// Use the source rather than the halftone pattern, then a logic operation.
constexpr uint16_t blitCopy = 0x203, blitClear = 0x204, blitOr = 0x207;
// Go, and keep the CPU off the bus until the block is finished. The longest takes
// about half a millisecond, less than the time between two bytes from the keyboard.
constexpr uint16_t blitStart = 0xc000;
// A row of the target has one word more than the source, so do not read past it.
constexpr uint16_t blitSkipLastRead = 0x40;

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

// Draw strips of artwork, 16 pixels wide, shifted right by up to 15 pixels. For
// each plane, cut a hole in the shape of the mask, then fill it in.
template <int Planes> class StripPainter {
    volatile Blitter &chip = blitter();
    int bytesPerRow, shift;

  public:
    StripPainter(int rowBytes, int pixels) : bytesPerRow(rowBytes), shift(pixels) {
        chip.sourceStep = 2 * (Planes + 1);
        chip.sourceNext = 2 * (Planes + 1);
        chip.targetStep = 2 * Planes;
        chip.firstMask = 0xffff >> shift;
        chip.lastMask = 0xffff << (16 - shift);
    }
    void paint(const uint16_t *strip, uint16_t *to, int pixels, int rows) {
        const bool straddles = shift + pixels > 16;
        chip.across = straddles ? 2 : 1;
        chip.targetNext = straddles ? bytesPerRow - 2 * Planes : bytesPerRow;
        const uint16_t start = blitStart | shift | (straddles ? blitSkipLastRead : 0);
        chip.operation = blitClear;
#pragma GCC unroll 8
        for (int p = 0; p < Planes; ++p)
            pass(strip, to + p, rows, start);
        chip.operation = blitOr;
#pragma GCC unroll 8
        for (int p = 0; p < Planes; ++p)
            pass(strip + 1 + p, to + p, rows, start);
    }

  private:
    void pass(const uint16_t *from, uint16_t *to, int rows, uint16_t start) {
        chip.source = from;
        chip.target = to;
        chip.down = rows;
        chip.control = start;
    }
};
} // namespace cow
