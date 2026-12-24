#pragma once
#include <stdint.h>

namespace cow {
enum Sound : unsigned {
    Moo = 1, Rescue = 2, Bark = 4, Hiss = 8, Plasma = 16, Explosion = 32, Chewing = 64,
    DeathCry = 128, GameOver = 256, Bleat = 512, Hooves = 1024, Snap = 2048,
    ExtraLife = 4096, Perfect = 8192, LaserPulse = 16384, Wound = 32768, Slurp = 65536, Bang = 131072,
    Grow = 262144, Shrink = 524288, Rattle = 1048576, Fizz = 2097152, Clank = 4194304,
    Groan = 8388608, Squelch = 16777216, Earth = 33554432,
    Crack = 67108864, Chime = 134217728
};
constexpr int sampleRate = 24585;

class Mixer {
    struct Voice {
        const int16_t *next{};
        int remaining{};
    };
    Voice voices[28]{};

  public:
    void trigger(unsigned cues);
    void render(int16_t *out, int frames, bool stereo = false);
};
} // namespace cow
