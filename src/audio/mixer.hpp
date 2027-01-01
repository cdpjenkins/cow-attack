#pragma once
#include <stdint.h>

namespace cow {
// The sounds that start in one tick, with a bit for each
using Cues = uint64_t;
enum Sound : Cues {
    Moo = 1, Rescue = 2, Bark = 4, Hiss = 8, Plasma = 16, Explosion = 32, Chewing = 64,
    DeathCry = 128, GameOver = 256, Bleat = 512, Hooves = 1024, Snap = 2048,
    ExtraLife = 4096, Perfect = 8192, LaserPulse = 16384, Wound = 32768, Slurp = 65536, Bang = 131072,
    Grow = 262144, Shrink = 524288, Rattle = 1048576, Fizz = 2097152, Clank = 4194304,
    Groan = 8388608, Squelch = 16777216, Earth = 33554432,
    Crack = 67108864, Chime = 134217728, Squeak = 268435456, Squeal = 536870912,
    Compute = 1073741824, Splat = 2147483648, Yowl = 4294967296,
    Pop = 8589934592, Zap = 17179869184, Warble = 34359738368, HighWarble = 68719476736,
    Sizzle = 137438953472
};
constexpr int soundCount = 38;
// The STE plays 8-bit samples at about half the Falcon's rate.
constexpr int sampleRate = 24585, steSampleRate = 12517;

template <typename T> class BasicMixer {
    struct Voice {
        const T *next{};
        int remaining{};
    };
    Voice voices[soundCount]{};

  public:
    using Sample = T;
    static constexpr int rate = sizeof(Sample) == 1 ? steSampleRate : sampleRate;
    void trigger(Cues cues);
    void render(Sample *out, int frames, bool stereo = false);
};
using Mixer = BasicMixer<int16_t>;
using SteMixer = BasicMixer<int8_t>;
} // namespace cow
