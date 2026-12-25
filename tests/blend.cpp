// Check the STE's sound mixing, which is in assembly, against a plain version.
#include "audio/mixer8.cpp"
#include <stdio.h>
using namespace cow;
static int checks, mistakes;

template <int Count> static void check() {
    constexpr int guard = 4, most = 70;
    static int8_t voices[4][most + 4], out[most + 2 * guard];
    uint32_t random = Count;
    for (int round = 0; round < 1200; ++round) {
        // From silence to samples that nearly always reach a limit
        const int quieter = round % 5;
        for (auto &voice : voices)
            for (auto &sample : voice) {
                random = (random << 7) + (random << 3) + random + 12345;
                sample = int8_t(random >> 16) >> quieter;
            }
        const int frames = round % most;
        const int8_t *inputs[4];
        for (int v = 0; v < 4; ++v)
            inputs[v] = voices[v] + (round >> v) % 4;
        // The first voice may be what has been mixed so far.
        const bool again = round % 3 == 0;
        int8_t first[most];
        memset(out, 99, sizeof out);
        memcpy(first, inputs[0], frames);
        if (again) {
            memcpy(out + guard, first, frames);
            inputs[0] = out + guard;
        }
        blend<Count>(out + guard, inputs, frames);
        bool good = true;
        for (int i = 0; i < frames; ++i) {
            int sum = first[i];
            for (int v = 1; v < Count; ++v) {
                sum += inputs[v][i];
                sum = sum < -128 ? -128 : sum > 127 ? 127 : sum;
            }
            good &= out[guard + i] == sum;
        }
        for (int i = 0; i < guard; ++i)
            good &= out[i] == 99 && out[guard + frames + i] == 99;
        ++checks;
        mistakes += !good;
    }
}

int main() {
    check<2>();
    check<3>();
    check<4>();
    FILE *log = fopen("BLEND.TXT", "w");
    if (!log)
        return 1;
    fprintf(log, "%d mistakes in %d checks\n", mistakes, checks);
    return fclose(log) || mistakes;
}
