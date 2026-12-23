#pragma once
#include "game/game.hpp"

namespace cow::falcon {
constexpr uint8_t dataReady = 0x01, overrun = 0x20;
constexpr uint8_t disableMouse = 0x12, relativeMouse = 0x08;

// Keep the current receiver installed while queued relative packets drain.
// Four VBLs allow at least 40 ms at 50-71 Hz, including the command itself.
// Keyboard interrupts remain enabled throughout.
template <typename Send, typename Wait, typename Change>
void mouseHandoff(Send send, Wait wait, Change change) {
    send(disableMouse);
    for (int i = 0; i < 4; ++i)
        wait();
    change();
    send(relativeMouse);
}

struct Ikbd {
    volatile uint8_t keys[128]{}, click{}, cycle{}, enter{}, held{}, quit{};
    volatile int mouseX = 220, mouseY = 92;
    volatile bool desynced = false;

    // Called by the interrupt handler after reading status, then data.
    void receive(uint8_t status, uint8_t b) {
        if (status & overrun) {
            desynced = true;
            return;
        }
        if (desynced || !(status & dataReady))
            return;
        if (remaining) {
            if (mouse) {
                if (remaining == 2)
                    mouseX = bounded(mouseX + int8_t(b), width);
                else
                    mouseY = bounded(mouseY + int8_t(b), height);
            }
            remaining = remaining - 1;
        } else if (b >= 0xf6) {
            constexpr uint8_t sizes[] = {7, 5, 2, 2, 2, 2, 6, 2, 1, 1};
            remaining = sizes[b - 0xf6];
            mouse = b >= 0xf8 && b <= 0xfb;
            if (mouse) {
                if ((b & 2) && !held)
                    click = 1;
                held = b & 2;
            }
        } else {
            if (b == 0x39 && !keys[b])
                cycle = 1;
            if (b == 1)
                quit = 1;
            if ((b == 0x1c || b == 0x72) && !keys[b])
                enter = 1;
            keys[b & 127] = !(b & 128);
        }
    }

    // Only called during a drained handoff. Lost releases must not leave
    // movement or firing latched. Preserve aim and a genuine Escape press.
    void recover() {
        for (auto &key : keys)
            key = 0;
        click = 0;
        cycle = 0;
        enter = 0;
        held = 0;
        remaining = 0;
        mouse = false;
        desynced = false;
    }

  private:
    volatile uint8_t remaining = 0;
    volatile bool mouse = false;
    static int bounded(int n, int limit) { return n < 0 ? 0 : n >= limit ? limit - 1 : n; }
};
} // namespace cow::falcon
