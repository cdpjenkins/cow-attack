#pragma once
#include "editor.hpp"
#include "game/movement.hpp"
#include "view/view.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <span>
#include <string>

// Draw the level editor with the game's own artwork: the field on one screen and the
// tools on another, of which only the left side is shown.
namespace cow {
constexpr int toolsWidth = 112;
constexpr int tilesAcross = toolsWidth / tileSize, thingSize = 28, thingsAcross = toolsWidth / thingSize;
constexpr int thingRow = 20; // Closer together, to fit them all in
constexpr Tile tilePalette[] = {
    Tile::Grass,   Tile(1),          Tile(2),         Tile(3),      Tile(4),      Tile::LastTuft,
    Tile::Daisies, Tile::Buttercups, Tile::Clover,    Tile::Blanket, Tile::PicnicCrumbs, Tile::Cheese,
    Tile::Straw,   Tile::Mud,        Tile::Ruts,      Tile::DeadGrass, Tile::Slab, Tile::Leaves,
    Tile::Triangles, Tile::Spiral,   Tile::Dust,      Tile::BluePanel, Tile::PurplePanel, Tile::TealPanel,
    Tile::Hedge,   Tile::ThickHedge};
static_assert(std::size(tilePalette) <= 4 * tilesAcross);
constexpr Tile skyPalette[] = {Tile::Void, Tile::Stars, Tile::BrightStars, Tile::MilkyWay,
                               Tile::BrightMilkyWay};
constexpr int thingsTop = 4 * tileSize;
constexpr Tool thingPalette[] = {
    {Kind::Cow},
    {Kind::Cat},
    {Kind::Calf},
    {Kind::Grass},
    {Kind::Tea},
    {Kind::Laser},
    {Kind::Foe, {}, FoeType::Stampeder},
    {Kind::Foe, {}, FoeType::Rustler},
    {Kind::Foe, {}, FoeType::Dog},
    {Kind::Foe, {}, FoeType::Snake},
    {Kind::Foe, {}, FoeType::Sheep},
    {Kind::Foe, {}, FoeType::Can},
    {Kind::Foe, {}, FoeType::Zombie},
    {Kind::Foe, {}, FoeType::ZombieCalf},
    {Kind::Foe, {}, FoeType::Rat},
    {Kind::Foe, {}, FoeType::BigRat},
    {Kind::Foe, {}, FoeType::GiantRat},
    {Kind::Foe, {}, FoeType::Shard}, // Leaves room below for the AI
    {Kind::Foe, {}, FoeType::Fragment}, // And this for the grinner
    {Kind::Foe, {}, FoeType::Triangle},
    {Kind::Foe, {}, FoeType::Mandelbrot},
    {Kind::Foe, {}, FoeType::AI},
    {Kind::Foe, {}, FoeType::Grinner}};
constexpr Tool spacePalette[] = {
    {Kind::Cow},
    {Kind::Calf},
    {Kind::Laser},
    {Kind::Foe, {}, FoeType::Pebble},
    {Kind::Foe, {}, FoeType::Boulder},
    {Kind::Foe, {}, FoeType::Asteroid},
    {Kind::Foe, {}, FoeType::SmallSaucer},
    {Kind::Foe, {}, FoeType::Saucer}};
// What there is to choose from depends on where the level is.
inline std::span<const Tile> tilesFor(const Level &level) {
    return level.space ? std::span<const Tile>(skyPalette) : tilePalette;
}
inline std::span<const Tool> thingsFor(const Level &level) {
    return level.space ? std::span<const Tool>(spacePalette) : thingPalette;
}
static_assert(thingsTop + (int(std::size(thingPalette)) + thingsAcross - 1) / thingsAcross * thingRow <= height);
constexpr const char *keys[] = {
    "LEFT BUTTON       PAINT   PLACE   DRAG",
    "RIGHT BUTTON      REMOVE A THING   PICK UP A TILE",
    "P                 PLAY THIS LEVEL   ESCAPE RETURNS",
    "E                 ESTIMATE HOW HARD IT IS",
    "D                 DANGER CIRCLES",
    "X                 INTO SPACE OR BACK TO A FIELD",
    "O                 ADD A SUN OR TAKE IT AWAY",
    "N                 NAME",
    "H                 HINT",
    "K                 COLOUR OF THE HINT",
    "R                 TURN A CAN",
    "MINUS PLUS        FEWER OR MORE BURIED ZOMBIES",
    "S                 SCATTER THE MIX OF TILES",
    "SHIFT CLICK       ADD A TILE TO THE MIX",
    "SHIFT RIGHT CLICK TAKE A TILE OUT OF THE MIX",
    "C                 16 OR 65536 COLOURS",
    "PAGE UP DOWN      ANOTHER LEVEL   SHIFT MOVES THIS ONE",
    "COMMAND N         NEW LEVEL",
    "COMMAND D         COPY THIS LEVEL",
    "COMMAND BACKSPACE DELETE THIS LEVEL",
    "COMMAND Z         UNDO   WITH SHIFT TO REDO",
    "COMMAND S         SAVE",
    "ESCAPE            QUIT",
    "CONTROL ALSO WORKS INSTEAD OF COMMAND"};

// The tile at a point of the tools' own field, or Count if there is none
inline Tile paletteTile(const Level &level, int x, int y) {
    if (x < 0 || y < 0 || x >= toolsWidth || y >= thingsTop)
        return Tile::Count;
    const int index = y / tileSize * tilesAcross + x / tileSize;
    const auto tiles = tilesFor(level);
    return index < int(tiles.size()) ? tiles[index] : Tile::Count;
}
// Choose the tool at a point of the tools' own field.
inline bool pickTool(Editor &editor, int x, int y) {
    if (x < 0 || y < 0 || x >= toolsWidth)
        return false;
    if (y < thingsTop) {
        const Tile tile = paletteTile(editor.level(), x, y);
        if (tile == Tile::Count)
            return false;
        editor.tool = {Kind::Tile, tile};
    } else {
        const int index = (y - thingsTop) / thingRow * thingsAcross + x / thingSize;
        const auto things = thingsFor(editor.level());
        if (index >= int(things.size()))
            return false;
        editor.tool = things[index];
    }
    editor.message.clear();
    return true;
}

template <int Colours> class EditorArt {
    Canvas<Colours> &canvas;
    Surface<Colours> &surface; // Its drawing functions are private to the canvas.

    void text(int x, int y, std::string words, Ink ink) {
        for (char &c : words)
            c = c >= 'a' && c <= 'z' ? char(c - 'a' + 'A') : c;
        const size_t room = (width - x) / 4;
        if (words.size() > room)
            words.resize(room);
        surface.text(x, y, words.c_str(), ink);
    }
    void outline(int x, int y, int w, int h, Ink ink) {
        surface.box(x, y, w, 1, ink);
        surface.box(x, y + h - 1, w, 1, ink);
        surface.box(x, y, 1, h, ink);
        surface.box(x + w - 1, y, 1, h, ink);
    }
    // A dotted circle on the field
    void ring(Spot centre, int radius, Ink ink) {
        const int dots = 2 * radius;
        for (int i = 0; i < dots; ++i) {
            const double angle = i * 6.283185307179586 / dots;
            const int x = centre.x + int(std::lround(radius * std::cos(angle)));
            const int y = centre.y + int(std::lround(radius * std::sin(angle)));
            if (x >= 0 && x < width && y >= 0 && y < height)
                surface.box(x, y + hud, 1, 1, ink);
        }
    }
    // Everything in its place, with nothing moving and no crosshair
    void show(uint16_t *memory, const Game &game) {
        canvas.init(memory);
        canvas.render(game);
        surface.box(0, 0, width, hud, Ink::Panel);
    }
    static void still(Game &game) {
        game.phase = Phase::Playing;
        game.aim = at(-100, -100);
        for (Foe &foe : game.foes)
            foe.waiting = false; // Show where the saucers will come in.
    }

  public:
    explicit EditorArt(Canvas<Colours> &where) : canvas(where), surface(where) {}

    void field(uint16_t *memory, const Editor &editor, int x, int y, bool help, bool danger = false) {
        const Level &level = editor.level();
        Game game;
        game.begin(level);
        still(game);
        show(memory, game);

        if (level.sun) {
            // Every orbit
            const auto circle = [&](Point p) {
                ring({width / 2, height / 2}, root(square(p - sunSpot)) / 16, Ink::Shadow);
            };
            circle(level.cow);
            for (int i = 0; i < level.calves; ++i)
                circle(level.herd[i]);
            for (int i = 0; i < level.foes; ++i)
                if (isRock(level.threats[i].type))
                    circle(level.threats[i].pos);
            if (danger)
                ring({width / 2, height / 2}, sunRadius + body, Ink::Coral);
        }
        // Mr Cow is hit when his middle crosses a circle.
        if (danger)
            for (int i = 0; i < level.foes; ++i) {
                const auto &foe = level.threats[i];
                const int contact = radius(foe.type) + body;
                if (foe.type == FoeType::Snake)
                    ring(foe.pos, strikeRange + contact, Ink::Gold);
                ring(foe.pos, contact, Ink::Coral);
            }

        const bool inside = x >= 0 && x < width && y >= 0 && y < height;
        if (inside && !help) {
            const auto thing = editor.tool.kind == Kind::Tile ? Editor::Thing{} : editor.under(x, y);
            if (thing) {
                const Spot spot = editor.where(thing);
                outline(std::max(0, spot.x - 11), spot.y + hud - 11, std::min(23, width - spot.x + 11), 23,
                        Ink::White);
            } else if (editor.tool.kind == Kind::Tile) {
                outline(x / tileSize * tileSize, y / tileSize * tileSize + hud, tileSize,
                        std::min(tileSize, height - y / tileSize * tileSize), Ink::White);
            }
        }

        text(4, 2, std::to_string(editor.page() + 1) + " OF " + std::to_string(editor.pages()), Ink::Mint);
        text(40, 2, level.name, Ink::White);
        if (level.buried)
            text(160, 2, std::to_string(level.buried) + " BURIED", Ink::Violet);
        if (editor.unsaved())
            text(214, 2, "NOT SAVED", Ink::Gold);
        if (inside)
            text(272, 2, std::to_string(x) + "  " + std::to_string(y), Ink::White);
        const char *problem = flaw(level);
        if (editor.entry != Editor::Entry::None)
            text(4, 9, std::string(editor.entry == Editor::Entry::Name ? "NAME   " : "HINT   ") + editor.typed,
                 Ink::Gold);
        else if (!editor.message.empty())
            text(4, 9, editor.message, Ink::Gold);
        else if (problem)
            text(4, 9, problem, Ink::Coral);
        else
            text(4, 9, "READY TO PLAY", Ink::Mint);
        // Show where the next letter goes.
        if (editor.entry != Editor::Entry::None)
            surface.box(32 + 4 * int(editor.typed.size()), 9, 1, 5, Ink::White);

        if (help) {
            constexpr int rows = int(std::size(keys)), left = 40, top = 20, line = 7;
            static_assert(top + line * rows + 11 <= height + hud);
            outline(left - 1, top - 1, width - 2 * left + 2, line * rows + 12, Ink::Mint);
            surface.box(left, top, width - 2 * left, line * rows + 10, Ink::Panel);
            for (int i = 0; i < rows; ++i)
                text(left + 8, top + 6 + line * i, keys[i], Ink::White);
        }
    }

    void tools(uint16_t *memory, const Editor &editor) {
        const auto tiles = tilesFor(editor.level());
        const auto things = thingsFor(editor.level());
        Level level;
        level.space = editor.level().space;
        if (level.space)
            std::fill(std::begin(level.field.tiles), std::end(level.field.tiles), Tile::Void);
        for (int i = 0; i < int(tiles.size()); ++i)
            level.field.tiles[i / tilesAcross * tileColumns + i % tilesAcross] = tiles[i];
        for (int i = 0; i < int(things.size()); ++i) {
            const Tool &tool = things[i];
            const Spot spot{int16_t(i % thingsAcross * thingSize + thingSize / 2),
                            int16_t(thingsTop + i / thingsAcross * thingRow + thingRow / 2)};
            switch (tool.kind) {
            case Kind::Cow:
                level.cow = spot;
                break;
            case Kind::Cat:
                level.cat = spot;
                break;
            case Kind::Calf:
                level.herd[level.calves++] = spot;
                break;
            case Kind::Grass:
                level.grass = spot;
                break;
            case Kind::Tea:
                level.tea = spot;
                break;
            case Kind::Laser:
                level.laser = spot;
                break;
            default:
                level.threats[level.foes++] = {tool.foe, spot, editor.dx, editor.dy};
            }
        }
        Game game;
        game.begin(level);
        still(game);
        // Otherwise the Rustler and the dog would mark the calf as their target.
        for (Foe &foe : game.foes)
            foe.fleeing = true;
        show(memory, game);
        // How much of each tile is in the mix
        for (int i = 0; i < int(tiles.size()); ++i)
            if (const int amount = editor.mix[int(tiles[i])]) {
                const std::string digits = std::to_string(amount);
                const int across = 4 * int(digits.size()) + 1;
                const int right = (i % tilesAcross + 1) * tileSize, bottom = hud + (i / tilesAcross + 1) * tileSize;
                surface.box(right - across, bottom - 7, across, 7, Ink::Panel);
                text(right - across + 1, bottom - 6, digits, Ink::White);
            }
        if (!suits(editor.tool, level.space)) {
            // It was chosen for another level.
        } else if (editor.tool.kind == Kind::Tile) {
            const int i = int(std::find(tiles.begin(), tiles.end(), editor.tool.tile) - tiles.begin());
            outline(i % tilesAcross * tileSize, hud + i / tilesAcross * tileSize, tileSize, tileSize,
                    Ink::Mint);
        } else {
            const int i = int(std::find(things.begin(), things.end(), editor.tool) - things.begin());
            outline(i % thingsAcross * thingSize, hud + thingsTop + i / thingsAcross * thingRow, thingSize,
                    thingRow, Ink::Mint);
        }
        text(4, 2, nameOf(editor.tool), Ink::Gold);
        text(4, 9, "SLASH SHOWS THE KEYS", Ink::Mint);
    }
};
} // namespace cow
