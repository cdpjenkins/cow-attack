// The level file reader: the standard levels, one of each mistake, and files damaged at random.
#include "game/level.hpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
using namespace cow;
static bool ok = true;
#define CHECK(x)                                                                                   \
    if (!(x)) {                                                                                    \
        std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x);                                \
        ok = false;                                                                                \
    }
static std::string replaced(std::string text, std::string_view from, std::string_view to) {
    const auto at = text.find(from);
    if (at == text.npos)
        std::fprintf(stderr, "The test level has no \"%s\"\n", std::string(from).c_str()), ok = false;
    else
        text.replace(at, from.size(), to);
    return text;
}
static const std::string row = "#..................#\n", edge = "####################\n";
static std::string field() {
    std::string map = edge;
    for (int i = 0; i < 10; ++i)
        map += row;
    return map + edge;
}
static const std::string plain = "cow-attack-levels 1\nlevel Test 1\nhint Try this\nmap\n" + field() +
                                 "cow 160 92\ncalf 60 60\ndog 250 60\nend\n";
static Fault choose(const std::string &text) { return cow::choose(text.data(), text.size()); }
static void refuse(const std::string &text, int line, std::string_view message) {
    const Fault fault = choose(text);
    if (!fault || fault.line != line || message != fault.message) {
        std::fprintf(stderr, "Expected line %d: %s\n     Got line %d: %s\n", line,
                     std::string(message).c_str(), fault.line, fault ? fault.message : "nothing wrong");
        ok = false;
    }
    // The standard levels are back.
    CHECK(Game::levelCount() == 16);
}
static void change(std::string_view from, std::string_view to, int line, std::string_view message) {
    refuse(replaced(plain, from, to), line, message);
}
static void standardLevels(const std::string &text) {
    CHECK(Game::levelCount() == 16);
    CHECK(std::string_view(levels().levels[0].name) == "Home Field");
    CHECK(std::string_view(levels().levels[15].name) == "Final Iteration");
    static LevelSet set;
    CHECK(!read(text.data(), text.size(), set) && set.count == 16);
    for (int i = 0; i < set.count; ++i)
        CHECK(!flaw(set.levels[i]));
}
static void ownLevels() {
    // Comments, blank lines, tabs, Windows line ends and a byte order mark are all fine.
    std::string text = replaced(plain, "cow 160 92\n",
                                "# Mr Cow\r\n\r\n\tcow  100\t80 \r\ntea 40 40\nlaser 50 90\ngrass 90 150\n"
                                "can 200 150 up\nhint-colour violet\nburied 3\n");
    text = "\xef\xbb\xbf" + replaced(text, "#..................#", "#d................d#");
    text += replaced(plain.substr(plain.find("level T")), "#..................#\n#..................#",
                     "#..................#\n#.C..............C.#");
    CHECK(!choose(text));
    CHECK(Game::levelCount() == 2);
    Game g(1);
    CHECK(g.player.x == 100 * scale && g.player.y == 80 * scale);
    CHECK(g.cup.available && g.grass.available && g.pickup.available() && g.buried == 3);
    CHECK(g.enemies() == 5 && g.exposed() == 1 && !g.cheeseCount);
    CHECK(g.foes[0].type == FoeType::Can && g.foes[0].velocity.y < 0 && !g.foes[0].velocity.x);
    CHECK(g.field.tiles[21] == Tile::Daisies && levels().levels[0].hintColour == HintColour::Violet);
    g.level = 1;
    g.load();
    CHECK(g.cheeseCount == 2 && g.cheeses[1].tile == 57 && g.foes[0].type == FoeType::Dog);
    // Clearing the last of them wins, however many there are.
    g.tick({.enter = true});
    for (auto &f : g.foes)
        f.alive = false;
    for (auto &c : g.calves)
        c.alive = false;
    g.tick({});
    CHECK(g.phase == Phase::Victory);
}
static void mistakes() {
    refuse("", 0, "This is not a file of levels for this version of Cow Attack");
    refuse("cow-attack-levels 2\n", 1, "This is not a file of levels for this version of Cow Attack");
    refuse("cow-attack-levels 1\n\n", 2, "There are no levels in this file");
    refuse(plain + "hello\n", 21, "This is not part of a level");
    change("Test 1", "Test, 1", 2, "Names and hints can only use letters, digits, spaces and - . ' ! ?");
    change("Test 1", "", 2, "Some text is missing");
    change("Test 1", "A name that has too many letters in it", 2, "A name can have at most 28 characters");
    change("hint Try", "hint 0123456789012345678901234567890123456789 Try", 3,
           "A hint can have at most 45 characters");
    change("hint Try this", "hint Try\nhint this", 4, "The level already has one of these");
    change("hint Try this", "hint-colour pink", 3, "A hint can be gold, white or violet");
    change("#..................#", "#.................#", 6,
           "Each of the 12 rows of a map needs 20 characters");
    change("#..................#", "#........?.........#", 6, "There is no tile with this letter");
    change("#..................#", "#........ .........#", 6, "There is no tile with this letter");
    change("#..................#\n", "#..CCCCCCC.........#\n", 6,
           "A level can have at most six pieces of cheese");
    change("dog", "fox", 19, "The game does not know this word");
    change("cow 160 92", "cow 160", 17, "A number is missing");
    change("cow 160 92", "cow 160 92 1", 17, "There is something extra on this line");
    change("cow 160 92", "cow -4 92", 17, "This should be a whole number");
    change("cow 160 92", "cow 160 184", 17, "This number is too big");
    change("cow 160 92", "cow 99999999999999999999 92", 17, "This number is too big");
    change("cow 160 92", "cow 0 0", 17, "Nothing can start in the corner");
    change("cow 160 92", "cow 160 92\ncow 150 92", 18, "The level already has one of these");
    change("dog 250 60", "can 250 60", 19, "A can needs a direction: left, right, up or down");
    change("dog 250 60", "buried 61", 19, "This number is too big");
    change("end\n", "", 19, "The file stops before the end of this level");
    change("end\n", "level Next\n", 20, "The game does not know this word");
    refuse(replaced(plain, "map\n" + field(), ""), 7, "This level has no map");
    refuse(plain.substr(0, plain.find("cow 160") - 30), 15,
           "Each of the 12 rows of a map needs 20 characters");
    refuse(replaced(plain, "Try this", std::string(200, 'x')), 3, "This line is too long");
    std::string many = "cow-attack-levels 1\n";
    for (int i = 0; i < 33; ++i)
        many += plain.substr(plain.find("level T"));
    refuse(many, 2 + 32 * 19, "A file can have at most 32 levels");
    many = plain;
    for (int i = 0; i < 8; ++i)
        many = replaced(many, "calf", "calf 60 60\ncalf");
    refuse(many, 26, "A level can have at most 8 calves");

    // A level that makes sense but cannot be played names the line where it starts.
    change("cow 160 92\n", "", 2, "Mr Cow has nowhere to start");
    change("calf 60 60\n", "", 2, "There are no calves");
    change("dog 250 60\n", "", 2, "There are no foes");
    change("#..................#", "...................#", 2,
           "There is a gap in the hedge around the field");
    change("#..................#", "#.......#..........#", 2, "There is a hedge inside the field");
    change("#..................#", "#.......C..........#", 2, "There is cheese beside a hedge");
    change("cow 160 92", "cow 23 92", 2, "Mr Cow starts in a hedge");
    change("calf 60 60", "calf 60 173", 2, "A calf starts in a hedge");
    change("cow 160 92", "cow 160 92\ncat 20 92", 2, "Mr Cat starts in a hedge");
    change("cow 160 92", "cow 160 92\ncat 245 60", 2, "A foe starts on top of Mr Cat");
    change("cow 160 92", "cow 160 92\ncat 60 92\ncat 60 99", 19, "The level already has one of these");
    change("dog 250 60", "dog 299 60", 2, "A foe starts in a hedge");
    change("dog 250 60", "dog 165 92", 2, "A foe starts on top of Mr Cow");
    change("dog 250 60", "dog 250 60\ntea 10 60", 2, "The grass, tea or laser is in a hedge");
    many = plain;
    for (int i = 0; i < 5; ++i)
        many = replaced(many, "dog", "sheep 250 100\ndog");
    refuse(many, 2, "A level can have at most four sheep");
    change("dog 250 60", "ai 250 60\nai 250 140", 2, "A level can have at most one AI");
    change("dog 250 60", "ai 250 60\nsheep 250 140", 2, "A level with an AI cannot have sheep");
    change("dog 250 60", "grenade 250 60", 19, "The game does not know this word");
    many = plain;
    for (int i = 0; i < 4; ++i)
        many = replaced(many, "dog", "triangle 250 100\ndog");
    refuse(many, 2, "There are too many foes, counting those that would appear later");
}
// Whatever is in a file, the reader must stay within its limits, and any level that it
// accepts must be playable.
static void damage(const std::string &standard) {
    uint32_t state = 7;
    auto roll = [&](uint32_t sides) {
        state = state * 1664525 + 1013904223;
        return (state >> 8) % sides;
    };
    const char *words[] = {"zombie 50 50\n", "zombiecalf 90 50\n", "shard 200 60\n", "giantrat 60 90\n",
                           "bigrat 250 90\n", "rat 80 120\n", "buried 60\n", "sheep 40 40\n",
                           "triangle 60 60\n", "end\n", "level X\n", "map\n", "calf 40 90\n",
                           "mandelbrot 270 140\n", "can 200 40 left\n", "snake 100 100\n", "tea 90 90\n",
                           "ai 280 90\n", "ai 40 140\n"};
    int accepted = 0;
    for (int trial = 0; trial < 10000; ++trial) {
        const int from = standard.find("level ", roll(standard.size() - 600));
        std::string text = "cow-attack-levels 1\n" + standard.substr(from, 300 + roll(900));
        for (int edits = roll(4) + 1; edits-- && text.size() > 100;) {
            const int place = 20 + roll(text.size() - 20);
            switch (roll(10)) {
            case 0: text[place] = char(roll(256)); break;
            case 1: text.erase(place, 1 + roll(40)); break;
            case 2: text.insert(place, 1, char(' ' + roll(95))); break;
            case 3: text.resize(place + 1); break;
            default: // Add something to a level that may well be sound otherwise.
                if (const auto end = text.find("end\n", place); end != text.npos)
                    text.insert(end, words[roll(sizeof words / sizeof *words)]);
            }
        }
        if (roll(2))
            text = text.substr(0, text.rfind("end\n") == text.npos ? text.size() : text.rfind("end\n") + 4);
        if (choose(text))
            continue;
        ++accepted;
        Game g(trial + 1);
        g.level = roll(Game::levelCount());
        g.load();
        for (int tick = 0; tick < 250; ++tick) {
            g.tick({.dx = int(roll(3)) - 1, .dy = int(roll(3)) - 1, .aim = at(roll(320), roll(184)),
                    .fire = roll(2) == 0, .enter = true});
            CHECK(g.level < Game::levelCount());
        }
    }
    CHECK(accepted > 1000);
}
int main(int argc, char **argv) {
    std::ifstream file(argc > 1 ? argv[1] : "assets/levels/standard.txt");
    std::stringstream standard;
    standard << file.rdbuf();
    standardLevels(standard.str());
    ownLevels();
    mistakes();
    damage(standard.str());
    return ok ? 0 : 1;
}
