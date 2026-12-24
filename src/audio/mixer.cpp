#include "mixer.hpp"
#include <bit>
#include <string.h>

namespace cow {
namespace {
#include "sounds.inc"
}

void Mixer::trigger(unsigned cues) {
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

void Mixer::render(int16_t *out, int frames, bool stereo) {
    // Mix only active voices. Recheck the set when the shortest clip ends.
    while (frames > 0) {
        const int16_t *inputs[sizeof voices / sizeof *voices];
        int active = 0, count = frames;
        for (auto &v : voices) {
            if (!v.remaining)
                continue;
            inputs[active++] = v.next;
            if (v.remaining < count)
                count = v.remaining;
        }
        if (!active) {
            memset(out, 0, frames * (stereo ? 4 : 2));
            return;
        }
        for (auto &v : voices)
            if (v.remaining) {
                v.next += count;
                v.remaining -= count;
            }
        frames -= count;
        for (int i = 0; i < count; ++i) {
            int value = inputs[0][i];
            for (int j = 1; j < active; ++j)
                value += inputs[j][i];
            int16_t sample = value < -32768 ? -32768 : value > 32767 ? 32767 : value;
            *out++ = sample;
            if (stereo)
                *out++ = sample;
        }
    }
}
} // namespace cow
