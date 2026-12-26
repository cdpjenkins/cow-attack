#pragma once
#include "game/level.hpp"
#include <mint/osbind.h>

namespace cow {
// Play the levels in LEVELS.TXT, if it is beside the program. Call this before
// changing the screen, so that any message can be read.
inline void openLevels() {
    const long file = Fopen("LEVELS.TXT", 0);
    constexpr long missing = -33;
    if (file == missing)
        return;
    Fault fault{"The file is empty, too big or cannot be read", 0};
    if (file >= 0) {
        const long length = Fseek(0, file, 2);
        Fseek(0, file, 0);
        // 32 levels take up less than this, even with plenty of comments.
        if (length > 0 && length <= 65536)
            if (char *text = reinterpret_cast<char *>(Malloc(length)); long(text) > 0) {
                if (Fread(file, length, text) == length)
                    fault = choose(text, length);
                Mfree(text);
            }
        Fclose(file);
    }
    if (!fault)
        return;
    // The compiler's own printf would add 50 KB to the program.
    char line[] = "      "; // A file is too short for more than 65536 lines
    char *digit = line + sizeof line - 1;
    for (int n = fault.line; n; n /= 10)
        *--digit = '0' + n % 10;
    Cconws("\33E\33vLEVELS.TXT");
    if (fault.line) {
        Cconws(", line ");
        Cconws(digit);
    }
    Cconws(":\r\n");
    Cconws(fault.message);
    Cconws(".\r\n\r\nPress a key to play the standard levels.\r\n");
    Crawcin();
}
} // namespace cow
