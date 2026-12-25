// Write the test scenes in each native screen format, with big-endian words,
// so the desktop and Falcon files can be compared directly.
#include "scenes.hpp"
#include "view/view.hpp"
#ifdef COW_STE
#include "ste/blitter.hpp"
#endif
#include <cstdio>
using namespace cow;

template <int Colours> static bool dump(const char *name) {
    static Canvas<Colours> canvas;
    static uint16_t pixels[Surface<Colours>::words];
    static uint8_t bytes[sizeof pixels];
    FILE *out = std::fopen(name, "wb");
    if (!out)
        return false;
    bool ok = true;
    canvas.init(pixels);
    showScenes([&](const Game &game) {
        canvas.render(game);
        for (int i = 0; i < Surface<Colours>::words; ++i) {
            bytes[2 * i] = pixels[i] >> 8;
            bytes[2 * i + 1] = pixels[i] & 255;
        }
        ok &= std::fwrite(bytes, 1, sizeof bytes, out) == sizeof bytes;
    });
    return std::fclose(out) == 0 && ok;
}

int main() {
#ifdef COW_STE
    Supervisor mode;
    return dump<16>("FRAME16.BIN") ? 0 : 1;
#else
    return dump<65536>("FRAMES.BIN") && dump<256>("FRAME256.BIN") && dump<16>("FRAME16.BIN") ? 0 : 1;
#endif
}
