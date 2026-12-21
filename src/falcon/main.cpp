#include "view/view.hpp"
#include "ikbd.hpp"
#include <mint/osbind.h>
#include <mint/falcon.h>
#include <stdio.h>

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
static Canvas buffers[2];
void play(uint16_t *memory, int rows) {
    for (int i = 0; i < 2; ++i)
        buffers[i].init(memory + width * (rows * i + (rows - 200) / 2));
    Game game(now());
    int page = 1;
    decltype(Setexc(0x46, acia)) old{};
    handoff([&] { old = Setexc(0x46, acia); });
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
            input.enter = false;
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
