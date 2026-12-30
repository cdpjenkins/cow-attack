#pragma once
#include "audio/mixer.hpp"
#include <mint/osbind.h>
#include <string.h>

namespace cow {
// 8-bit mono DMA sound. The STE's XBIOS has no sound calls, so use the chip.
class SteAudio {
    // Keep up to 123 ms ahead of the DMA reader, as busy frames take that long.
    // Panels and new fields take longer still, but a delay does not matter there.
    static constexpr int capacity = 8192, ahead = 1536, farAhead = 3584;
    int8_t *buffer = nullptr;
    int write = 0;
    SteMixer mixer;

    enum Register { Control = 0x01, Start = 0x03, Counter = 0x09, End = 0x0f, Mode = 0x21 };
    static volatile uint8_t &reg(int offset) {
        return *reinterpret_cast<volatile uint8_t *>(0xffff8900 + offset);
    }
    static void setAddress(int offset, uint32_t address) {
        reg(offset) = address >> 16;
        reg(offset + 2) = address >> 8;
        reg(offset + 4) = address;
    }
    // Supexec passes no arguments.
    static inline uint32_t base;
    static long start() {
        reg(Control) = 0;
        setAddress(Start, base);
        setAddress(End, base + capacity);
        reg(Mode) = 0x81;  // Mono, 12,517 Hz
        reg(Control) = 3; // Play and repeat
        return 0;
    }
    static long stop() {
        reg(Control) = 0;
        return 0;
    }
    static long position() {
        // Read again if the counter carried between its bytes.
        for (;;) {
            uint8_t high = reg(Counter), middle = reg(Counter + 2), low = reg(Counter + 4);
            if (middle == reg(Counter + 2) && high == reg(Counter))
                return long(high) << 16 | long(middle) << 8 | low;
        }
    }

    void fill(int frames) {
        while (frames > 0) {
            int n = frames < capacity - write ? frames : capacity - write;
            mixer.render(buffer + write, n);
            write = (write + n) % capacity;
            frames -= n;
        }
    }

  public:
    using Mixer = SteMixer;
    // Rules, sound and drawing together can outlast what is queued.
    static constexpr bool refillAfterDrawing = true;

    explicit SteAudio(unsigned cues) {
        long address = stRam(capacity);
        if (address <= 0)
            return;
        buffer = reinterpret_cast<int8_t *>(address);
        base = address;
        memset(buffer, 0, capacity);
        mixer.trigger(cues);
        fill(farAhead);
        Supexec(start);
    }
    ~SteAudio() {
        if (buffer) {
            Supexec(stop);
            Mfree(buffer);
        }
    }
    void play(unsigned cues, bool prompt = true) {
        if (!buffer)
            return;
        mixer.trigger(cues);
        uint32_t read = Supexec(position) - base;
        if (read >= capacity)
            read = 0; // Just about to repeat
        int queued = (write - int(read) + capacity) % capacity;
        if (queued > farAhead) {
            // Underrun. Resume just beyond the current DMA position.
            write = (read + 64) % capacity;
            queued = 64;
        }
        fill((prompt ? ahead : farAhead) - queued);
    }
};
} // namespace cow
