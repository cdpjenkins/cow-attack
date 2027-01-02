// The level editor without its window: files, tools, undoing and saving.
#include "editor/draw.hpp"
#include "editor/trial.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
using namespace cow;
static bool ok = true;
#define CHECK(x)                                                                                   \
    if (!(x)) {                                                                                    \
        std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x);                                \
        ok = false;                                                                                \
    }
static std::filesystem::path folder;
static std::string load(const std::filesystem::path &path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}
static std::string store(const std::string &text) {
    const auto path = folder / "levels.txt";
    std::ofstream(path, std::ios::binary) << text;
    return path.string();
}
static bool has(const std::string &text, const std::string &part) { return text.find(part) != text.npos; }
static void click(Editor &editor, int x, int y, bool right = false) {
    editor.press(x, y, right);
    editor.release();
}

static void files(const std::string &standard) {
    // Each standard level is written just as it stands in the file.
    Document document;
    CHECK(!parse(standard, document) && document.pages.size() == 21);
    CHECK(document.text() == standard);
    for (const Page &page : document.pages)
        CHECK(page.source == page.clean);

    // Odd spacing, comments and line ends survive in levels that have not changed.
    std::string odd = "\xef\xbb\xbf" "cow-attack-levels 1\r\n# About\r\n\r\n  level   One\r\n# Inside\r\nmap\r\n";
    const std::string edge(20, '#');
    std::string map = edge + "\r\n";
    for (int i = 0; i < 10; ++i)
        map += "#..................#\r\n";
    map += edge + "\r\n";
    odd += map + "\tcow 90   90\r\ncalf 50 50\r\ndog 200 50\r\nend\r\n\r\n# Between\r\nlevel Two\r\nmap\r\n" + map +
           "cow 90 90\r\n  end\r\n# After\r\nlevel Three\r\nmap\r\n" + map + "end";
    Editor editor;
    CHECK(editor.open(store(odd)) && editor.text() == odd && !editor.unsaved() && editor.pages() == 3);
    CHECK(flaw(editor.level()) == nullptr);
    editor.tool = {Kind::Calf};
    click(editor, 100, 120);
    CHECK(editor.unsaved() && editor.level().calves == 2);
    std::string text = editor.text();
    // Only the first level is written afresh, with its comment and the same line ends.
    CHECK(has(text, "\r\n\r\nlevel One\r\n# Inside\r\nmap\r\n") && has(text, "\r\ncow 90 90\r\ncalf 50 50\r\n"));
    CHECK(has(text, "calf 100 120\r\ndog 200 50\r\nend\r\n\r\n# Between\r\nlevel Two\r\n"));
    CHECK(text.substr(text.find("# Between")) == odd.substr(odd.find("# Between")));
    for (size_t i = text.find('\n'); i != text.npos; i = text.find('\n', i + 1))
        CHECK(text[i - 1] == '\r');
    editor.undo();
    CHECK(editor.text() == odd && !editor.unsaved());
    // The last level has no line end, and no Mr Cow yet. That can still be saved.
    editor.go(2);
    CHECK(flaw(editor.level()));
    editor.tool = {Kind::Cow};
    click(editor, 60, 60);
    CHECK(editor.save() && !editor.unsaved() && editor.message == "Saved");
    CHECK(load(folder / "levels.txt") == editor.text() && !std::filesystem::exists(folder / "levels.txt.part"));

    // Another editor's half-written file is left alone.
    std::ofstream(folder / "levels.txt.part") << "Mine";
    click(editor, 70, 60);
    CHECK(editor.save() && load(folder / "levels.txt.part") == "Mine");
    std::filesystem::remove(folder / "levels.txt.part");
    CHECK(std::distance(std::filesystem::directory_iterator(folder), {}) == 1);

    // Ask before losing what another program has written.
    click(editor, 80, 60);
    store(odd);
    CHECK(!editor.save() && load(folder / "levels.txt") == odd);
    CHECK(editor.save() && load(folder / "levels.txt") == editor.text());

    CHECK(!editor.open(store("nonsense")) && has(editor.message, "line 1"));
    CHECK(!editor.open(folder.string()));
    const auto fresh = folder / "new.txt";
    Editor other;
    CHECK(other.open(fresh.string()) && other.unsaved() && other.pages() == 1);
    CHECK(other.save() && !other.unsaved());
    CHECK(!parse(load(fresh), document) && document.pages.size() == 1);
    CHECK(!other.open((folder / "nowhere" / "x.txt").string()) || !other.save());
}
static void tools() {
    Editor editor;
    CHECK(editor.open((folder / "tools.txt").string()));
    const auto tile = [&](int column, int row) { return editor.level().field.tiles[row * tileColumns + column]; };
    // A fast stroke leaves no gaps, and is undone in one go.
    editor.tool = {Kind::Tile, Tile::Daisies};
    editor.press(40, 40, false);
    editor.drag(200, 40);
    editor.undo(); // Not in the middle of a stroke
    editor.drag(200, 100);
    editor.release();
    for (int column = 2; column <= 12; ++column)
        CHECK(tile(column, 2) == Tile::Daisies);
    for (int row = 2; row <= 6; ++row)
        CHECK(tile(12, row) == Tile::Daisies);
    editor.undo();
    CHECK(tile(2, 2) != Tile::Daisies && tile(12, 6) != Tile::Daisies);
    editor.redo();
    CHECK(tile(12, 6) == Tile::Daisies);
    // The hedge stays where it is, but can be drawn either way.
    click(editor, 3, 50);
    CHECK(solid(tile(0, 3)) && !editor.message.empty());
    editor.tool.tile = Tile::Hedge;
    click(editor, 100, 100);
    CHECK(!solid(tile(6, 6)));
    click(editor, 3, 50);
    CHECK(tile(0, 3) == Tile::Hedge);
    editor.tool.tile = Tile::ThickHedge;
    click(editor, 3, 50);
    CHECK(tile(0, 3) == Tile::ThickHedge);
    // Pick up the tile under the mouse.
    click(editor, 40, 40, true);
    CHECK(editor.tool == (Tool{Kind::Tile, Tile::Daisies}));
    editor.tool.tile = Tile::Cheese;
    click(editor, 20, 60);
    CHECK(!editor.level().cheeses);
    editor.press(40, 60, false);
    editor.drag(280, 60);
    editor.release();
    CHECK(editor.level().cheeses == 6 && editor.level().cheese[5] == 3 * tileColumns + 7);
    editor.tool.tile = Tile::Grass;
    click(editor, 40, 60);
    CHECK(editor.level().cheeses == 5 && editor.level().cheese[0] == 3 * tileColumns + 3);

    // Things go no further than the hedge, and drag from wherever they were caught.
    editor.tool = {Kind::Foe, {}, FoeType::Triangle};
    editor.press(60, 120, false);
    editor.drag(-50, 500);
    editor.release();
    CHECK(editor.level().foes == 1 && editor.level().threats[0].pos.x == 28 && editor.level().threats[0].pos.y == 164);
    editor.press(30, 160, false);
    editor.drag(102, 100);
    editor.release();
    CHECK(editor.level().foes == 1 && editor.level().threats[0].pos.x == 100 && editor.level().threats[0].pos.y == 104);
    editor.tool.foe = FoeType::Can;
    click(editor, 250, 40);
    CHECK(editor.level().threats[1].dx == 1 && !editor.level().threats[1].dy);
    editor.turn(250, 40);
    CHECK(!editor.level().threats[1].dx && editor.level().threats[1].dy == 1 && editor.dx == 1);
    editor.turn(20, 20);
    CHECK(!editor.dx && editor.dy == 1);
    CHECK(has(editor.text(), "can 250 40 down\n"));
    // There is only one Mr Cow, who cannot be removed.
    editor.tool = {Kind::Cow};
    click(editor, 160, 92, true);
    CHECK(editor.level().cow && !editor.message.empty());
    click(editor, 200, 150);
    CHECK(editor.level().cow.x == 200 && editor.level().cow.y == 150);
    for (Kind kind : {Kind::Cat, Kind::Grass, Kind::Tea, Kind::Laser}) {
        editor.tool = {kind};
        click(editor, 40, 80);
        CHECK(editor.under(40, 80).kind == kind);
        click(editor, 40, 80, true);
        CHECK(!editor.under(40, 80));
    }
    // The rest keep their order when one is removed.
    editor.tool = {Kind::Calf};
    for (int i = 0; i < 9; ++i)
        click(editor, 40 + 20 * i, 60);
    CHECK(editor.level().calves == 8 && !editor.message.empty());
    click(editor, 60, 60, true);
    CHECK(editor.level().calves == 7 && editor.level().herd[1].x == 80 && !editor.level().herd[7]);
    click(editor, 100, 104, true);
    CHECK(editor.level().foes == 1 && editor.level().threats[0].type == FoeType::Can);
    CHECK(!flaw(editor.level()));
    editor.bury(-1);
    CHECK(!editor.level().buried);
    for (int i = 0; i < 70; ++i)
        editor.bury(1);
    CHECK(editor.level().buried == 60);

    // Names and hints only take what the game can show.
    editor.enter(Editor::Entry::Name);
    CHECK(editor.typed == "New Level");
    for (int i = 0; i < 20; ++i)
        editor.rubOut();
    editor.finish(true);
    CHECK(std::string(editor.level().name) == "New Level" && !editor.message.empty());
    editor.enter(Editor::Entry::Name);
    editor.type(" 2, the \xc3\xa9nd!                          x");
    CHECK(editor.typed.size() == 28);
    editor.finish(true);
    CHECK(std::string(editor.level().name) == "New Level 2 the nd!");
    editor.enter(Editor::Entry::Hint);
    editor.type("Mind out");
    editor.finish(false);
    CHECK(!*editor.level().hint);
    editor.enter(Editor::Entry::Hint);
    editor.type("Mind out");
    editor.finish(true);
    editor.recolourHint();
    CHECK(has(editor.text(), "hint Mind out\nhint-colour white\n"));
    LevelSet *set = new LevelSet;
    const std::string alone = editor.alone();
    CHECK(!read(alone.data(), long(alone.size()), *set) && set->count == 1);
    delete set;
}
static std::string names(const Editor &editor) {
    Document document;
    std::string all;
    CHECK(!parse(editor.text(), document) && document.text() == editor.text());
    for (const Page &page : document.pages)
        all += page.level.name + std::string(" ");
    return all;
}
static void pages() {
    const std::string edge(20, '#');
    std::string map = "map\n" + edge + "\n";
    for (int i = 0; i < 10; ++i)
        map += "#..................#\n";
    map += edge + "\n";
    const auto one = [&](const char *name) { return std::string("level ") + name + "\n" + map + "cow  90 90\nend\n"; };
    const std::string a = "# About A\n" + one("A"), b = one("B"), c = "# About C\n" + one("C");
    const std::string head = "cow-attack-levels 1\n\n# About them all\n\n";
    const std::string text = head + a + "\n" + b + "\n\n" + c + "# The end\n";
    Editor editor;
    CHECK(editor.open(store(text)) && editor.text() == text);
    // Comments go along with their level. Those about the file stay at the top.
    editor.shift(1);
    CHECK(editor.page() == 1 && editor.text() == head + b + "\n" + a + "\n\n" + c + "# The end\n");
    editor.shift(1);
    CHECK(editor.text() == head + b + "\n" + c + "\n\n" + a + "# The end\n");
    editor.shift(1);
    CHECK(editor.page() == 2 && !editor.message.empty());
    editor.undo();
    editor.undo();
    CHECK(editor.text() == text && !editor.unsaved() && !editor.page());
    editor.shift(-1);
    CHECK(!editor.unsaved());
    editor.discard();
    CHECK(!editor.page() && editor.text() == head + b + "\n\n" + c + "# The end\n");
    editor.undo();
    editor.go(1);
    editor.discard();
    CHECK(editor.page() == 1 && editor.text() == head + a + "\n\n" + c + "# The end\n");
    editor.discard();
    CHECK(!editor.page() && names(editor) == "A ");
    editor.discard();
    CHECK(editor.pages() == 1 && !editor.message.empty());
    editor.undo();
    editor.undo();
    CHECK(editor.text() == text);
    // A copy starts out the same, but can then be changed on its own.
    editor.insert(true);
    CHECK(editor.page() == 2 && names(editor) == "A B B C ");
    editor.bury(3);
    CHECK(editor.level().buried == 3);
    editor.go(-1);
    CHECK(!editor.level().buried);
    editor.insert(false);
    CHECK(names(editor) == "A B New Level B C ");
    editor.undo();
    editor.undo();
    editor.undo();
    CHECK(editor.text() == text);
    for (int i = 0; i < 40; ++i)
        editor.insert(i % 2);
    CHECK(editor.pages() == maxLevels && !editor.message.empty() && editor.save());

    // A file with Windows line ends and no last one
    std::string windows;
    for (char letter : head + a + "\n" + b)
        windows += letter == '\n' ? "\r\n" : std::string(1, letter);
    windows.resize(windows.size() - 2);
    CHECK(editor.open(store(windows)) && editor.text() == windows);
    editor.go(1);
    editor.shift(-1);
    editor.insert(false);
    CHECK(names(editor) == "B New Level A ");
    const std::string mixed = editor.text();
    for (size_t i = mixed.find('\n'); i != mixed.npos; i = mixed.find('\n', i + 1))
        CHECK(mixed[i - 1] == '\r');
}
static void scattering() {
    Editor editor;
    CHECK(editor.open((folder / "scatter.txt").string()));
    const std::string bare = editor.text();
    const auto count = [&](Tile tile) {
        return std::count(std::begin(editor.level().field.tiles), std::end(editor.level().field.tiles), tile);
    };
    click(editor, 100, 100); // Daisies, put there by hand
    editor.tool.tile = Tile::Cheese;
    click(editor, 60, 60);
    const std::string start = editor.text();
    for (int i = 0; i < 5; ++i)
        editor.stir(Tile::Mud, 1);
    for (Tile tile : {Tile::Grass, Tile::Cheese, Tile::Hedge, Tile::ThickHedge})
        editor.stir(tile, 1);
    CHECK(!editor.mix[int(Tile::Grass)] && !editor.mix[int(Tile::Cheese)] && !editor.mix[int(Tile::Hedge)]);
    editor.scatter();
    const std::string first = editor.text();
    // 180 tiles, 5 in 16 of them mud
    CHECK(count(Tile::Mud) > 35 && count(Tile::Mud) < 80 && count(Tile::Grass) > 35);
    CHECK(count(Tile::Daisies) == 1 && count(Tile::Cheese) == 1 && editor.level().cheeses == 1);
    editor.scatter();
    CHECK(editor.text() != first && count(Tile::Daisies) == 1);
    // Taking mud out of the mix clears it, as this replaces the last try.
    for (int i = 0; i < 9; ++i)
        editor.stir(Tile::Mud, -1);
    editor.scatter();
    CHECK(!editor.mix[int(Tile::Mud)] && !count(Tile::Mud));
    // However many tries there were, they are undone together.
    editor.undo();
    CHECK(editor.text() == start);
    editor.redo();
    editor.stir(Tile::Clover, 1);
    editor.scatter(); // A new step, as something else came between
    editor.undo();
    CHECK(!count(Tile::Clover) && editor.text() != start);
    editor.undo();
    editor.undo();
    editor.undo();
    CHECK(editor.text() == bare);
    for (int i = 0; i < 40; ++i)
        editor.stir(Tile::Leaves, 1);
    CHECK(editor.mix[int(Tile::Leaves)] == 10 && !editor.message.empty()); // With five tufts and the clover
    editor.scatter();
    CHECK(!count(Tile::Grass));
}
static void estimates() {
    // The same level always gets the same answer, and a harder one a worse one.
    const Level &home = levels().levels[0];
    const auto run = [](const Level &level) {
        Trial trial(level);
        while (!trial.done())
            trial.play();
        return trial.result;
    };
    const Estimate easy = run(home), again = run(home);
    CHECK(easy.games == Trial::games && easy.wins == easy.games && easy.perfect == easy.games);
    CHECK(easy.ticks == again.ticks);
    Level hard = home;
    for (hard.foes = 0; hard.foes < 24; ++hard.foes)
        hard.threats[hard.foes] = {FoeType::Stampeder,
                                   {int16_t(40 + hard.foes % 8 * 34), int16_t(40 + hard.foes / 8 * 60)}, 0, 0};
    const Estimate bad = run(hard);
    CHECK(bad.wins < easy.wins / 2 && bad.perfect <= bad.wins);
    // It dodges bullets. Before it learned to, it lost two games in three here.
    {
        Level siege;
        siege.space = true;
        std::fill(std::begin(siege.field.tiles), std::end(siege.field.tiles), Tile::Void);
        siege.cow = {160, 92};
        siege.herd[siege.calves++] = {120, 70};
        siege.herd[siege.calves++] = {205, 80};
        siege.threats[siege.foes++] = {FoeType::Asteroid, {40, 40}, 0, 0};
        siege.threats[siege.foes++] = {FoeType::Asteroid, {280, 150}, 0, 0};
        siege.threats[siege.foes++] = {FoeType::Saucer, {20, 50}, 0, 0};
        siege.threats[siege.foes++] = {FoeType::SmallSaucer, {300, 130}, 0, 0};
        siege.threats[siege.foes++] = {FoeType::SmallSaucer, {20, 120}, 0, 0};
        CHECK(!flaw(siege));
        const Estimate dodgy = run(siege);
        CHECK(dodgy.wins * 10 > dodgy.games * 9);
        // It allows for the pull of a sun, and never falls in.
        Level orbit = siege;
        orbit.sun = true;
        orbit.cow = {210, 92};
        orbit.herd[0] = {135, 49};
        orbit.herd[1] = {135, 135};
        orbit.threats[0].pos = {160, 14};
        orbit.threats[1].pos = {160, 170};
        orbit.foes = 2;
        CHECK(!flaw(orbit));
        const Estimate round = run(orbit);
        CHECK(round.wins * 100 >= round.games * 98);
    }
    CHECK(describe({4, 3, 1, 3 * 10 * hz}, {4, 2, 0, 0}) ==
          "Wins 75 in 100   Saves all 25 in 100   10 seconds   Was 50 and 0");
    CHECK(describe({4, 0, 0, 0}, {}) == "Wins 0 in 100   Saves all 0 in 100");
    // How often Mr Cat survives, if he is there, in a line that fits on the screen
    CHECK(easy.cat == -1);
    Level joined = home;
    joined.cat = {130, 92};
    const Estimate both = run(joined);
    CHECK(both.cat > 0 && both.cat <= both.wins);
    CHECK(describe({4, 4, 1, 4 * 10 * hz, 3}, {4, 2, 0, 0, 1}) ==
          "Wins 100 in 100   Saves all 25   Mr Cat 75   10 seconds   Was 50 0 25");
    CHECK(describe({4, 4, 4, 4 * 100 * hz, 4}, {4, 4, 4, 0, 4}).size() < 79);
    CHECK(describe({4, 4, 1, 0, 3}, {4, 2, 0, 0}) ==
          "Wins 100 in 100   Saves all 25   Mr Cat 75   0 seconds   Was 50 0");
}
static void circles() {
    Editor editor;
    CHECK(editor.open((folder / "circles.txt").string()));
    editor.tool = {Kind::Foe, {}, FoeType::Snake};
    click(editor, 100, 90);
    static Canvas<65536> canvas;
    static uint16_t plain[Surface<65536>::words], marked[Surface<65536>::words];
    EditorArt<65536> art(canvas);
    art.field(plain, editor, -1, -1, false);
    art.field(marked, editor, -1, -1, false, true);
    // Only two circles are different: contact at 12 pixels, and a strike at 60.
    int inner = 0, outer = 0, other = 0;
    for (int i = 0; i < width * screenHeight; ++i)
        if (plain[i] != marked[i]) {
            const double distance = std::hypot(i % width - 100, i / width - hud - 90);
            ++(std::abs(distance - 12) < 1 ? inner : std::abs(distance - 60) < 1 ? outer : other);
        }
    CHECK(inner > 15 && outer > 80 && !other);
}
// A sun needs space. It moves whatever could not go round it, and undoing it puts that back.
static void suns(const std::string &standard) {
    Editor editor;
    CHECK(editor.open(store(standard)));
    const std::string field = editor.text();
    editor.shine();
    CHECK(editor.text() == field && !editor.level().sun && !editor.message.empty());
    editor.go(8); // The Milky Way, where Mr Cow starts in the middle
    const std::string before = editor.text();
    editor.shine();
    CHECK(editor.level().sun && !flaw(editor.level()) && editor.level().cow.x > 160);
    Document check;
    CHECK(!parse(editor.text(), check) && check.pages[8].level.sun);
    editor.undo();
    CHECK(editor.text() == before && !editor.level().sun);
    editor.redo();
    editor.shine();
    CHECK(!editor.level().sun && !flaw(editor.level()));
    editor.shine();
    editor.launch();
    CHECK(!editor.level().sun && !editor.level().space);
}
// Moving a level into space leaves behind what cannot follow, and undoing it brings it back.
static void space(const std::string &standard) {
    Editor editor;
    CHECK(editor.open(store(standard)));
    editor.go(5); // The Big Cheese
    const std::string before = editor.text();
    const int calves = editor.level().calves;
    editor.tool = {Kind::Foe, {}, FoeType::Rat};
    editor.launch();
    CHECK(editor.level().space && !editor.level().foes && !editor.level().cheeses);
    CHECK(editor.level().calves == calves && suits(editor.tool, true));
    for (Tile tile : editor.level().field.tiles)
        CHECK(sky(tile));
    CHECK(!strcmp(flaw(editor.level()), "There are no foes"));
    // Every tool on offer works, right up to the edge.
    for (const Tool &tool : thingsFor(editor.level())) {
        CHECK(suits(tool, true));
        editor.tool = tool;
        click(editor, 319, 60);
        click(editor, 319, 60);
    }
    CHECK(editor.level().foes || editor.level().cow.x == 319);
    editor.tool = {Kind::Foe, {}, FoeType::Asteroid};
    click(editor, 30, 30);
    CHECK(!flaw(editor.level()));
    editor.tool = {Kind::Tile, Tile::MilkyWay};
    click(editor, 0, 0);
    CHECK(editor.level().field.tiles[0] == Tile::MilkyWay);
    // Scattering stars leaves the Milky Way alone.
    editor.scatter();
    CHECK(editor.level().field.tiles[0] == Tile::MilkyWay);
    int stars = 0;
    for (Tile tile : editor.level().field.tiles) {
        CHECK(sky(tile));
        stars += tile == Tile::Stars;
    }
    CHECK(stars > 30 && stars < 90);
    // Nothing from a field can be placed there, nor the other way round.
    const std::string there = editor.text();
    for (const Tool &tool : {Tool{Kind::Tea}, Tool{Kind::Tile, Tile::Hedge}, Tool{Kind::Foe, {}, FoeType::Dog}}) {
        editor.tool = tool;
        click(editor, 200, 100);
        CHECK(editor.text() == there && !editor.message.empty());
    }
    Document check;
    CHECK(!parse(there, check));
    editor.launch();
    CHECK(!editor.level().space && !editor.level().foes);
    editor.tool = {Kind::Foe, {}, FoeType::Pebble};
    click(editor, 60, 60);
    CHECK(!editor.level().foes);
    editor.tool = {Kind::Foe, {}, FoeType::Dog};
    click(editor, 60, 60);
    CHECK(!flaw(editor.level()));
    for (int i = 0; i < 40; ++i)
        editor.undo();
    CHECK(editor.text() == before);
}
// Use the tools at random. The file must always make sense, and undoing it all must
// lead back to where it began.
static void monkey(const std::string &standard) {
    Editor editor;
    CHECK(editor.open(store(standard)));
    uint32_t state = 11;
    auto roll = [&](int sides) {
        state = state * 1664525 + 1013904223;
        return int((state >> 8) % uint32_t(sides));
    };
    static Canvas<16> canvas;
    static uint16_t memory[Surface<16>::words];
    EditorArt<16> art(canvas);
    for (int round = 0; round < 12; ++round) {
        for (int i = 0; i < 180; ++i) {
            const int x = roll(360) - 20, y = roll(220) - 20;
            switch (roll(20)) {
            case 18: editor.shine(); break;
            case 17:
                if (!roll(4))
                    editor.launch();
                break;
            case 0: editor.go(roll(5) - 2); break;
            case 1: editor.undo(); break;
            case 2: editor.redo(); break;
            case 3: editor.turn(x, y); break;
            case 4: editor.bury(roll(9) - 4); break;
            case 5: editor.recolourHint(); break;
            case 6:
                editor.enter(roll(2) ? Editor::Entry::Name : Editor::Entry::Hint);
                editor.type("end 1 # map");
                editor.finish(roll(2));
                break;
            case 7: editor.insert(roll(2)); break;
            case 8: editor.discard(); break;
            case 9: editor.shift(roll(2) ? 1 : -1); break;
            case 10: editor.stir(Tile(roll(int(Tile::Count))), roll(3) - 1); break;
            case 11: editor.scatter(); break;
            default:
                pickTool(editor, roll(toolsWidth), roll(height));
                editor.press(x, y, !roll(3));
                for (int n = roll(4); n--;)
                    editor.drag(roll(360) - 20, roll(220) - 20);
                editor.release();
            }
            if (i % 20 == 0) {
                art.field(memory, editor, x, y, !roll(4), roll(2));
                art.tools(memory, editor);
            }
        }
        Document document;
        const std::string text = editor.text();
        CHECK(!parse(text, document) && document.text() == text);
        CHECK(int(document.pages.size()) == editor.pages() && write(document.pages[editor.page()].level) == write(editor.level()));
        do
            editor.undo();
        while (editor.message.empty());
        // Only the most recent 200 steps are kept, and a round has fewer.
        CHECK(editor.text() == standard && !editor.unsaved());
    }
}
int main(int argc, char **argv) {
    const std::string standard = load(argc > 1 ? argv[1] : "assets/levels/standard.txt");
    folder = std::filesystem::temp_directory_path() / ("cow-editor-" + std::to_string(std::random_device{}()));
    std::filesystem::create_directory(folder);
    files(standard);
    tools();
    pages();
    scattering();
    estimates();
    circles();
    space(standard);
    suns(standard);
    monkey(standard);
    std::filesystem::remove_all(folder);
    return ok ? 0 : 1;
}
