#pragma once
#include "audio/mixer.hpp"
#include <mint/osbind.h>
#include <mint/falcon.h>

namespace cow {
class FalconAudio {
    // Keep about 67 ms ahead of the DMA reader, including time spent drawing.
    // Panels and new fields take longer, but a delay does not matter there.
    static constexpr int capacity = 8192, ahead = 1664, farAhead = 3584;
    int16_t *buffer = nullptr;
    int write = 0;
    cow::Mixer mixer;

    void fill(int frames) {
        while (frames > 0) {
            int n = frames < capacity - write ? frames : capacity - write;
            mixer.render(buffer + 2 * write, n, true);
            write = (write + n) % capacity;
            frames -= n;
        }
    }

  public:
    using Mixer = cow::Mixer;
    static constexpr bool refillAfterDrawing = false;

    explicit FalconAudio(unsigned cues) {
        if (Locksnd() != 1)
            return;
        long address = Mxalloc(capacity * 4, 0);
        if (address <= 0) {
            Unlocksnd();
            return;
        }
        buffer = reinterpret_cast<int16_t *>(address);
        mixer.trigger(cues);
        fill(farAhead);
        Sndstatus(SND_RESET);
        Setmode(MODE_STEREO16);
        Devconnect(DMAPLAY, DAC, CLK25M, CLK25K, 1);
        Soundcmd(ADDERIN, MATIN);
        Setbuffer(SR_PLAY, buffer, buffer + capacity * 2);
        Buffoper(SB_PLA_ENA | SB_PLA_RPT);
    }
    ~FalconAudio() {
        if (buffer) {
            Buffoper(0);
            Sndstatus(SND_RESET);
            Unlocksnd();
            Mfree(buffer);
        }
    }
    void play(unsigned cues, bool prompt = true) {
        if (!buffer)
            return;
        mixer.trigger(cues);
        SndBufPtr cursor{};
        if (Buffptr(&cursor) < 0)
            return;
        uintptr_t offset = uintptr_t(cursor.play) - uintptr_t(buffer);
        if (offset >= capacity * 4)
            return;
        int read = offset / 4;
        int queued = (write - read + capacity) % capacity;
        if (queued > farAhead) {
            // Underrun. Resume just beyond the current DMA position.
            write = (read + 64) % capacity;
            queued = 64;
        }
        fill((prompt ? ahead : farAhead) - queued);
    }
};
} // namespace cow
