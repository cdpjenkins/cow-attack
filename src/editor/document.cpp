#include "document.hpp"
#include <memory>
#include <string_view>
#include <utility>

namespace cow {
namespace {
// Trim a line just as the reader does.
std::string_view trimmed(std::string_view line) {
    constexpr std::string_view space(" \t\r\n\0", 5);
    const auto first = line.find_first_not_of(space);
    if (first == line.npos)
        return {};
    return line.substr(first, line.find_last_not_of(space) - first + 1);
}
// Cut the first line off some text, with its line end.
std::string_view cut(std::string_view &text) {
    const auto end = text.find('\n');
    const auto line = text.substr(0, end == text.npos ? end : end + 1);
    text.remove_prefix(line.size());
    return line;
}
// Keep the comments of a level that is about to be written afresh.
std::string comments(std::string_view source) {
    std::string kept;
    while (!source.empty()) {
        const auto line = trimmed(cut(source));
        if (line == "map") {
            for (int row = 0; row < tileRows; ++row)
                cut(source);
        } else if (!line.empty() && line.front() == '#') {
            kept += line;
            kept += '\n';
        }
    }
    return kept;
}
} // namespace

std::string write(const Level &level) {
    std::string text = std::string("level ") + level.name + '\n';
    if (*level.hint)
        text += std::string("hint ") + level.hint + '\n';
    if (level.hintColour != HintColour::Gold)
        text += std::string("hint-colour ") + nameOf(level.hintColour) + '\n';
    if (level.space)
        text += "space\n";
    if (level.sun)
        text += "sun\n";
    text += "map\n";
    const Tile *tile = level.field.tiles;
    for (int row = 0; row < tileRows; ++row) {
        for (int column = 0; column < tileColumns; ++column)
            text += letterOf(*tile++);
        text += '\n';
    }
    const auto put = [&](const char *what, Spot spot, const char *way = "") {
        if (spot)
            text += std::string(what) + ' ' + std::to_string(spot.x) + ' ' + std::to_string(spot.y) +
                    way + '\n';
    };
    put("cow", level.cow);
    put("cat", level.cat);
    put("grass", level.grass);
    put("tea", level.tea);
    put("laser", level.laser);
    for (int i = 0; i < level.calves; ++i)
        put("calf", level.herd[i]);
    for (int i = 0; i < level.foes; ++i) {
        const auto &foe = level.threats[i];
        put(nameOf(foe.type), foe.pos,
            foe.type != FoeType::Can ? ""
            : foe.dx                 ? (foe.dx < 0 ? " left" : " right")
                                     : (foe.dy < 0 ? " up" : " down"));
    }
    if (level.buried)
        text += "buried " + std::to_string(level.buried) + '\n';
    return text + "end\n";
}

std::string Document::text() const {
    std::string all = head;
    // The last line of a file may have no end.
    const auto endLine = [&] {
        if (!all.empty() && all.back() != '\n')
            all += windows() ? "\r\n" : "\n";
    };
    for (const Page &page : pages) {
        endLine();
        all += page.gap + page.before;
        std::string fresh = write(page.level);
        if (fresh == page.clean) {
            all += page.source;
            continue;
        }
        fresh.insert(fresh.find('\n') + 1, comments(page.source));
        // Match the line ends of the rest of the file.
        for (char c : fresh) {
            if (c == '\n' && windows())
                all += '\r';
            all += c;
        }
    }
    if (!after.empty())
        endLine();
    return all + after;
}
// The empty lines between levels stay where they are, whichever levels they are between.
void Document::insert(int index, Page page) {
    page.gap = index ? (windows() ? "\r\n" : "\n") : "";
    pages.insert(pages.begin() + index, std::move(page));
}
void Document::erase(int index) {
    if (!index && pages.size() > 1)
        pages[1].gap = pages[0].gap;
    pages.erase(pages.begin() + index);
}
void Document::swap(int a, int b) {
    std::swap(pages[a], pages[b]);
    std::swap(pages[a].gap, pages[b].gap);
}

Fault parse(const std::string &text, Document &document) {
    const auto set = std::make_unique<LevelSet>();
    if (const Fault fault = read(text.data(), long(text.size()), *set))
        return fault;
    document = {};
    std::string_view rest = text;
    int line = 1;
    for (int i = 0; i < set->count; ++i) {
        Page page{set->levels[i], {}, {}, {}, write(set->levels[i])};
        for (; line < page.level.line; ++line)
            page.before += cut(rest);
        // Comments touching the first level are about that, and any above are about the
        // whole file. The first line is always the format.
        size_t end = 0;
        std::string_view above = page.before;
        for (bool first = !i, blanks = true; !above.empty(); first = false) {
            const bool empty = trimmed(cut(above)).empty();
            blanks &= empty;
            if (i ? blanks : first || empty)
                end = page.before.size() - above.size();
        }
        (i ? page.gap : document.head) = page.before.substr(0, end);
        page.before.erase(0, end);
        for (bool more = true; more && !rest.empty(); ++line) {
            const auto next = cut(rest);
            page.source += next;
            more = trimmed(next) != "end";
        }
        document.pages.push_back(std::move(page));
    }
    document.after = rest;
    return {};
}

Page blankPage() {
    Page page;
    Level &level = page.level;
    std::string_view("New Level").copy(level.name, Level::longestName);
    level.cow = {width / 2, 92};
    uint32_t seed = 1;
    for (int i = 0; i < tileCount; ++i) {
        const int row = i / tileColumns, column = i % tileColumns;
        const bool edge = !row || row == tileRows - 1 || !column || column == tileColumns - 1;
        seed = seed * 1664525 + 1013904223;
        const int pick = (seed >> 16) % 16;
        level.field.tiles[i] = edge       ? (pick % 2 ? Tile::Hedge : Tile::ThickHedge)
                               : pick < 4 ? Tile(1 + pick)
                                          : Tile::Grass;
    }
    return page;
}
Document blank() {
    Document document;
    document.head = "cow-attack-levels 1\n\n";
    document.pages.push_back(blankPage());
    return document;
}
} // namespace cow
