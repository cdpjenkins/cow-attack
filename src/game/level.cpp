#include "level.hpp"
#include "movement.hpp"
#include <initializer_list>
#include <string.h>

namespace cow {
namespace {
const char standard[] =
#include "levels.inc"
    ;
// One letter for each tile, in the order of Tile. Only whole cheeses can be placed.
constexpr char tileLetters[] = ".,;:'`C   #%dbckpsmrgxltou123-+*~=                    ";
static_assert(sizeof tileLetters == int(Tile::Count) + 1);
// The tile for each character, or Count if there is none. Searching the letters for every
// tile took an STE a third of the time it needs to read a file.
struct TileTable {
    Tile of[256];
    constexpr TileTable() {
        for (Tile &tile : of)
            tile = Tile::Count;
        for (int i = 0; i < int(Tile::Count); ++i)
            if (tileLetters[i] != ' ')
                of[uint8_t(tileLetters[i])] = Tile(i);
    }
};
constexpr TileTable tileTable;
constexpr const char *foeNames[] = {"stampeder", "rustler", "dog",      "snake",    "sheep",
                                    "mandelbrot", "can",    "zombie",   "zombiecalf", "rat",
                                    "bigrat",    "giantrat", "ai",         "grenade", "asteroid", "boulder", "pebble",
                                    "grinner",   "saucer",   "smallsaucer", "triangle", "fragment",   "shard"};
static_assert(sizeof foeNames / sizeof *foeNames == int(FoeType::Shard) + 1);
struct Direction {
    const char *name;
    int8_t dx, dy;
};
constexpr Direction directions[] = {{"left", -1, 0}, {"right", 1, 0}, {"up", 0, -1}, {"down", 0, 1}};
constexpr const char *colourNames[] = {"gold", "white", "violet"};

bool same(const char *a, const char *b) { return !strcmp(a, b); }

class Reader {
    const char *next, *const end;
    char line[128], *rest = line;
    const char *message = nullptr;
    int lineNumber = 0;

    void fail(const char *why) {
        if (!message)
            message = why;
    }
    // Copy the next line without the space around it.
    bool advance() {
        if (message || next == end)
            return false;
        ++lineNumber;
        int length = 0;
        for (; next != end && *next != '\n'; ++next) {
            const char c = *next == '\t' || *next == '\r' || !*next ? ' ' : *next;
            if (!length && c == ' ')
                continue;
            if (length < int(sizeof line) - 1)
                line[length++] = c;
            else if (c != ' ' && *line != '#')
                fail("This line is too long");
        }
        if (next != end)
            ++next;
        while (length && line[length - 1] == ' ')
            --length;
        line[length] = 0;
        rest = line;
        return true;
    }
    // Cut the next word off the rest of the line. It is empty at the end.
    const char *word() {
        const char *start = rest;
        while (*rest && *rest != ' ')
            ++rest;
        if (*rest)
            *rest++ = 0;
        while (*rest == ' ')
            ++rest;
        return start;
    }
    int number(int most) {
        const char *digits = word();
        int value = 0;
        if (!*digits)
            fail("A number is missing");
        for (; *digits; ++digits) {
            if (*digits < '0' || *digits > '9') {
                fail("This should be a whole number");
                return 0;
            }
            value = times(value, 10) + *digits - '0';
            if (value > most) {
                fail("This number is too big");
                return 0;
            }
        }
        return value;
    }
    Spot spot() {
        const int x = number(width - 1), y = number(height - 1);
        if (!x && !y)
            fail("Nothing can start in the corner");
        return {int16_t(x), int16_t(y)};
    }
    // Copy the rest of the line, which must suit the game's font.
    void words(char *to, int most, const char *tooLong) {
        if (!*rest)
            fail("Some text is missing");
        for (; *rest; ++rest) {
            const char c = *rest;
            if (!legible(c))
                return fail("Names and hints can only use letters, digits, spaces and - . ' ! ?");
            if (!most--)
                return fail(tooLong);
            *to++ = c;
        }
        *to = 0;
    }
    void once(bool alreadySet) {
        if (alreadySet)
            fail("The level already has one of these");
    }
    void map(Level &level) {
        level.cheeses = 0;
        for (int row = 0; row < tileRows; ++row) {
            if (!advance())
                return fail("The map stops too soon");
            if (strlen(line) != tileColumns)
                return fail("Each of the 12 rows of a map needs 20 characters");
            for (int column = 0; column < tileColumns; ++column) {
                const Tile tile = tileTable.of[uint8_t(line[column])];
                if (tile == Tile::Count)
                    return fail("There is no tile with this letter");
                const int index = times(row, tileColumns) + column;
                level.field.tiles[index] = tile;
                if (tile == Tile::Cheese) {
                    if (level.cheeses == maxCheeses)
                        return fail("A level can have at most six pieces of cheese");
                    level.cheese[level.cheeses++] = index;
                }
            }
        }
        rest = line + strlen(line);
    }
    void threat(Level &level, const char *name) {
        int type = 0;
        while (type <= int(FoeType::Shard) && !same(foeNames[type], name))
            ++type;
        // Only the AI can make a grenade.
        if (type > int(FoeType::Shard) || type == int(FoeType::Grenade))
            return fail("The game does not know this word");
        if (level.foes == maxFoes)
            return fail("A level can have at most 32 foes");
        auto &start = level.threats[level.foes++];
        start = {FoeType(type), spot(), 0, 0};
        if (start.type != FoeType::Can)
            return;
        const char *way = word();
        for (const auto &direction : directions)
            if (same(direction.name, way)) {
                start.dx = direction.dx;
                start.dy = direction.dy;
                return;
            }
        fail("A can needs a direction: left, right, up or down");
    }
    void body(Level &level) {
        bool mapped = false, coloured = false;
        while (advance()) {
            if (!*line || *line == '#')
                continue;
            const char *key = word();
            if (same(key, "end")) {
                if (!mapped)
                    fail("This level has no map");
                if (*rest)
                    fail("There is something extra on this line");
                return;
            }
            if (same(key, "hint")) {
                once(*level.hint);
                words(level.hint, Level::longestHint, "A hint can have at most 45 characters");
            } else if (same(key, "hint-colour")) {
                once(coloured);
                coloured = true;
                const char *name = word();
                int colour = 0;
                while (colour < 3 && !same(colourNames[colour], name))
                    ++colour;
                if (colour == 3)
                    fail("A hint can be gold, white or violet");
                else
                    level.hintColour = HintColour(colour);
            } else if (same(key, "map")) {
                once(mapped);
                mapped = true;
                if (*rest)
                    fail("The map starts on the next line");
                else
                    map(level);
            } else if (same(key, "cow")) {
                once(bool(level.cow));
                level.cow = spot();
            } else if (same(key, "cat")) {
                once(bool(level.cat));
                level.cat = spot();
            } else if (same(key, "grass")) {
                once(bool(level.grass));
                level.grass = spot();
            } else if (same(key, "tea")) {
                once(bool(level.tea));
                level.tea = spot();
            } else if (same(key, "laser")) {
                once(bool(level.laser));
                level.laser = spot();
            } else if (same(key, "space")) {
                once(level.space);
                level.space = true;
            } else if (same(key, "sun")) {
                once(level.sun);
                level.sun = true;
            } else if (same(key, "buried")) {
                once(level.buried);
                level.buried = number(mostBuried);
            } else if (same(key, "calf")) {
                if (level.calves == maxCalves)
                    fail("A level can have at most 8 calves");
                else
                    level.herd[level.calves++] = spot();
            } else {
                threat(level, key);
            }
            if (*rest)
                fail("There is something extra on this line");
        }
        fail("The file stops before the end of this level");
    }

  public:
    Reader(const char *text, long length) : next(text), end(text + length) {}
    Fault read(LevelSet &set) {
        set.count = 0;
        // Some text editors start a file with an invisible mark.
        if (end - next >= 3 && !memcmp(next, "\xef\xbb\xbf", 3))
            next += 3;
        if (!advance() || !same(line, "cow-attack-levels 1"))
            fail("This is not a file of levels for this version of Cow Attack");
        while (advance()) {
            if (!*line || *line == '#')
                continue;
            if (!same(word(), "level")) {
                fail("This is not part of a level");
                break;
            }
            if (set.count == maxLevels) {
                fail("A file can have at most 32 levels");
                break;
            }
            Level &level = set.levels[set.count];
            level = {};
            level.line = lineNumber;
            words(level.name, Level::longestName, "A name can have at most 28 characters");
            body(level);
            if (!message)
                ++set.count;
        }
        if (!set.count)
            fail("There are no levels in this file");
        return {message, lineNumber};
    }
};
bool blocked(const Level &level, Point p, int radius) {
    return !level.space && (blockedAcross(p.x, radius) || blockedDown(p.y, radius));
}
LevelSet chosen;
} // namespace

bool legible(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == ' ' ||
           c == '-' || c == '.' || c == '\'' || c == '!' || c == '?';
}
const char *nameOf(FoeType type) { return foeNames[int(type)]; }
const char *nameOf(HintColour colour) { return colourNames[int(colour)]; }
char letterOf(Tile tile) { return tileLetters[int(tile)]; }
Fault read(const char *text, long length, LevelSet &set) { return Reader(text, length).read(set); }

const char *flaw(const Level &level) {
    if (!level.cow)
        return "Mr Cow has nowhere to start";
    if (!level.calves)
        return "There are no calves";
    if (!level.foes && !level.buried)
        return "There are no foes";
    const Tile *tile = level.field.tiles;
    for (int row = 0; row < tileRows; ++row)
        for (int column = 0; column < tileColumns; ++column, ++tile) {
            const bool edge = !row || row == tileRows - 1 || !column || column == tileColumns - 1;
            if (level.space) {
                if (solid(*tile) || edible(*tile))
                    return "There can be no hedges or cheese in space";
                continue;
            }
            if (edge && !solid(*tile))
                return "There is a gap in the hedge around the field";
            // Foes cannot find a way round one yet.
            if (!edge && solid(*tile))
                return "There is a hedge inside the field";
            // Leave a rat room to grow whichever side of the cheese it eats from.
            if (*tile == Tile::Cheese &&
                (row < 2 || row > tileRows - 3 || column < 2 || column > tileColumns - 3))
                return "There is cheese beside a hedge";
        }
    if (blocked(level, level.cow, bigBody))
        return "Mr Cow starts in a hedge";
    if (level.cat && level.space)
        return "Mr Cat cannot go into space";
    if (level.cat && blocked(level, level.cat, catBody))
        return "Mr Cat starts in a hedge";
    for (int i = 0; i < level.calves; ++i)
        if (blocked(level, level.herd[i], calfRadius))
            return "A calf starts in a hedge";
    for (const Spot &treat : {level.grass, level.tea, level.laser})
        if (treat && blocked(level, treat, treatRadius))
            return "The grass, tea or laser is in a hedge";
    if (level.space && (level.grass || level.tea))
        return "Grass and tea need the ground beneath them";
    if (level.sun) {
        if (!level.space)
            return "Only a level in space can have a sun";
        // Everything must fit on the screen all the way round.
        bool close = false, far = false;
        const auto place = [&](Point p, int radius) {
            constexpr int gap = 4;
            close |= burns(p, radius + gap);
            far |= !touches(p, sunSpot, height / 2 - radius);
        };
        place(level.cow, body);
        for (int i = 0; i < level.calves; ++i)
            place(level.herd[i], calfRadius);
        for (int i = 0; i < level.foes; ++i)
            if (isRock(level.threats[i].type))
                place(level.threats[i].pos, radius(level.threats[i].type));
        if (close || (level.laser && burns(level.laser, treatRadius)))
            return "Something starts too close to the sun";
        if (far)
            return "Something starts too far from the sun to go round it";
    }
    int sheep = 0, robots = 0, most = 0;
    bool zombies = level.buried;
    for (int i = 0; i < level.foes; ++i) {
        const auto &foe = level.threats[i];
        if (spaceborne(foe.type) != level.space)
            return level.space ? "Only asteroids and saucers can be in space"
                               : "Asteroids and saucers can only be in space";
        if (blocked(level, foe.pos, radius(foe.type)))
            return "A foe starts in a hedge";
        // Saucers come in from the side.
        if (!isSaucer(foe.type) && touches(foe.pos, level.cow, radius(foe.type) + body))
            return "A foe starts on top of Mr Cow";
        if (level.cat && touches(foe.pos, level.cat, radius(foe.type) + catBody))
            return "A foe starts on top of Mr Cat";
        sheep += foe.type == FoeType::Sheep;
        robots += foe.type == FoeType::AI;
        most += offspring(foe.type);
        zombies |= foe.type == FoeType::Zombie || foe.type == FoeType::ZombieCalf;
    }
    if (sheep * shrapnelPieces > maxShrapnel)
        return "A level can have at most four sheep";
    // Their explosions share the same shrapnel.
    if (robots > 1)
        return "A level can have at most one AI";
    if (robots && sheep)
        return "A level with an AI cannot have sheep";
    // Leave room for every shard, zombie and bitten calf, and for the last blast.
    if (level.space && level.buried)
        return "Zombies cannot be buried in space";
    if (level.buried)
        most += maxCrowd;
    if (zombies)
        most += level.calves;
    if (most >= maxFoes)
        return "There are too many foes, counting those that would appear later";
    return nullptr;
}
const LevelSet &levels() {
    if (!chosen.count)
        read(standard, sizeof standard - 1, chosen);
    return chosen;
}
int levelNamed(const char *name) {
    int i = levels().count - 1;
    while (i && !same(levels().levels[i].name, name))
        --i;
    return i;
}
Fault choose(const char *text, long length) {
    Fault fault = read(text, length, chosen);
    for (int i = 0; i < chosen.count && !fault; ++i)
        fault = {flaw(chosen.levels[i]), chosen.levels[i].line};
    if (fault)
        chosen.count = 0;
    return fault;
}
} // namespace cow
