#include "view.hpp"
namespace cow {
namespace {
constexpr int ink = 0x08eb, grass = 0x126b, light = 0x1acb, white = 0xffde, gold = 0xfe67,
              mint = 0x67f5, coral = 0xfa8a, pink = 0xfcba, violet = 0xcaff, shadow = 0x0968;
// Five rows of three bits per glyph, A-Z then 0-9.
constexpr int font[] = {025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227,
                        011152, 055655, 044447, 057755, 057575, 025552, 065644, 025573, 065655,
                        034216, 072222, 055557, 055552, 055575, 055255, 055222, 071247, 075557,
                        026227, 061247, 061216, 055711, 074616, 034652, 071222, 025252, 025316};
int minI(int a, int b) { return a < b ? a : b; }
int maxI(int a, int b) { return a > b ? a : b; }
} // namespace
void Canvas::init(uint16_t *buffer) {
    pixels = buffer;
    prevScore = -1;
    for (int y = 0; y < 200; ++y) {
        left[y] = 0;
        right[y] = width;
    }
}
void Canvas::box(int x, int y, int w, int h, int color) {
    int a = maxI(x, 0), b = minI(x + w, width);
    if (a >= b)
        return;
    for (int j = maxI(0, y); j < minI(200, y + h); ++j) {
        left[j] = minI(left[j], a);
        right[j] = maxI(right[j], b);
        auto p = pixels + j * width;
        for (int i = a; i < b; ++i)
            p[i] = color;
    }
}
void Canvas::text(int x, int y, const char *str, int color, int size) {
    for (; *str; ++str, x += size * 4) {
        int i = *str >= 'A' ? *str - 'A' : *str - '0' + 26;
        if (*str == ' ' || i < 0 || i >= 36)
            continue;
        for (int b = 0; b < 15; ++b)
            if (font[i] & (1 << (14 - b)))
                box(x + b % 3 * size, y + b / 3 * size, size, size, color);
    }
}
void Canvas::number(int x, int y, int n, int digits, int color) {
    char value[10] = {};
    for (int i = digits - 1; i >= 0; --i) {
        value[i] = '0' + n % 10;
        n /= 10;
    }
    text(x, y, value, color);
}
void Canvas::line(int x, int y, int dx, int dy, int color) {
    for (int i = 0; i <= 8; ++i)
        box(x + dx * i / 8, y + dy * i / 8, 2, 2, color);
}
void Canvas::render(const Game &g) {
    for (int y = 0; y < 200; ++y) {
        if (left[y] >= right[y])
            continue;
        auto p = pixels + y * width;
        for (int x = left[y]; x < right[y]; ++x)
            p[x] = y < hud ? ink : grass;
        if (left[y] < right[y] && y >= 24) {
            int row = (y - 24) % 21;
            if (row < 4) {
                int offset = 10 + ((y - row + 2) % 5) * 6;
                for (int x = offset; x < 318; x += 38) {
                    if (row <= 2 && x + 3 >= left[y] && x + 3 < right[y])
                        p[x + 3] = light;
                    if (row >= 2)
                        for (int i = x; i < x + 2; ++i)
                            if (i >= left[y] && i < right[y])
                                p[i] = light;
                }
            }
        }
        if (y > 16 && y < 199) {
            if (left[y] == 0)
                p[0] = light;
            if (right[y] == width)
                p[319] = light;
        }
        left[y] = width;
        right[y] = 0;
    }
    box(0, 16, 320, 1, mint);
    box(0, 199, 320, 1, mint);

    for (auto &c : g.calves)
        if (c.alive) {
            auto [x, y] = c.pos.pixels();
            y += hud;
            box(x - 4, y + 2, 9, 3, shadow);
            box(x - 4, y - 3, 9, 7, gold);
            box(x - 3, y - 2, 7, 5, white);
            box(x - 5, y - 3, 11, 2, gold);
            box(x - 2, y - 1, 1, 2, ink);
            box(x + 2, y - 1, 1, 2, ink);
            box(x - 2, y + 1, 5, 2, pink);
        }
    for (auto &f : g.foes)
        if (f.alive) {
            auto [x, y] = f.pos.pixels();
            y += hud;
            int divisor = f.rustler ? 245 : 307;
            int u = f.velocity.x * 7 / divisor, v = f.velocity.y * 7 / divisor;
            if (!u && !v)
                u = x < 160 ? 7 : -7;
            box(x - 5, y + 3, 11, 4, shadow);
            if (f.rustler) {
                for (int k = -1; k <= 1; k += 2) {
                    line(x - u / 2, y - v / 2, u / 2 + k * v, v / 2 - k * u, violet);
                    line(x + k * v, y - k * u, u * 3 / 4 - k * v / 2, v * 3 / 4 + k * u / 2, pink);
                }
                box(x - 3, y - 3, 7, 7, ink);
            } else {
                for (int k = -6; k <= 6; ++k)
                    line(x + u, y + v, -2 * u + k * v / 7, -2 * v - k * u / 7, coral);
                box(x - 3, y - 2, 7, 5, ink);
            }
            box(x + u / 3 - 1, y + v / 3 - 1, 3, 3, gold);
        }
    for (auto &s : g.shots)
        if (s.active) {
            auto [x, y] = s.pos.pixels();
            box(x - 1, y + hud - 1, 3, 3, gold);
            box(x, y + hud, 1, 1, white);
        }
    auto [x, y] = g.player.pixels();
    y += hud;
    box(x - 7, y + 4, 15, 5, shadow);
    for (int k = -1; k <= 1; k += 2) {
        box(x + k * 5 - 1, y + 4, 3, 4, ink);
        box(x + k * 7 - 1, y - 7, 3, 5, gold);
        box(x + k * 6 - 1, y - 4, 3, 3, gold);
    }
    box(x - 6, y - 5, 13, 11, white);
    box(x - 6, y - 5, 5, 5, ink);
    box(x - 4, y - 2, 2, 2, mint);
    box(x + 3, y - 2, 2, 2, ink);
    box(x - 4, y + 2, 9, 4, pink);
    box(x - 2, y + 3, 1, 2, ink);
    box(x + 2, y + 3, 1, 2, ink);
    int u = g.direction.x * 11 / (8 * scale), v = g.direction.y * 11 / (8 * scale);
    line(x, y, u, v, ink);
    line(x - 1, y - 1, u, v, mint);
    box(x + u - 1, y + v - 1, 3, 3, white);
    for (auto &e : g.effects)
        if (e.ticks) {
            auto p = e.pos.pixels();
            int a = p.x, b = p.y + hud - 15 + e.ticks;
            if (e.saved) {
                box(a - 4, b, 9, 1, gold);
                box(a, b - 4, 1, 9, gold);
            }
            for (int k = -1; k <= 1; k += 2)
                line(a - 3, b - 3 * k, 6, 6 * k, e.saved ? gold : coral);
        }
    if (g.phase == Phase::Ready) {
        box(77, 42, 166, 23, mint);
        box(78, 43, 164, 21, ink);
        text(101, 46, "COW ATTACK", gold, 3);
        text(81, 78, g.level ? "LEVEL 2   SPLIT HERD" : "LEVEL 1   HOME FIELD", white, 2);
        box(68, 125, 184, 30, ink);
        text(79, 130, "WASD OR ARROWS   MOUSE TO AIM   LEFT FIRE", white);
        text(105, 140, "ENTER TO START", mint, 2);
    } else if (g.phase != Phase::Playing) {
        const char *title = g.phase == Phase::Over    ? "GAME OVER"
                            : g.phase == Phase::Clear ? "FIELD CLEAR"
                                                      : "VICTORY";
        int n = 0;
        while (title[n])
            ++n;
        box(54, 71, 216, 76, shadow);
        box(52, 68, 216, 76, mint);
        box(54, 70, 212, 72, ink);
        text(162 - 8 * n, 77, title, gold, 4);
        if (g.phase != Phase::Over) {
            text(102, 107, "SAVED", white);
            number(126, 107, g.saved, 1, mint);
            text(144, 107, "RESCUE BONUS", white);
            number(198, 107, g.lost ? 0 : 1000, 4, gold);
        } else
            text(118, 107, "THE HERD NEEDS YOU", pink);
        text(104, 125, g.phase == Phase::Clear ? "ENTER FOR NEXT" : "ENTER TO RETRY", mint, 2);
    } else {
        auto p = g.aim.pixels();
        int a = p.x, b = p.y + hud;
        for (int k = -1; k <= 1; k += 2) {
            box(a + 5 * k - 2, b, 5, 1, white);
            box(a, b + 5 * k - 2, 1, 5, white);
        }
    }
    bool hudDirty = false;
    for (int i = 0; i < hud; ++i)
        if (left[i] < width)
            hudDirty = true;
    if (prevScore == g.score && prevLives == g.lives && prevEnemies == g.enemies() &&
        prevLost == g.lost && prevSaved == g.saved && prevLevel == g.level && !hudDirty)
        return;
    prevScore = g.score;
    prevLives = g.lives;
    prevEnemies = g.enemies();
    prevLost = g.lost;
    prevSaved = g.saved;
    prevLevel = g.level;
    box(0, 0, width, hud, ink);
    text(5, 5, "LV", mint);
    number(16, 5, g.level + 1, 1, white);
    text(30, 5, "LIVES", mint);
    number(54, 5, g.lives, 1, white);
    text(69, 5, "SCORE", mint);
    number(93, 5, g.score, 5, gold);
    text(128, 5, "FOES", coral);
    number(150, 5, g.enemies(), 1, white);
    text(166, 5, "SAVED", mint);
    number(192, 5, g.saved, 1, white);
    text(208, 5, "LOST", pink);
    number(230, 5, g.lost, 1, white);
    text(247, 5, "IN DANGER", gold);
    number(289, 5, g.exposed(), 1, white);
    for (int i = 0; i < hud; ++i) {
        left[i] = width;
        right[i] = 0;
    }
}
} // namespace cow
