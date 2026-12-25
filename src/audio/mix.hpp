#pragma once
// Included after the clips, which have the same names in every format.
#include "mixer.hpp"
#include <bit>
#include <string.h>

namespace cow {
// Add up to four 8-bit voices to whatever is in the first. A 68000 has a flag for
// a sum that did not fit, which is quicker than comparing it with both limits.
template <int Count> void blend(int8_t *out, const int8_t *const *inputs, int frames) {
    const int8_t *a = inputs[0], *b = inputs[1];
    [[maybe_unused]] const int8_t *c = Count > 2 ? inputs[2] : nullptr;
    [[maybe_unused]] const int8_t *d = Count > 3 ? inputs[3] : nullptr;
    auto add = [](int8_t sum, int8_t next) {
        int8_t result;
        if (__builtin_expect(__builtin_add_overflow(sum, next, &result), 0))
            result = next < 0 ? -128 : 127;
        return result;
    };
    for (; frames; --frames) {
        int8_t sum = add(*a++, *b++);
        if constexpr (Count > 2)
            sum = add(sum, *c++);
        if constexpr (Count > 3)
            sum = add(sum, *d++);
        *out++ = sum;
    }
}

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
        if constexpr (sizeof(Sample) == 1) {
            // Mix up to four voices, then add three more at a time to the result.
            if (active == 1)
                memcpy(out, inputs[0], count);
            for (int first = 0; first + 1 < active; first += 3) {
                if (first)
                    inputs[first] = out;
                const int voices = active - first;
                (voices == 2   ? blend<2>
                 : voices == 3 ? blend<3>
                               : blend<4>)(out, inputs + first, count);
            }
            out += count;
            continue;
        }
        const auto end = inputs + active;
        for (int i = 0; i < count; ++i) {
            int value = 0;
            auto input = inputs;
            do
                value += (*input++)[i];
            while (input != end);
            Sample sample = value;
            if (sample != value)
                sample = value < 0 ? -32768 : 32767;
            *out++ = sample;
            if (stereo)
                *out++ = sample;
        }
    }
}
} // namespace cow
