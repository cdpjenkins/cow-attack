#include "view/view.hpp"
#include "ikbd.hpp"
#include "audio.hpp"
#include <mint/osbind.h>
#include <mint/falcon.h>
#include <stdio.h>
#include <string.h>

using namespace cow;
namespace {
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
static Canvas<65536> buffers[2];
void play(uint16_t *memory, int rows) {
    for (int i = 0; i < 2; ++i)
        buffers[i].init(memory + width * (rows * i + (rows - 200) / 2));
    Game game(now());
    int page = 1;
    decltype(Setexc(0x46, acia)) old{};
    handoff([&] { old = Setexc(0x46, acia); });
    FalconAudio audio(game.sounds);
    uint32_t next = now();
    auto &keys = ikbd.keys;
#ifdef COW_PROFILE
    uint32_t start = 0, update = 0, draw = 0, frames = 0;
#endif
    while (!ikbd.quit) {
        if (ikbd.desynced)
            handoff([] { ikbd.recover(); });
        uint32_t time = now();
        if (int32_t(time - next) < 0) {
            Vsync();
            continue;
        }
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
#ifdef COW_PROFILE
        // Repeat a populated Split Herd frame with the full projectile pool.
        if (!start)
            start = time;
        game.level = 1;
        game.load();
        game.phase = Phase::Playing;
        for (int i = 0; i < maxShots; ++i)
            game.shots[i] = {at(50 + i * 14, 50 + i * 5), at(8, 0), true};
#endif
        do {
            game.tick(input);
            audio.play(game.sounds);
            input.enter = input.cycle = false;
            input.fire = ikbd.held;
            next += 200 / hz;
        } while (int32_t(time - next) >= 0);
#ifdef COW_PROFILE
        auto beginDraw = now();
#endif
        buffers[page].render(game);
#ifdef COW_PROFILE
        if (start) {
            update += beginDraw - time;
            draw += now() - beginDraw;
            if (++frames == 100)
                ikbd.quit = 1;
        }
#endif
        Vsync();
        Setscreen(-1L, memory + width * rows * page, -1);
        page ^= 1;
    }
#ifdef COW_PROFILE
    auto elapsed = now() - start;
#endif
    handoff([&] { Setexc(0x46, old); });
#ifdef COW_PROFILE
    if (auto file = fopen("TIMES.TXT", "w")) {
        fprintf(file, "%lu frames %lu elapsed %lu update %lu draw\n", (long)frames, (long)elapsed,
                (long)update, (long)draw);
        fclose(file);
    }
#endif
}

struct DisplayState {
    void *logical, *physical;
    int mode;
};

struct ScreenBuffers {
    long allocation;
    uint16_t *pixels;
    int rows;
};

constexpr long bytesPerRow = width * sizeof(uint16_t);

bool checkMonitor(int monitor) {
    if (monitor != STmono)
        return true;
    puts("Colour monitor required");
    return false;
}

DisplayState currentDisplay() {
    return {Logbase(), Physbase(), VsetMode(-1)};
}

int gameVideoMode(int monitor, int originalMode) {
    return BPS16 | (monitor == VGAcolor ? VGA | VERTFLAG : originalMode & PAL);
}

int screenRows(int mode) {
    long bytes = VgetSize(mode);
    if (bytes < bytesPerRow * (height + hud) || bytes > bytesPerRow * 256 || bytes % bytesPerRow) {
        puts("Unsupported Falcon video mode");
        return 0;
    }
    return bytes / bytesPerRow;
}

ScreenBuffers allocateScreens(int rows) {
    // Align the display base to 256 bytes, keeping the original address for Mfree.
    constexpr long mask = 255;
    long allocation = Mxalloc(2 * rows * bytesPerRow + mask, 0);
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

void setDisplay(const DisplayState &display) {
    Vsync();
    VsetScreen(display.logical, display.physical, 3, display.mode);
}

void restoreDisplay(const DisplayState &original) {
    setDisplay(original);
    Vsync(); // Wait for the switch before releasing the game's screen memory.
}

void freeScreens(const ScreenBuffers &screens) {
    Mfree(screens.allocation);
}
} // namespace

int main() {
    const int monitor = VgetMonitor();
    if (!checkMonitor(monitor))
        return 1;

    const auto original = currentDisplay();
    const int mode = gameVideoMode(monitor, original.mode);
    const int rows = screenRows(mode);
    if (!rows)
        return 1;

    const auto screens = allocateScreens(rows);
    if (!screens.pixels)
        return 1;

    clearScreens(screens);
    setDisplay({screens.pixels, screens.pixels, mode});
    play(screens.pixels, screens.rows);
    restoreDisplay(original);
    freeScreens(screens);
    return 0;
}
