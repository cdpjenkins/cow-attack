#pragma once
#include "palette.hpp"
#include <mint/cookie.h>
#include <mint/osbind.h>
#include <stdio.h>

namespace cow {
// Early versions of TOS have only one kind of memory and no Mxalloc.
inline long stRam(long bytes) {
    long address = Mxalloc(bytes, 0);
    return address == -32 ? Malloc(bytes) : address;
}

// ST low resolution with STE colours.
template <int Colours> class SteDisplay {
    static_assert(Colours == 16);
    void *logical, *physical;
    int resolution;
    static inline uint16_t desktopPalette[16];

    template <bool Save> static long copyPalette() {
        auto registers = reinterpret_cast<volatile uint16_t *>(0xffff8240);
        for (int i = 0; i < 16; ++i)
            if (Save)
                desktopPalette[i] = registers[i];
            else
                registers[i] = desktopPalette[i];
        return 0;
    }

  public:
    // Should quick frames wait to be shown? At 50 Hz each tick lasts two refreshes,
    // so every frame can stay on show for the same time. Call this as supervisor.
    static long evenPace() { return *reinterpret_cast<volatile uint8_t *>(0xffff820a) & 2; }

    // How many rows the screen has, or 0 if the game cannot run here.
    int rows(long) {
        long machine = 0;
        if (Getcookie(C__MCH, &machine) != C_FOUND || machine >> 16 != 1) {
            puts("Atari STE required");
            return 0;
        }
        resolution = Getrez();
        if (resolution == 2) {
            puts("Colour monitor required");
            return 0;
        }
        logical = Logbase();
        physical = Physbase();
        return 200;
    }
    void open(uint16_t *pixels, const uint32_t *palette) {
        Supexec(copyPalette<true>);
        Vsync();
        Setscreen(pixels, pixels, 0);
        static uint16_t colours[16];
        for (int i = 0; i < 16; ++i)
            colours[i] = steColour(palette[i]);
        Setpalette(colours);
        Vsync(); // The colours change with the next refresh.
    }
    void close() {
        Vsync();
        Setscreen(logical, physical, resolution);
        Vsync(); // Wait for the switch before releasing the game's screen memory.
        Supexec(copyPalette<false>);
    }
};
} // namespace cow
