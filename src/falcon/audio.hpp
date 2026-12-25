#pragma once
#include "audio/mixer.hpp"
#include <mint/osbind.h>
#include <mint/falcon.h>

namespace cow {
class FalconAudio {
    // Keep about 67 ms ahead of the DMA reader, including time spent drawing.
    static constexpr int capacity = 4096, ahead = 1664;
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
        fill(ahead);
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
    void play(unsigned cues) {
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
        if (queued > ahead) {
            // Underrun. Resume just beyond the current DMA position.
            write = (read + 64) % capacity;
            queued = 64;
        }
        fill(ahead - queued);
    }
};
} // namespace cow
