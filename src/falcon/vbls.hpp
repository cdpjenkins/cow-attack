#pragma once
// Print how many VBLs each frame took, for seeing where the game is slow. Build with VBLS=1
// and give Hatari --natfeats on. The text appears in the terminal that Hatari runs in.
#include "game/game.hpp"
#include <mint/arch/nf_ops.h>
#include <mint/osbind.h>

namespace cow {
class VblLog {
    static constexpr int perLine = hz, most = 9; // A line lasts a second at full speed.
    char frames[perLine + 1]{};
    int count = 0, level = 0, foes = 0;
    uint32_t last = 0, totals[most + 1]{};
    bool playing = false;

    // The compiler's own printf would add 50 KB to the program.
    struct Text {
        char letters[160];
        char *end = letters;
        Text &operator<<(const char *s) {
            while (*s)
                *end++ = *s++;
            return *this;
        }
        Text &operator<<(uint32_t n) {
            char digits[11], *digit = digits + sizeof digits - 1;
            *digit = 0;
            do {
                *--digit = '0' + remainder(n, 10);
                n = quotient(n, 10);
            } while (n);
            return *this << digit;
        }
        ~Text() {
            *end = 0;
            nf_debug(letters);
        }
    };
    void finishLine() {
        if (!count)
            return;
        frames[count] = 0;
        Text() << "Level " << level + 1 << (foes < 10 ? ",  " : ", ") << foes << " foes: " << frames << "\n";
        count = 0;
    }

  public:
    VblLog() {
        if (nf_debug("VBLs for each frame, with a line for every 25 frames\n"))
            return;
        Cconws("\33E\33vTo see the VBLs, start Hatari\r\nwith --natfeats on.\r\n"
               "Press a key to play without them.\r\n");
        Crawcin();
    }
    // Call this as soon as a frame is on show, with the number of VBLs so far.
    void add(const Game &game, uint32_t now) {
        const uint32_t taken = now - last;
        last = now;
        if (game.phase != Phase::Playing) {
            if (playing) {
                finishLine();
                Text text;
                text << "Level " << level + 1 << " in all:";
                for (int i = 0; i <= most; ++i)
                    if (totals[i])
                        text << "  " << totals[i] << " took " << i << (i == most ? " or more" : "");
                text << "\n";
            }
            playing = false;
            return;
        }
        if (!playing) {
            // The time before this frame includes the start screen.
            playing = true;
            level = game.level;
            for (uint32_t &total : totals)
                total = 0;
            return;
        }
        if (!count)
            foes = game.enemies();
        const int shown = taken < most ? int(taken) : most;
        frames[count++] = '0' + shown;
        ++totals[shown];
        if (count == perLine)
            finishLine();
    }
};
} // namespace cow
