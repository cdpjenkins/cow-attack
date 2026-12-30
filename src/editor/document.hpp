#pragma once
#include "game/level.hpp"
#include <string>
#include <vector>

// A file of levels being edited. Levels that have not changed keep their text exactly,
// with any comments and spacing. The others are written afresh.
namespace cow {
struct Page {
    Level level;
    std::string gap;    // Empty lines after the last level
    std::string before; // Whatever else comes before this one, which moves with it
    std::string source; // Its text in the file, or nothing if it is new
    std::string clean;  // What write() made of it at the time
};
struct Document {
    std::string head; // The first line, and anything about the whole file
    std::vector<Page> pages;
    std::string after; // Whatever follows the last level
    std::string text() const;
    void insert(int index, Page page);
    void erase(int index);
    void swap(int a, int b);

  private:
    bool windows() const { return head.find("\r\n") != head.npos; }
};
std::string write(const Level &level);
Fault parse(const std::string &text, Document &document);
// A level with a hedge, some grass and Mr Cow, and a file with just that
Page blankPage();
Document blank();
} // namespace cow
