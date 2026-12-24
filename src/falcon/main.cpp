#include "view/view.hpp"
#include "ikbd.hpp"
#include "audio.hpp"
#include <mint/osbind.h>
#include <mint/falcon.h>
#include <stdio.h>
#include <string.h>

#ifndef COW_COLOURS
#define COW_COLOURS 65536
#endif

using namespace cow;
namespace {
constexpr int colours = COW_COLOURS;
using Screen = Canvas<colours>;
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
Screen buffers[2];
void play(uint16_t *memory, int rows) {
    for (int i = 0; i < 2; ++i)
        buffers[i].init(memory + rowWords * (rows * i + (rows - screenHeight) / 2));
    Game game(now());
    int page = 1;
    decltype(Setexc(0x46, acia)) old{};
    handoff([&] { old = Setexc(0x46, acia); });
    FalconAudio audio(game.sounds);
    uint32_t next = now();
    auto &keys = ikbd.keys;
#ifdef COW_PROFILE
    uint32_t start = 0, update = 0, draw = 0, frames = 0;
    static constexpr struct {
        const char *name;
        int level, shots;
    } workloads[] = {{"Split Herd", 1, maxShots},
                     {"Grazing Dead", 7, 4}, // As many as one cannon can keep in flight
                     {"Three Is a Herd", 8, 4},
                     {"Final Iteration", 9, maxShots}};
    constexpr int workloadCount = sizeof workloads / sizeof *workloads;
    uint32_t totals[workloadCount][3]{};
    int workload = 0;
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
        // Repeat one populated frame of Split Herd, a full crowd of zombies,
        // every shard of two triangles, then the last level with every projectile and explosions everywhere.
        if (!start)
            start = time;
        game.level = workloads[workload].level;
        game.load();
        game.phase = Phase::Playing;
        if (workload)
            game.tea = teaTicks;
        if (workload == 1)
            for (int i = 1; i <= maxCrowd + 3; ++i) {
                auto &f = game.foes[i];
                f = {at(20 + i % 5 * 65, 18 + i / 5 * 45), {},
                     i > maxCrowd ? FoeType::ZombieCalf : FoeType::Zombie, true};
                f.health = fullHealth(f.type);
            }
        if (workload == 2)
            for (int i = 0; i < 2 * offspring(FoeType::Triangle); ++i)
                game.foes[i] = {at(20 + i % 6 * 55, 18 + i / 6 * 65), {}, FoeType::Shard, true};
        if (workload == 3) {
            game.foes[0].health = fullHealth(game.foes[0].type) / 2;
            for (int i = 0; i < maxShrapnel; ++i)
                game.shrapnel[i] = {at(60 + i % 8 * 18, 40 + i / 8 * 26), at(1, 0), 9};
            for (int i = 1; i < 3; ++i)
                game.blasts[i] = {at(80 * i, 60), 4};
        }
        for (int i = 0; i < workloads[workload].shots; ++i)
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
            if (++frames == 100) {
                totals[workload][0] = now() - start;
                totals[workload][1] = update;
                totals[workload][2] = draw;
                start = update = draw = frames = 0;
                if (++workload == workloadCount)
                    ikbd.quit = 1;
            }
        }
#endif
        Vsync();
        Setscreen(-1L, memory + rowWords * rows * page, -1);
        page ^= 1;
    }
    handoff([&] { Setexc(0x46, old); });
#ifdef COW_PROFILE
    if (auto file = fopen("TIMES.TXT", "w")) {
        for (int i = 0; i < workloadCount; ++i)
            fprintf(file, "%s: 100 frames %lu elapsed %lu update %lu draw\n",
                    workloads[i].name, (long)totals[i][0], (long)totals[i][1],
                    (long)totals[i][2]);
        fclose(file);
    }
#endif
}

struct DisplayState {
    void *logical, *physical;
    int mode;
};

// The desktop's colours. The chip has separate registers for ST and Falcon
// modes and the XBIOS only reaches those of the current mode, so copy both.
struct {
    uint32_t falcon[256];
    uint16_t st[16];
} desktopPalette;

template <bool Save, typename T> void copyRegisters(uintptr_t address, T *values, int count) {
    auto registers = reinterpret_cast<volatile T *>(address);
    for (int i = 0; i < count; ++i)
        if (Save)
            values[i] = registers[i];
        else
            registers[i] = values[i];
}
template <bool Save> long copyPalette() {
    copyRegisters<Save>(0xffff9800, desktopPalette.falcon, 256);
    copyRegisters<Save>(0xffff8240, desktopPalette.st, 16);
    return 0;
}

void setGamePalette() {
    if constexpr (colours == 256)
        VsetRGB(0, 256, const_cast<uint32_t *>(Screen::palette()));
    if constexpr (colours == 16) {
        // The STE keeps each component's lowest bit above the three ST bits.
        static uint16_t st[16];
        auto component = [](uint32_t rgb, int shift) {
            unsigned c = rgb >> shift & 15;
            return c >> 1 | (c & 1) << 3;
        };
        for (int i = 0; i < 16; ++i) {
            uint32_t rgb = Screen::palette()[i];
            st[i] = component(rgb, 16) << 8 | component(rgb, 8) << 4 | component(rgb, 0);
        }
        Setpalette(st);
    }
}

struct ScreenBuffers {
    long allocation;
    uint16_t *pixels;
    int rows;
};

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
    // The 16-colour screen is ST low resolution, with STE colours.
    constexpr int depth = colours == 16 ? BPS4 | STMODES : colours == 256 ? BPS8 : BPS16;
    return depth | (monitor == VGAcolor ? VGA | VERTFLAG : originalMode & PAL);
}

int screenRows(int mode) {
    long bytes = VgetSize(mode);
    if (bytes < bytesPerRow * screenHeight || bytes > bytesPerRow * 256 || bytes % bytesPerRow) {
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
    if (colours != 65536)
        Supexec(copyPalette<true>);
    setDisplay({screens.pixels, screens.pixels, mode});
    setGamePalette();
    play(screens.pixels, screens.rows);
    restoreDisplay(original);
    if (colours != 65536)
        Supexec(copyPalette<false>);
    freeScreens(screens);
    return 0;
}
