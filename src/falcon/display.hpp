#pragma once
#include "ste/palette.hpp"
#include <mint/falcon.h>
#include <mint/osbind.h>
#include <stdio.h>

namespace cow {
inline long stRam(long bytes) { return Mxalloc(bytes, 0); }

template <int Colours> class FalconDisplay {
    void *logical, *physical;
    int original, mode;

    // The desktop's colours. The chip has separate registers for ST and Falcon
    // modes and the XBIOS only reaches those of the current mode, so copy both.
    static inline struct {
        uint32_t falcon[256];
        uint16_t st[16];
    } desktopPalette;

    template <bool Save, typename T>
    static void copyRegisters(uintptr_t address, T *values, int count) {
        auto registers = reinterpret_cast<volatile T *>(address);
        for (int i = 0; i < count; ++i)
            if (Save)
                values[i] = registers[i];
            else
                registers[i] = values[i];
    }
    template <bool Save> static long copyPalette() {
        copyRegisters<Save>(0xffff9800, desktopPalette.falcon, 256);
        copyRegisters<Save>(0xffff8240, desktopPalette.st, 16);
        return 0;
    }

  public:
    static long evenPace() { return 0; } // Show every frame as soon as it is ready.

    // How many rows the screen has, or 0 if the game cannot run here.
    int rows(long bytesPerRow) {
        const int monitor = VgetMonitor();
        if (monitor == STmono) {
            puts("Colour monitor required");
            return 0;
        }
        logical = Logbase();
        physical = Physbase();
        original = VsetMode(-1);
        // The 16-colour screen is ST low resolution, with STE colours.
        constexpr int depth = Colours == 16 ? BPS4 | STMODES : Colours == 256 ? BPS8 : BPS16;
        mode = depth | (monitor == VGAcolor ? VGA | VERTFLAG : original & PAL);
        long bytes = VgetSize(mode);
        if (bytes < bytesPerRow * 200 || bytes > bytesPerRow * 256 || bytes % bytesPerRow) {
            puts("Unsupported Falcon video mode");
            return 0;
        }
        return bytes / bytesPerRow;
    }
    void open(uint16_t *pixels, [[maybe_unused]] const uint32_t *palette) {
        if constexpr (Colours != 65536)
            Supexec(copyPalette<true>);
        Vsync();
        VsetScreen(pixels, pixels, 3, mode);
        if constexpr (Colours == 256)
            VsetRGB(0, 256, const_cast<uint32_t *>(palette));
        if constexpr (Colours == 16) {
            static uint16_t colours[16];
            for (int i = 0; i < 16; ++i)
                colours[i] = steColour(palette[i]);
            Setpalette(colours);
        }
    }
    void close() {
        Vsync();
        VsetScreen(logical, physical, 3, original);
        Vsync(); // Wait for the switch before releasing the game's screen memory.
        if constexpr (Colours != 65536)
            Supexec(copyPalette<false>);
    }
};
} // namespace cow
