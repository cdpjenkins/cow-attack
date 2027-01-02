#pragma once
// Included after the clips, which have the same names in every format.
#include "mixer.hpp"
#include <bit>
#include <string.h>

namespace cow {
// Add up to four 8-bit voices to whatever is in the first.
template <int Count> void blend(int8_t *out, const int8_t *const *inputs, int frames) {
    const int8_t *a = inputs[0], *b = inputs[1];
    [[maybe_unused]] const int8_t *c = Count > 2 ? inputs[2] : a;
    [[maybe_unused]] const int8_t *d = Count > 3 ? inputs[3] : a;
#if defined(__mc68000__) && !defined(__mc68020__)
    // A 68000 has a flag for a sum that did not fit. The compiler works that out
    // the long way instead, which takes three times as long. Mix four samples at a
    // time. After an overflow the sign is wrong, so it tells which limit to use.
#define COW_ADD(VOICE, NUMBER)                                                                     \
    ".if %c[count] > " #NUMBER "\n\t"                                                              \
    "add.b (%[" #VOICE "])+,%[sum]\n\t"                                                            \
    "bvs.s .Lfix" #NUMBER "_%=_\\i\n"                                                              \
    ".Lback" #NUMBER "_%=_\\i:\n\t"                                                                \
    ".endif\n\t"
#define COW_FIX(NUMBER)                                                                            \
    ".if %c[count] > " #NUMBER "\n"                                                                \
    ".Lfix" #NUMBER "_%=_\\i:\n\t"                                                                 \
    "smi %[sum]\n\t"                                                                               \
    "eor.b #0x80,%[sum]\n\t"                                                                       \
    "bra.s .Lback" #NUMBER "_%=_\\i\n\t"                                                           \
    ".endif\n\t"
    if (uint16_t fours = frames >> 2) {
        int8_t sum;
        --fours;
        asm volatile("0:\n\t"
                     ".irp i,0,1,2,3\n\t"
                     "move.b (%[a])+,%[sum]\n\t" COW_ADD(b, 1) COW_ADD(c, 2) COW_ADD(d, 3)
                     "move.b %[sum],(%[out])+\n\t"
                     ".endr\n\t"
                     "dbra %[fours],0b\n\t"
                     "bra.s 1f\n\t"
                     ".irp i,0,1,2,3\n\t" COW_FIX(1) COW_FIX(2) COW_FIX(3)
                     ".endr\n"
                     "1:"
                     : [a] "+a"(a), [b] "+a"(b), [c] "+a"(c), [d] "+a"(d), [out] "+a"(out),
                       [fours] "+d"(fours), [sum] "=&d"(sum)
                     : [count] "i"(Count)
                     : "cc", "memory");
    }
#undef COW_ADD
#undef COW_FIX
    frames &= 3;
#endif
    auto add = [](int8_t sum, int8_t next) {
        const int total = sum + next;
        return int8_t(total < -128 ? -128 : total > 127 ? 127 : total);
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

template <typename T> void BasicMixer<T>::trigger(Cues cues) {
    if (!cues)
        return;
    // Death interrupts grazing and combat. A new run cuts off the game-over moo.
    if (cues & (DeathCry | GameOver | Moo))
        for (auto &voice : voices)
            voice = {};

    // Each cue is a constant, so only one half of the 64 bits needs testing. Unless this is
    // inlined, a 68000 does all the arithmetic the long way.
    const uint32_t low = cues, high = cues >> 32;
    auto start = [&](Sound cue, const auto &clip) __attribute__((always_inline)) {
        if (uint32_t(cue) ? low & uint32_t(cue) : high & uint32_t(cue >> 32))
            voices[std::countr_zero(Cues(cue))] = {clip, sizeof clip / sizeof *clip};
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
    start(Squeak, squeak);
    start(Squeal, squeal);
    start(Compute, compute);
    start(Splat, splat);
    start(Yowl, yowl);
    start(Pop, pop);
    start(Zap, zap);
    start(Warble, warble);
    start(HighWarble, high_warble);
    start(Sizzle, sizzle);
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
