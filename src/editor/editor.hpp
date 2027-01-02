#pragma once
#include "document.hpp"

// What the level editor does, without any window. Positions are in pixels from the top
// left of the field.
namespace cow {
enum class Kind { Tile, Cow, Cat, Calf, Grass, Tea, Laser, Foe };
struct Tool {
    Kind kind = Kind::Tile;
    Tile tile = Tile::Grass;
    FoeType foe = FoeType::Stampeder;
    bool operator==(const Tool &) const = default;
};
const char *nameOf(const Tool &tool);
// Whether something belongs in a level like this, which is in space or on a field.
bool suits(const Tool &tool, bool space);

class Editor {
  public:
    // Something on the field: which kind, and which of the calves or foes
    struct Thing {
        Kind kind = Kind::Tile;
        int index = 0;
        explicit operator bool() const { return kind != Kind::Tile; }
    };
    enum class Entry { None, Name, Hint };

    // Start with a file, or a blank level if there is none. Fails if it cannot be read,
    // with the reason in message.
    bool open(const std::string &path);
    bool save();
    bool unsaved() const { return changed; }

    const Level &level() const { return now.document.pages[now.page].level; }
    int page() const { return now.page; }
    int pages() const { return int(now.document.pages.size()); }
    std::string text() const { return now.document.text(); }
    // A file with just this level, to play it
    std::string alone() const;

    // The left button uses the tool. The right one removes something, or picks up a tile.
    void press(int x, int y, bool right);
    void drag(int x, int y);
    void release();
    void turn(int x, int y); // The can here, or else the next one to be placed
    void bury(int more);
    void recolourHint();
    void launch(); // Move this level into space, or back to a field
    void shine();  // Add a sun to a level in space, or take it away
    void go(int pages);
    void insert(bool copy); // Add a level after this one: a copy of it, or a blank one
    void discard();         // Delete this level
    void shift(int pages);  // Move this level
    void stir(Tile tile, int more); // Change how much of a tile there is in the mix
    // Scatter the mix over the field. Doing so again tries another pattern instead.
    void scatter();
    void undo();
    void redo();

    void enter(Entry what); // Start typing a name or hint
    void type(const char *letters);
    void rubOut();
    void finish(bool keep);

    Thing under(int x, int y) const;
    Spot where(Thing thing) const;

    Tool tool{Kind::Tile, Tile::Daisies};
    int8_t dx = 1, dy = 0; // The way the next can will roll
    std::string message;   // About the last thing that happened
    Entry entry = Entry::None;
    std::string typed;
    // About how many tiles in every 16 to scatter of each kind, on a field and in space.
    // The rest are plain grass or empty.
    int mix[int(Tile::Count)];
    Editor() : mix{0, 1, 1, 1, 1, 1} { mix[int(Tile::Stars)] = 4, mix[int(Tile::BrightStars)] = 1; }
    uint32_t luck = 1; // Decides the pattern

  private:
    struct State {
        Document document;
        int page = 0;
    };
    State now, before;
    std::vector<State> past, future;
    std::string path, saved; // The file, and what it holds
    bool changed = false, pressed = false, warned = false;
    bool scattered = false; // That was the last change
    Thing held;
    int lastX = 0, lastY = 0, offsetX = 0, offsetY = 0;

    Level &edited() { return now.document.pages[now.page].level; }
    void start() { before = now; }
    bool commit(); // Remember what start saw, if anything has changed since
    void paint(int x, int y);
    Thing add();
    void remove(Thing thing);
    void move(Thing thing, int x, int y);
};
} // namespace cow
