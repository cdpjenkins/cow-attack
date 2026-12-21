#include "view/view.hpp"
#include <mint/osbind.h>
#include <mint/falcon.h>
#include <stdio.h>

using namespace cow;
namespace {
volatile uint8_t keys[128], click, enter, held, quit;
volatile int mouseX = 220, mouseY = 92;
inline volatile uint8_t &reg(uintptr_t addr) { return *reinterpret_cast<volatile uint8_t *>(addr); }
int bounded(int n, int limit) { return n < 0 ? 0 : n >= limit ? limit - 1 : n; }
// The compiler's interrupt ABI saves registers and returns with RTE.
// A relative IKBD mouse packet is a header followed by two signed deltas.
void __attribute__((interrupt)) acia() {
    static int remaining = 0;
    static bool mouse = false;
    while (reg(0xfffffc00) & 1) {
        uint8_t b = reg(0xfffffc02);
        if (remaining) {
            if (mouse) {
                if (remaining == 2)
                    mouseX = bounded(mouseX + int8_t(b), width);
                else
                    mouseY = bounded(mouseY + int8_t(b), height);
            }
            --remaining;
        } else if (b >= 0xf6) {
            constexpr int sizes[] = {7, 5, 2, 2, 2, 2, 6, 2, 1, 1};
            remaining = sizes[b - 0xf6];
            mouse = b >= 0xf8 && b <= 0xfb;
            if (mouse) {
                if ((b & 2) && !held)
                    click = 1;
                held = b & 2;
            }
        } else {
            if (b == 1)
                quit = 1;
            if ((b == 0x1c || b == 0x72) && !keys[b])
                enter = 1;
            keys[b & 127] = !(b & 128);
        }
    }
    if (reg(0xfffffc04) & 1) {
        uint8_t data = reg(0xfffffc06);
        (void)data;
    }
    reg(0xfffffa11) = 0xbf; // MFP end of service for ACIA, interrupt 6
}
long ticks() { return *reinterpret_cast<volatile unsigned long *>(0x4ba); }
uint32_t now() { return Supexec(ticks); }
static Canvas buffers[2];
void play(uint16_t *memory, int rows) {
    for (int i = 0; i < 2; ++i)
        buffers[i].init(memory + width * (rows * i + (rows - 200) / 2));
    Game game(now());
    uint32_t next = now();
    int page = 1;
    auto old = Setexc(0x46, acia);
#ifdef COW_PROFILE
    uint32_t start = 0, update = 0, draw = 0, frames = 0;
#endif
    while (!quit) {
        uint32_t time = now();
        if (int32_t(time - next) < 0) {
            Vsync();
            continue;
        }
        Input input;
        input.dx = (keys[0x20] || keys[0x4d]) - (keys[0x1e] || keys[0x4b]);
        input.dy = (keys[0x1f] || keys[0x50]) - (keys[0x11] || keys[0x48]);
        input.aim = at(mouseX, mouseY);
        input.fire = click || held;
        input.enter = enter;
        click = 0;
        enter = 0;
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
            input.enter = false;
            input.fire = held;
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
                quit = 1;
        }
#endif
        Vsync();
        Setscreen(-1L, memory + width * rows * page, -1);
        page ^= 1;
    }
    Setexc(0x46, old);
#ifdef COW_PROFILE
    auto elapsed = now() - start;
    if (auto file = fopen("TIMES.TXT", "w")) {
        fprintf(file, "%lu frames %lu elapsed %lu update %lu draw\n", (long)frames, (long)elapsed,
                (long)update, (long)draw);
        fclose(file);
    }
#endif
}
} // namespace
int main() {
    int monitor = VgetMonitor();
    if (monitor == STmono) {
        puts("Colour monitor required");
        return 1;
    }
    auto logical = Logbase();
    auto physical = Physbase();
    int original = VsetMode(-1);
    int mode = BPS16 | (monitor == VGAcolor ? VGA | VERTFLAG : original & PAL);
    long bytes = VgetSize(mode);
    if (bytes < 320 * 200 * 2 || bytes > 320 * 256 * 2 || bytes % 640) {
        puts("Unsupported Falcon video mode");
        return 1;
    }
    long allocation = Mxalloc(2 * bytes + 255, 0);
    if (allocation <= 0) {
        puts("Insufficient ST RAM");
        return 1;
    }
    auto screen = reinterpret_cast<uint16_t *>((allocation + 255) & ~255L);
    for (long i = 0; i < bytes; ++i)
        screen[i] = 0;
    Vsync();
    VsetScreen(screen, screen, 3, mode);
    play(screen, bytes / 640);
    Vsync();
    VsetScreen(logical, physical, 3, original);
    Vsync();
    Mfree(allocation);
    return 0;
}
