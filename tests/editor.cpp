// The level editor without its window: files, tools, undoing and saving.
#include "editor/draw.hpp"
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
    CHECK(!parse(standard, document) && document.pages.size() == 11);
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
    for (Kind kind : {Kind::Grass, Kind::Tea, Kind::Laser}) {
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
    CHECK(std::string(editor.level().name) == "New Level 2 the nd");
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
            switch (roll(12)) {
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
            default:
                pickTool(editor, roll(toolsWidth), roll(height));
                editor.press(x, y, !roll(3));
                for (int n = roll(4); n--;)
                    editor.drag(roll(360) - 20, roll(220) - 20);
                editor.release();
            }
            if (i % 20 == 0) {
                art.field(memory, editor, x, y, !roll(4));
                art.tools(memory, editor);
            }
        }
        Document document;
        const std::string text = editor.text();
        CHECK(!parse(text, document) && document.text() == text);
        CHECK(document.pages.size() == 11 && write(document.pages[editor.page()].level) == write(editor.level()));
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
    monkey(standard);
    std::filesystem::remove_all(folder);
    return ok ? 0 : 1;
}
