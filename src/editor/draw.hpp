#pragma once
#include "editor.hpp"
#include "view/view.hpp"
#include <algorithm>
#include <iterator>
#include <string>

// Draw the level editor with the game's own artwork: the field on one screen and the
// tools on another, of which only the left side is shown.
namespace cow {
constexpr int toolsWidth = 96;
constexpr int tilesAcross = toolsWidth / tileSize, thingSize = 24, thingsAcross = toolsWidth / thingSize;
constexpr Tile tilePalette[] = {
    Tile::Grass,   Tile(1),          Tile(2),         Tile(3),      Tile(4),      Tile::LastTuft,
    Tile::Daisies, Tile::Buttercups, Tile::Clover,    Tile::Blanket, Tile::PicnicCrumbs, Tile::Cheese,
    Tile::Straw,   Tile::Mud,        Tile::Ruts,      Tile::DeadGrass, Tile::Slab, Tile::Leaves,
    Tile::Triangles, Tile::Spiral,   Tile::Dust,      Tile::Hedge,  Tile::ThickHedge};
constexpr int thingsTop = 4 * tileSize;
constexpr Tool thingPalette[] = {
    {Kind::Cow},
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
    {Kind::Foe, {}, FoeType::Triangle},
    {Kind::Foe, {}, FoeType::Fragment},
    {Kind::Foe, {}, FoeType::Shard},
    {Kind::Foe, {}, FoeType::Mandelbrot}};
constexpr const char *keys[] = {
    "LEFT BUTTON    PAINT   PLACE   DRAG",
    "RIGHT BUTTON   REMOVE A THING   PICK UP A TILE",
    "P              PLAY THIS LEVEL   ESCAPE RETURNS",
    "N              NAME",
    "H              HINT",
    "K              COLOUR OF THE HINT",
    "R              TURN A CAN",
    "MINUS PLUS     FEWER OR MORE BURIED ZOMBIES",
    "PAGE UP DOWN   ANOTHER LEVEL",
    "C              16 OR 65536 COLOURS",
    "COMMAND Z      UNDO   WITH SHIFT TO REDO",
    "COMMAND S      SAVE",
    "ESCAPE         QUIT",
    "",
    "USE CONTROL INSTEAD OF COMMAND IF YOU PREFER"};

// Choose the tool at a point of the tools' own field.
inline bool pickTool(Editor &editor, int x, int y) {
    if (x < 0 || y < 0 || x >= toolsWidth)
        return false;
    if (y < thingsTop) {
        const int index = y / tileSize * tilesAcross + x / tileSize;
        if (index >= int(std::size(tilePalette)))
            return false;
        editor.tool = {Kind::Tile, tilePalette[index]};
    } else {
        const int index = (y - thingsTop) / thingSize * thingsAcross + x / thingSize;
        if (index >= int(std::size(thingPalette)))
            return false;
        editor.tool = thingPalette[index];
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
    // Everything in its place, with nothing moving and no crosshair
    void show(uint16_t *memory, const Game &game) {
        canvas.init(memory);
        canvas.render(game);
        surface.box(0, 0, width, hud, Ink::Panel);
    }
    static void still(Game &game) {
        game.phase = Phase::Playing;
        game.aim = at(-100, -100);
    }

  public:
    explicit EditorArt(Canvas<Colours> &where) : canvas(where), surface(where) {}

    void field(uint16_t *memory, const Editor &editor, int x, int y, bool help) {
        const Level &level = editor.level();
        Game game;
        game.begin(level);
        still(game);
        show(memory, game);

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
            constexpr int rows = int(std::size(keys)), left = 56, top = 40;
            outline(left - 1, top - 1, width - 2 * left + 2, 8 * rows + 14, Ink::Mint);
            surface.box(left, top, width - 2 * left, 8 * rows + 12, Ink::Panel);
            for (int i = 0; i < rows; ++i)
                text(left + 8, top + 8 + 8 * i, keys[i], Ink::White);
        }
    }

    void tools(uint16_t *memory, const Editor &editor) {
        Level level;
        for (int i = 0; i < int(std::size(tilePalette)); ++i)
            level.field.tiles[i / tilesAcross * tileColumns + i % tilesAcross] = tilePalette[i];
        for (int i = 0; i < int(std::size(thingPalette)); ++i) {
            const Tool &tool = thingPalette[i];
            const Spot spot{int16_t(i % thingsAcross * thingSize + thingSize / 2),
                            int16_t(thingsTop + i / thingsAcross * thingSize + thingSize / 2)};
            switch (tool.kind) {
            case Kind::Cow:
                level.cow = spot;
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
        const auto tile = std::find(std::begin(tilePalette), std::end(tilePalette), editor.tool.tile);
        if (editor.tool.kind == Kind::Tile) {
            const int i = int(tile - tilePalette);
            outline(i % tilesAcross * tileSize, hud + i / tilesAcross * tileSize, tileSize, tileSize,
                    Ink::Mint);
        } else {
            const int i = int(std::find(std::begin(thingPalette), std::end(thingPalette), editor.tool) -
                              thingPalette);
            outline(i % thingsAcross * thingSize, hud + thingsTop + i / thingsAcross * thingSize, thingSize,
                    thingSize, Ink::Mint);
        }
        text(4, 2, nameOf(editor.tool), Ink::Gold);
        text(4, 9, "SLASH SHOWS THE KEYS", Ink::Mint);
    }
};
} // namespace cow
