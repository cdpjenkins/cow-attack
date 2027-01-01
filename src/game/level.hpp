#pragma once
#include "game.hpp"

namespace cow {
// Where something starts, in pixels from the top left of the field. The corner lies in
// a hedge, so it stands for nowhere.
struct Spot {
    int16_t x = 0, y = 0;
    constexpr explicit operator bool() const { return x || y; }
    constexpr operator Point() const { return at(x, y); }
};
enum class HintColour : uint8_t { Gold, White, Violet };
struct Level {
    static constexpr int longestName = 28, longestHint = 45; // To fit on the start screen
    char name[longestName + 1] = "", hint[longestHint + 1] = "";
    HintColour hintColour = HintColour::Gold;
    Spot cow{}, cat{}, grass{}, tea{}, laser{};
    int calves = 0, foes = 0, cheeses = 0;
    Spot herd[maxCalves]{};
    struct Start {
        FoeType type;
        Spot pos;
        int8_t dx, dy; // Only cans start with a direction
    } threats[maxFoes]{};
    int buried = 0;                // Zombies in the ground
    uint8_t cheese[maxCheeses]{};  // Which tiles
    Field field{};
    bool space = false; // No hedges, and nothing to stop anyone from drifting
    bool sun = false;   // In the middle, with everything that drifts in orbit round it
    int line = 0; // Where it starts in its file
};
constexpr int maxLevels = 32, mostBuried = 60;
constexpr int calfRadius = 4, treatRadius = 8;
struct LevelSet {
    int count = 0;
    Level levels[maxLevels];
};
// Nothing is wrong if there is no message.
struct Fault {
    const char *message = nullptr;
    int line = 0;
    explicit operator bool() const { return message; }
};
// Read a whole file. This only checks that it makes sense, so that a level can be saved
// before it is finished.
Fault read(const char *text, long length, LevelSet &set);
// Say why a level cannot be played, if so.
const char *flaw(const Level &level);

// Whether the font has this character, or its capital. A space counts.
bool legible(char c);
// The words and letters used in a file
const char *nameOf(FoeType type);
const char *nameOf(HintColour colour);
char letterOf(Tile tile);

// The levels to play. These are the standard ones until others are chosen, and again if
// the others turn out to be faulty.
const LevelSet &levels();
// For tests and timings, so that they do not depend on the order. Zero if there is none.
int levelNamed(const char *name);
Fault choose(const char *text, long length);
} // namespace cow
