#include "editor.hpp"
#include "game/movement.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <utility>

namespace cow {
namespace {
constexpr const char *tileTitles[] = {
    "Grass",       "Tufts 1",   "Tufts 2",    "Tufts 3", "Tufts 4",       "Tufts 5", "Cheese",
    "",            "",          "",           "Hedge",   "Thick hedge",   "Daisies", "Buttercups",
    "Clover",      "Blanket",   "Crumbs",     "Straw",   "Mud",           "Ruts",    "Dead grass",
    "Grave",       "Leaves",    "Triangles",  "Spiral",  "Large triangle", "Dance floor 1", "Dance floor 2", "Dance floor 3", "Space",
    "Stars", "Bright stars", "Milky Way 1", "Milky Way 2",
    "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", ""}; // The glow of a sun
static_assert(std::size(tileTitles) == size_t(Tile::Count));
constexpr const char *foeTitles[] = {
    "Stampeder", "Rustler", "Dog",     "Snake",     "Sheep",    "Mandelbrot", "Can",  "Zombie",
    "Zombie calf", "Rat",   "Big rat", "Giant rat", "AI",       "Grenade",    "Asteroid",   "Boulder", "Pebble", "Grinner", "Flying saucer", "Small saucer", "Triangle",
    "Fragment",  "Shard"};
static_assert(std::size(foeTitles) == size_t(FoeType::Shard) + 1);
constexpr const char *kindTitles[] = {"", "Mr Cow", "Mr Cat", "Calf", "Grass to eat", "Tea", "Laser"};

int reach(Kind kind, FoeType foe) {
    return kind == Kind::Cow    ? bigBody
           : kind == Kind::Cat  ? catBody
           : kind == Kind::Calf ? calfRadius
           : kind == Kind::Foe  ? radius(foe)
                                : treatRadius;
}
bool onField(int x, int y) { return x >= 0 && x < width && y >= 0 && y < height; }
bool contents(const std::string &path, std::string &text) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return false;
    text.assign(std::istreambuf_iterator<char>(file), {});
    return !file.bad();
}
} // namespace

const char *nameOf(const Tool &tool) {
    return tool.kind == Kind::Tile  ? tileTitles[int(tool.tile)]
           : tool.kind == Kind::Foe ? foeTitles[int(tool.foe)]
                                    : kindTitles[int(tool.kind)];
}

bool suits(const Tool &tool, bool space) {
    switch (tool.kind) {
    case Kind::Tile:
        return sky(tool.tile) == space;
    case Kind::Foe:
        return spaceborne(tool.foe) == space;
    case Kind::Cat:
    case Kind::Grass:
    case Kind::Tea:
        return !space;
    default:
        return true;
    }
}

bool Editor::open(const std::string &name) {
    path = name;
    now = {};
    std::error_code error;
    if (!std::filesystem::exists(path, error) && !error) {
        now.document = blank();
        changed = true;
        message = "This is a new file";
        return true;
    }
    if (!std::filesystem::is_regular_file(path, error) || !contents(path, saved)) {
        message = "The file cannot be read";
        return false;
    }
    if (const Fault fault = parse(saved, now.document)) {
        message = "line " + std::to_string(fault.line) + ": " + fault.message;
        return false;
    }
    return true;
}
bool Editor::save() {
    if (pressed)
        return false;
    std::error_code error;
    std::string there;
    const bool exists = std::filesystem::exists(path, error);
    // Another program may have changed it. Ask before losing that.
    if (exists && (!contents(path, there) || there != saved) && !std::exchange(warned, true)) {
        message = "The file has changed elsewhere   Save again to replace it";
        return false;
    }
    const std::string text = this->text();
    Document check;
    if (parse(text, check)) {
        message = "Not saved   The editor made a file that it cannot read";
        return false;
    }
    // Write a new file first, so that a full disk cannot destroy the old one.
    std::filesystem::path target = path;
    if (exists)
        target = std::filesystem::canonical(path, error);
    // Another editor may be saving too, so only use a file that did not exist before.
    std::filesystem::path part;
    std::FILE *file = nullptr;
    for (int tries = 0; !error && !file && tries < 10; ++tries) {
        part = target;
        part += "." + std::to_string(std::random_device{}()) + ".part";
        file = std::fopen(part.string().c_str(), "wbx");
    }
    const bool made = file;
    bool done = made && std::fwrite(text.data(), 1, text.size(), file) == text.size();
    if (made)
        done = !std::fclose(file) && done;
    if (done) {
        std::filesystem::rename(part, target, error);
        done = !error;
    }
    if (!done) {
        if (made)
            std::filesystem::remove(part, error);
        message = "The file cannot be saved";
        return false;
    }
    saved = text;
    changed = warned = false;
    message = "Saved";
    return true;
}
std::string Editor::alone() const { return "cow-attack-levels 1\n" + write(level()); }

bool Editor::commit() {
    const std::string text = this->text();
    const bool different = text != before.document.text();
    if (different) {
        scattered = false;
        constexpr size_t longest = 200;
        past.push_back(std::move(before));
        if (past.size() > longest)
            past.erase(past.begin());
        future.clear();
    }
    changed = text != saved;
    return different;
}
void Editor::undo() {
    if (pressed)
        return;
    message = past.empty() ? "Nothing to undo" : "";
    if (past.empty())
        return;
    scattered = false;
    future.push_back(std::move(now));
    now = std::move(past.back());
    past.pop_back();
    changed = text() != saved;
}
void Editor::redo() {
    if (pressed)
        return;
    message = future.empty() ? "Nothing to redo" : "";
    if (future.empty())
        return;
    scattered = false;
    past.push_back(std::move(now));
    now = std::move(future.back());
    future.pop_back();
    changed = text() != saved;
}
void Editor::go(int step) {
    if (pressed)
        return;
    message.clear();
    const int page = std::clamp(now.page + step, 0, pages() - 1);
    if (page != now.page)
        scattered = false;
    now.page = page;
}
void Editor::insert(bool copy) {
    if (pressed)
        return;
    if (pages() == maxLevels) {
        message = "A file can have at most 32 levels";
        return;
    }
    start();
    Page page = copy ? now.document.pages[now.page] : blankPage();
    page.before.clear();
    now.document.insert(++now.page, std::move(page));
    commit();
    message = copy ? "This is the copy" : "This is a new level";
}
void Editor::discard() {
    if (pressed)
        return;
    if (pages() == 1) {
        message = "A file needs at least one level";
        return;
    }
    start();
    message = std::string("Deleted ") + level().name + "   Undo brings it back";
    now.document.erase(now.page);
    now.page = std::min(now.page, pages() - 1);
    commit();
}
void Editor::shift(int step) {
    const int to = now.page + step;
    if (pressed)
        return;
    if (to < 0 || to >= pages()) {
        message = step < 0 ? "This is already the first level" : "This is already the last level";
        return;
    }
    start();
    now.document.swap(now.page, to);
    now.page = to;
    commit();
    message = "Moved to number " + std::to_string(to + 1);
}
void Editor::stir(Tile tile, int more) {
    if (tile == Tile::Grass || tile == Tile::Void) {
        message = tile == Tile::Void ? "Whatever is left over is empty" : "Whatever is left over is plain grass";
        return;
    }
    // Those with no letter are cheese that a rat has started on.
    if (tile == Tile::Cheese || solid(tile) || letterOf(tile) == ' ') {
        message = "Cheese and hedges cannot be scattered";
        return;
    }
    int total = 0;
    for (int i = 0; i < int(Tile::Count); ++i)
        total += sky(Tile(i)) == sky(tile) ? mix[i] : 0;
    if (more > 0 && total == 16) {
        message = "The mix is full";
        return;
    }
    int &amount = mix[int(tile)];
    amount = std::max(0, amount + more);
    message = std::string(tileTitles[int(tile)]) + "   " + std::to_string(amount) + " in 16   S scatters the mix";
}
void Editor::scatter() {
    if (pressed)
        return;
    message.clear();
    if (scattered) {
        now = std::move(past.back());
        past.pop_back();
    }
    start();
    const bool space = level().space;
    const int edge = !space;
    for (int row = edge; row < tileRows - edge; ++row)
        for (int column = edge; column < tileColumns - edge; ++column) {
            Tile &tile = edited().field.tiles[row * tileColumns + column];
            int pick = int(next(luck) >> 8) % 16;
            // Leave alone whatever was put there by hand.
            const Tile plain = space ? Tile::Void : Tile::Grass;
            if ((space ? tile != plain : tile > Tile::LastTuft) && !mix[int(tile)])
                continue;
            tile = plain;
            for (int i = 0; i < int(Tile::Count); ++i)
                if (sky(Tile(i)) == space && (pick -= mix[i]) < 0) {
                    tile = Tile(i);
                    break;
                }
        }
    scattered = commit();
    message = "Press S again for another pattern";
}

Spot Editor::where(Thing thing) const {
    const Level &l = level();
    switch (thing.kind) {
    case Kind::Cow:
        return l.cow;
    case Kind::Cat:
        return l.cat;
    case Kind::Calf:
        return l.herd[thing.index];
    case Kind::Grass:
        return l.grass;
    case Kind::Tea:
        return l.tea;
    case Kind::Laser:
        return l.laser;
    case Kind::Foe:
        return l.threats[thing.index].pos;
    default:
        return {};
    }
}
Editor::Thing Editor::under(int x, int y) const {
    Thing nearest;
    int best = width * width;
    const auto consider = [&](Thing thing) {
        const Spot spot = where(thing);
        const int size = 2 + reach(thing.kind, level().threats[thing.index].type);
        const int across = x - spot.x, down = y - spot.y, distance = across * across + down * down;
        if (spot && distance <= size * size && distance <= best) {
            best = distance;
            nearest = thing;
        }
    };
    for (Kind kind : {Kind::Cow, Kind::Cat, Kind::Grass, Kind::Tea, Kind::Laser})
        consider({kind, 0});
    for (int i = 0; i < level().calves; ++i)
        consider({Kind::Calf, i});
    for (int i = 0; i < level().foes; ++i)
        consider({Kind::Foe, i});
    return nearest;
}
// Put it as near as the hedges allow.
void Editor::move(Thing thing, int x, int y) {
    Level &l = edited();
    const Point p = l.space ? Point{std::clamp(x, 1, width - 1), std::clamp(y, 1, height - 1)}
                            : clear(at(x, y), reach(thing.kind, l.threats[thing.index].type)).pixels();
    const Spot spot{int16_t(p.x), int16_t(p.y)};
    switch (thing.kind) {
    case Kind::Cow:
        l.cow = spot;
        break;
    case Kind::Cat:
        l.cat = spot;
        break;
    case Kind::Calf:
        l.herd[thing.index] = spot;
        break;
    case Kind::Grass:
        l.grass = spot;
        break;
    case Kind::Tea:
        l.tea = spot;
        break;
    case Kind::Laser:
        l.laser = spot;
        break;
    case Kind::Foe:
        l.threats[thing.index].pos = spot;
        break;
    default:
        break;
    }
}
// There is only one Mr Cow, one Mr Cat and one of each treat, so using that tool again moves it.
Editor::Thing Editor::add() {
    Level &l = edited();
    if (tool.kind == Kind::Calf) {
        if (l.calves == maxCalves) {
            message = "A level can have at most 8 calves";
            return {};
        }
        return {Kind::Calf, l.calves++};
    }
    if (tool.kind == Kind::Foe) {
        if (l.foes == maxFoes) {
            message = "A level can have at most 32 foes";
            return {};
        }
        const bool can = tool.foe == FoeType::Can;
        l.threats[l.foes] = {tool.foe, {}, can ? dx : int8_t(0), can ? dy : int8_t(0)};
        return {Kind::Foe, l.foes++};
    }
    return {tool.kind, 0};
}
void Editor::remove(Thing thing) {
    Level &l = edited();
    switch (thing.kind) {
    case Kind::Cow:
        message = "Every level needs Mr Cow";
        break;
    case Kind::Cat:
        l.cat = {};
        break;
    case Kind::Grass:
        l.grass = {};
        break;
    case Kind::Tea:
        l.tea = {};
        break;
    case Kind::Laser:
        l.laser = {};
        break;
    case Kind::Calf:
        std::copy(l.herd + thing.index + 1, l.herd + l.calves, l.herd + thing.index);
        l.herd[--l.calves] = {};
        break;
    case Kind::Foe:
        std::copy(l.threats + thing.index + 1, l.threats + l.foes, l.threats + thing.index);
        l.threats[--l.foes] = {};
        break;
    default:
        break;
    }
}
void Editor::paint(int x, int y) {
    if (!onField(x, y))
        return;
    Level &l = edited();
    const int column = x / tileSize, row = y / tileSize;
    Tile &tile = l.field.tiles[row * tileColumns + column];
    const bool edge = !row || row == tileRows - 1 || !column || column == tileColumns - 1;
    if (tile == tool.tile)
        return;
    if (!l.space && edge != solid(tool.tile)) {
        message = edge ? "Only hedges can go round the edge" : "Hedges can only go round the edge";
        return;
    }
    if (tool.tile == Tile::Cheese) {
        if (l.cheeses == maxCheeses) {
            message = "A level can have at most 6 pieces of cheese";
            return;
        }
        if (row < 2 || row > tileRows - 3 || column < 2 || column > tileColumns - 3) {
            message = "Cheese cannot go beside a hedge";
            return;
        }
    }
    tile = tool.tile;
    l.cheeses = 0;
    for (int i = 0; i < tileCount; ++i)
        if (l.field.tiles[i] == Tile::Cheese)
            l.cheese[l.cheeses++] = uint8_t(i);
}
void Editor::press(int x, int y, bool right) {
    if (pressed)
        return;
    message.clear();
    if (!onField(x, y))
        return;
    start();
    if (right) {
        if (tool.kind == Kind::Tile) {
            tool.tile = level().field.tiles[y / tileSize * tileColumns + x / tileSize];
        } else {
            remove(under(x, y));
            commit();
        }
        return;
    }
    if (!suits(tool, level().space)) {
        message = std::string(nameOf(tool)) + (level().space ? "   Not in space" : "   Only in space");
        return;
    }
    pressed = true;
    lastX = x;
    lastY = y;
    if (tool.kind == Kind::Tile) {
        paint(x, y);
        return;
    }
    offsetX = offsetY = 0;
    held = under(x, y);
    if (held) {
        const Spot spot = where(held);
        offsetX = spot.x - x;
        offsetY = spot.y - y;
    } else {
        held = add();
        if (held)
            move(held, x, y);
    }
}
void Editor::drag(int x, int y) {
    if (!pressed || (x == lastX && y == lastY))
        return;
    if (held) {
        move(held, x + offsetX, y + offsetY);
    } else if (tool.kind == Kind::Tile) {
        // The mouse can jump over several tiles at a time.
        const int steps = std::max(std::abs(x - lastX), std::abs(y - lastY));
        for (int i = 1; i <= steps; ++i)
            paint(lastX + (x - lastX) * i / steps, lastY + (y - lastY) * i / steps);
    }
    lastX = x;
    lastY = y;
}
void Editor::release() {
    if (!pressed)
        return;
    pressed = false;
    held = {};
    commit();
}
void Editor::turn(int x, int y) {
    if (pressed)
        return;
    message.clear();
    const auto quarter = [](int8_t &across, int8_t &down) {
        const int8_t old = across;
        across = int8_t(-down);
        down = old;
    };
    const Thing thing = under(x, y);
    if (thing.kind == Kind::Foe && level().threats[thing.index].type == FoeType::Can) {
        start();
        auto &can = edited().threats[thing.index];
        quarter(can.dx, can.dy);
        commit();
        return;
    }
    quarter(dx, dy);
    message = std::string("New cans will roll ") +
              (dx ? (dx < 0 ? "left" : "right") : (dy < 0 ? "up" : "down"));
}
void Editor::bury(int more) {
    if (pressed)
        return;
    message.clear();
    start();
    edited().buried = std::clamp(level().buried + more, 0, mostBuried);
    commit();
}
void Editor::launch() {
    if (pressed)
        return;
    start();
    Level &l = edited();
    l.space = !l.space;
    l.sun = false;
    const Level fresh = blankPage().level;
    for (int i = 0; i < tileCount; ++i) {
        const int pick = int(next(luck) >> 8) % 16;
        l.field.tiles[i] = !l.space   ? fresh.field.tiles[i]
                           : pick < 4 ? Tile::Stars
                           : pick < 5 ? Tile::BrightStars
                                      : Tile::Void;
    }
    // Leave behind whatever does not belong there.
    int kept = 0;
    for (int i = 0; i < l.foes; ++i)
        if (spaceborne(l.threats[i].type) == l.space)
            l.threats[kept++] = l.threats[i];
    std::fill(l.threats + kept, l.threats + l.foes, Level::Start{});
    l.foes = kept;
    l.cheeses = l.buried = 0;
    l.grass = l.tea = l.cat = {};
    // Keep everyone out of the hedges.
    if (!l.space) {
        const auto inside = [](Spot &spot, int radius) {
            if (!spot)
                return;
            const Point p = clear(spot, radius).pixels();
            spot = {int16_t(p.x), int16_t(p.y)};
        };
        inside(l.cow, bigBody);
        inside(l.laser, treatRadius);
        for (int i = 0; i < l.calves; ++i)
            inside(l.herd[i], calfRadius);
    }
    if (!suits(tool, l.space))
        tool = {Kind::Tile, l.space ? Tile::Stars : Tile::Daisies};
    commit();
    message = l.space ? "This level is in space   Add some asteroids" : "This level is on a field again";
}
void Editor::shine() {
    if (pressed)
        return;
    if (!level().space) {
        message = "Only a level in space can have a sun";
        return;
    }
    start();
    Level &l = edited();
    l.sun = !l.sun;
    if (l.sun) {
        // Move everything to where it can go round the sun and stay on the screen.
        const auto fit = [](Spot &spot, int nearest, int furthest) {
            if (!spot)
                return;
            const double x = spot.x - width / 2, y = spot.y - height / 2, away = std::hypot(x, y);
            const double wanted = std::clamp(away, double(nearest), double(furthest));
            if (wanted == away)
                return;
            spot = {int16_t(width / 2 + std::lround(away ? x * wanted / away : wanted)),
                    int16_t(height / 2 + std::lround(away ? y * wanted / away : 0))};
        };
        constexpr int gap = 6;
        const auto circle = [&](Spot &spot, int radius) {
            fit(spot, sunRadius + radius + gap, height / 2 - radius - 1);
        };
        circle(l.cow, body);
        for (int i = 0; i < l.calves; ++i)
            circle(l.herd[i], calfRadius);
        for (int i = 0; i < l.foes; ++i)
            if (isRock(l.threats[i].type))
                circle(l.threats[i].pos, radius(l.threats[i].type));
        fit(l.laser, sunRadius + treatRadius + gap, width);
    }
    commit();
    message = l.sun ? "The rings show each orbit" : "The sun has gone";
}
void Editor::recolourHint() {
    if (pressed)
        return;
    start();
    HintColour &colour = edited().hintColour;
    colour = colour == HintColour::Violet ? HintColour::Gold : HintColour(int(colour) + 1);
    message = std::string("The hint is ") + nameOf(colour);
    commit();
}

void Editor::enter(Entry what) {
    if (pressed)
        return;
    message.clear();
    entry = what;
    typed = what == Entry::Name ? level().name : what == Entry::Hint ? level().hint : "";
}
void Editor::type(const char *letters) {
    const size_t longest = entry == Entry::Name ? Level::longestName : Level::longestHint;
    for (; *letters; ++letters) {
        const char c = *letters;
        if (entry != Entry::None && legible(c) && typed.size() < longest)
            typed += c;
    }
}
void Editor::rubOut() {
    if (!typed.empty())
        typed.pop_back();
}
void Editor::finish(bool keep) {
    const Entry what = std::exchange(entry, Entry::None);
    if (what == Entry::None || !keep)
        return;
    // The reader ignores spaces at either end.
    const auto first = typed.find_first_not_of(' ');
    typed = first == typed.npos ? "" : typed.substr(first, typed.find_last_not_of(' ') - first + 1);
    if (typed.empty() && what == Entry::Name) {
        message = "A level needs a name";
        return;
    }
    start();
    char *to = what == Entry::Name ? edited().name : edited().hint;
    typed.copy(to, typed.size());
    to[typed.size()] = 0;
    commit();
}
} // namespace cow
