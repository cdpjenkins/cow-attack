#pragma once
#include "game/level.hpp"
#include <string>
#include <vector>

// A file of levels being edited. Levels that have not changed keep their text exactly,
// with any comments and spacing. The others are written afresh.
namespace cow {
struct Page {
    Level level;
    std::string before; // Whatever lies between the last level and this one
    std::string source; // Its text in the file, or nothing if it is new
    std::string clean;  // What write() made of it at the time
};
struct Document {
    std::vector<Page> pages;
    std::string after; // Whatever follows the last level
    std::string text() const;
};
std::string write(const Level &level);
Fault parse(const std::string &text, Document &document);
// One level with a hedge, some grass and Mr Cow
Document blank();
} // namespace cow
