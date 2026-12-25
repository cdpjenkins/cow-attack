#pragma once
// Included after the clips, which have the same names in every format.
#include "mixer.hpp"
#include <bit>
#include <string.h>
#include <type_traits>

namespace cow {
template <typename T> void BasicMixer<T>::trigger(unsigned cues) {
    if (!cues)
        return;
    // Death interrupts grazing and combat. A new run cuts off the game-over moo.
    if (cues & (DeathCry | GameOver | Moo))
        for (auto &voice : voices)
            voice = {};

    auto start = [&](Sound cue, const auto &clip) {
        if (cues & cue)
            voices[std::countr_zero(unsigned(cue))] = {clip, sizeof clip / sizeof *clip};
    };
    start(Moo, moo);
    start(Rescue, rescue);
    start(Bark, bark);
    start(Hiss, hiss);
    start(Plasma, plasma);
    start(Explosion, explosion);
    start(Chewing, chewing);
    start(DeathCry, death);
    start(GameOver, gameover);
    start(Bleat, bleat);
    start(Hooves, hooves);
    start(Snap, snap);
    start(ExtraLife, life);
    start(Perfect, perfect);
    start(LaserPulse, laser);
    start(Wound, wound);
    start(Slurp, slurp);
    start(Bang, bang);
    start(Grow, grow);
    start(Shrink, shrink);
    start(Rattle, rattle);
    start(Fizz, fizz);
    start(Clank, clank);
    start(Groan, groan);
    start(Squelch, squelch);
    start(Earth, earth);
    start(Crack, crack);
    start(Chime, chime);
}

template <typename T> void BasicMixer<T>::render(T *out, int frames, bool stereo) {
    // Word arithmetic is much quicker on a 68000.
    using Sum = std::conditional_t<sizeof(Sample) == 1, int16_t, int>;
    constexpr int low = sizeof(Sample) == 1 ? -128 : -32768, high = -1 - low;
    // Mix only active voices. Recheck the set when the shortest clip ends.
    while (frames > 0) {
        const Sample *inputs[sizeof voices / sizeof *voices];
        int active = 0, count = frames;
        for (auto &v : voices) {
            if (!v.remaining)
                continue;
            inputs[active++] = v.next;
            if (v.remaining < count)
                count = v.remaining;
        }
        if (!active) {
            memset(out, 0, frames * sizeof(Sample) * (stereo ? 2 : 1));
            return;
        }
        for (auto &v : voices)
            if (v.remaining) {
                v.next += count;
                v.remaining -= count;
            }
        frames -= count;
        // Leave this out of the 16-bit mixer, where it slows the main loop down.
        if constexpr (sizeof(Sample) == 1)
            if (active == 1 && !stereo) {
                memcpy(out, inputs[0], count);
                out += count;
                continue;
            }
        const auto end = inputs + active;
        for (int i = 0; i < count; ++i) {
            Sum value = 0;
            auto input = inputs;
            do
                value += (*input++)[i];
            while (input != end);
            Sample sample = value;
            if (sample != value)
                sample = value < 0 ? low : high;
            *out++ = sample;
            if (stereo)
                *out++ = sample;
        }
    }
}
} // namespace cow
