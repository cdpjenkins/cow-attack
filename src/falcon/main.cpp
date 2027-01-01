#include "view/view.hpp"
#include "ikbd.hpp"
#include "levels.hpp"
#ifdef COW_STE
#include "ste/display.hpp"
#include "ste/audio.hpp"
#include "ste/blitter.hpp"
#else
#include "display.hpp"
#include "audio.hpp"
#endif
#ifdef COW_PROFILE
#include "profile.hpp"
#endif
#if COW_VBLS
#include "vbls.hpp"
#endif
#include <mint/osbind.h>
#include <stdio.h>
#include <string.h>

#ifndef COW_COLOURS
#define COW_COLOURS 65536
#endif
// The level to start on, for trying one out. Set it with make LEVEL=14.
#ifndef COW_LEVEL
#define COW_LEVEL 1
#endif
static_assert(COW_LEVEL >= 1 && COW_LEVEL <= 32, "LEVEL must be from 1 to 32");

using namespace cow;
namespace {
constexpr int colours = COW_COLOURS;
using Screen = Canvas<colours>;
#ifdef COW_STE
using Display = SteDisplay<colours>;
using Audio = SteAudio;
using DrawingMode = Supervisor;
#else
using Display = FalconDisplay<colours>;
using Audio = FalconAudio;
struct DrawingMode {}; // Nothing special
#endif
constexpr int rowWords = Screen::words / screenHeight;
constexpr long bytesPerRow = rowWords * sizeof(uint16_t);

falcon::Ikbd ikbd;
inline volatile uint8_t &reg(uintptr_t addr) { return *reinterpret_cast<volatile uint8_t *>(addr); }

template <typename Change> void handoff(Change change) {
    falcon::mouseHandoff([](uint8_t command) { Ikbdws(0, &command); }, [] { Vsync(); }, change);
}

// The compiler's interrupt ABI saves registers and returns with RTE.
void __attribute__((interrupt)) acia() {
    for (;;) {
        uint8_t status = reg(0xfffffc00);
        // Overrun can be reported after the last buffered byte was read.
        // Read the data register even in this case to acknowledge the fault.
        if (!(status & (falcon::dataReady | falcon::overrun)))
            break;
        ikbd.receive(status, reg(0xfffffc02));
    }
    if (reg(0xfffffc04) & 1) {
        uint8_t data = reg(0xfffffc06);
        (void)data;
    }
    reg(0xfffffa11) = 0xbf; // MFP end of service for ACIA, interrupt 6
}
long ticks() { return *reinterpret_cast<volatile unsigned long *>(0x4ba); }
uint32_t now() { return Supexec(ticks); }
long refreshCount() { return *reinterpret_cast<volatile long *>(0x466); }
Screen buffers[2];
#if COW_VBLS
VblLog vbls;
#endif
[[maybe_unused]] void play(uint16_t *memory, int rows) {
    for (int i = 0; i < 2; ++i)
        buffers[i].init(memory + rowWords * (rows * i + (rows - screenHeight) / 2));
    Game game(now());
    if constexpr (COW_LEVEL > 1) {
        game.level = least(COW_LEVEL, Game::levelCount()) - 1;
        game.load();
    }
    // Painting the whole field for the first time would interrupt the opening moo.
    for (auto &buffer : buffers) {
        [[maybe_unused]] DrawingMode mode;
        buffer.render(game);
    }
    int page = 1;
    decltype(Setexc(0x46, acia)) old{};
    handoff([&] { old = Setexc(0x46, acia); });
    Audio audio(game.sounds);
    uint32_t next = now();
    const bool evenPace = Supexec(Display::evenPace);
    auto &keys = ikbd.keys;
    while (!ikbd.quit) {
        if (ikbd.desynced)
            handoff([] { ikbd.recover(); });
        uint32_t time = now();
        if (int32_t(time - next) < 0) {
            Vsync();
            continue;
        }
        const long started = Supexec(refreshCount);
        Input input;
        input.dx = (keys[0x20] || keys[0x4d]) - (keys[0x1e] || keys[0x4b]);
        input.dy = (keys[0x1f] || keys[0x50]) - (keys[0x11] || keys[0x48]);
        input.aim = at(ikbd.mouseX, ikbd.mouseY);
        input.fire = ikbd.click || ikbd.held;
        input.enter = ikbd.enter;
        input.cycle = ikbd.cycle;
        ikbd.cycle = 0;
        ikbd.click = 0;
        ikbd.enter = 0;
        if (time - next > 40)
            next = time;
        do {
            game.tick(input);
            audio.play(game.sounds, game.phase == Phase::Playing);
            input.enter = input.cycle = false;
            input.fire = ikbd.held;
            next += 200 / hz;
        } while (int32_t(time - next) >= 0);
        {
            [[maybe_unused]] DrawingMode mode;
            buffers[page].render(game);
        }
        if constexpr (Audio::refillAfterDrawing)
            audio.play(0, game.phase == Phase::Playing);
        // Quick frames are ready a refresh before busy ones. Showing them early would
        // make movement uneven, unless the next tick is due by then anyway.
        constexpr int refreshTicks = 200 / 50;
        if (evenPace && int32_t(next - time) > refreshTicks && Supexec(refreshCount) == started)
            Vsync();
        // The switch happens at the next refresh. Wait for it before drawing on
        // the other page, which is still on show until then.
        Setscreen(-1L, memory + rowWords * rows * page, -1);
        Vsync();
#if COW_VBLS
        vbls.add(game, Supexec(refreshCount));
#endif
        page ^= 1;
    }
    handoff([&] { Setexc(0x46, old); });
}

struct ScreenBuffers {
    long allocation;
    uint16_t *pixels;
    int rows;
};

ScreenBuffers allocateScreens(int rows) {
    // Align the display base to 256 bytes, keeping the original address for Mfree.
    constexpr long mask = 255;
    long allocation = stRam(2 * rows * bytesPerRow + mask);
    if (allocation <= 0) {
        puts("Insufficient ST RAM");
        return {};
    }
    auto pixels = reinterpret_cast<uint16_t *>((allocation + mask) & ~mask);
    return {allocation, pixels, rows};
}

void clearScreens(const ScreenBuffers &screens) {
    memset(screens.pixels, 0, 2 * screens.rows * bytesPerRow);
}

void freeScreens(const ScreenBuffers &screens) {
    Mfree(screens.allocation);
}
} // namespace

int main() {
#ifndef COW_PROFILE
    openLevels();
#endif
    Display display;
    const int rows = display.rows(bytesPerRow);
    if (!rows)
        return 1;

    const auto screens = allocateScreens(rows);
    if (!screens.pixels)
        return 1;

    clearScreens(screens);
    display.open(screens.pixels, Screen::palette());
#ifdef COW_PROFILE
    {
        for (int i = 0; i < 2; ++i)
            buffers[i].init(screens.pixels + rowWords * (rows * i + (rows - screenHeight) / 2));
        [[maybe_unused]] DrawingMode mode;
        profile<Audio>(buffers[0], buffers[1], now, [&](int page) {
            Setscreen(-1L, screens.pixels + rowWords * rows * page, -1);
        });
    }
#else
    play(screens.pixels, screens.rows);
#endif
    display.close();
    freeScreens(screens);
    return 0;
}
