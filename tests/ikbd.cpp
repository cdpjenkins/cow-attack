#include "falcon/ikbd.hpp"
#include <cstdio>
#include <cstdlib>

using namespace cow::falcon;

static void check(bool ok, int line) {
    if (!ok) {
        std::fprintf(stderr, "IKBD check failed at line %d\n", line);
        std::exit(1);
    }
}
#define CHECK(condition) check((condition), __LINE__)

// Model both endpoints of a vector swap. A +1 delta looks like Escape to
// a receiver which hasn't seen the header. Exercise every possible split.
static void checkHandoff(int split) {
    Ikbd outgoing, incoming;
    Ikbd *receiver = &outgoing;
    const uint8_t packet[] = {0xf8, 1, 1};
    int cursor = 0;
    while (cursor < split)
        receiver->receive(dataReady, packet[cursor++]);
    bool enabled = true;
    mouseHandoff(
        [&](uint8_t command) {
            if (enabled) {
                CHECK(command == disableMouse && receiver == &outgoing);
                enabled = false;
            } else {
                CHECK(command == relativeMouse && receiver == &incoming);
                enabled = true;
                for (auto byte : packet)
                    receiver->receive(dataReady, byte);
            }
        },
        [&] {
            CHECK(!enabled);
            if (cursor < 3)
                receiver->receive(dataReady, packet[cursor++]);
        },
        [&] {
            CHECK(!enabled && cursor == 3);
            receiver = &incoming;
        });
    CHECK(enabled && !outgoing.quit && !incoming.quit);
    CHECK(outgoing.mouseX == 221 && outgoing.mouseY == 93);
    CHECK(incoming.mouseX == 221 && incoming.mouseY == 93);
}

int main() {
    Ikbd keyboard;
    keyboard.receive(dataReady, 0x39);
    CHECK(keyboard.cycle);
    keyboard.cycle = 0;
    keyboard.receive(dataReady, 0x39);
    CHECK(!keyboard.cycle);
    keyboard.receive(dataReady, 0xb9);
    keyboard.receive(dataReady, 0x39);
    CHECK(keyboard.cycle);
    keyboard.recover();
    CHECK(!keyboard.cycle && !keyboard.keys[0x39]);
    keyboard.receive(dataReady, 0x11);
    keyboard.receive(dataReady, 0x20);
    keyboard.receive(dataReady, 0xfa);
    keyboard.receive(dataReady, 0x91); // Mouse delta matching W release
    keyboard.receive(dataReady, 0xa0); // Mouse delta matching D release
    CHECK(keyboard.keys[0x11] && keyboard.keys[0x20] && keyboard.held);
    keyboard.receive(dataReady, 0x91);
    keyboard.receive(dataReady, 0xa0);
    CHECK(!keyboard.keys[0x11] && !keyboard.keys[0x20]);
    for (int split = 0; split <= 3; ++split)
        checkHandoff(split);
    for (int ready = 0; ready <= 1; ++ready) {
        Ikbd input;
        input.receive(dataReady, 0x20);
        input.receive(dataReady, 0xfa);
        CHECK(input.keys[0x20] && input.held);
        input.receive(overrun | ready, 1);
        input.receive(dataReady, 1);
        input.receive(dataReady, 0x1c);
        CHECK(input.desynced && !input.quit && !input.enter);
        input.recover();
        CHECK(!input.desynced && !input.keys[0x20] && !input.held && !input.click);
        input.receive(dataReady, 0xf8);
        input.receive(dataReady, 1);
        input.receive(dataReady, 0xff);
        CHECK(!input.quit && input.mouseX == 221 && input.mouseY == 91);
        input.receive(dataReady, 1);
        CHECK(input.quit);
    }
}
