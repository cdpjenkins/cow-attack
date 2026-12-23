#include "actors.hpp"
#include "atlas.hpp"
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
static void drawSnake(Canvas &canvas, const Foe &foe) {
    const auto &s = foe.snake;
    unsigned side = s.lock.x > s.start.x;
    const Frame *frame = nullptr;
    switch (s.state) {
    case SnakeState::Wandering:
        frame = art::slither.sample(heading(foe.velocity, 8), s.age);
        break;
    case SnakeState::Preparing: {
        frame = art::coil.sample(side, s.age);
        // Fixed corners mark the original target, even after it moves.
        auto p = s.lock.pixels();
        int color = s.age % 4 < 2 ? gold : coral;
        for (int dx = -1; dx <= 1; dx += 2)
            for (int dy = -1; dy <= 1; dy += 2) {
                int x = p.x + 9 * dx, y = maxI(hud, p.y + hud + 9 * dy);
                canvas.box(x - (dx > 0 ? 3 : 0), y, 4, 1, color);
                canvas.box(x, y - (dy > 0 ? 3 : 0), 1, 4, color);
            }
        break;
    }
    case SnakeState::Striking:
        frame = art::strike.sample(heading(s.lock - s.start, 8), s.age);
        break;
    case SnakeState::Recovering:
        frame = art::rest.sample(side, s.age);
        break;
    case SnakeState::Eating:
        frame = art::eat.sample(side, s.age);
        break;
    }
    if (frame)
        canvas.sprite(*frame, foe.pos.pixels());
}

static const Clip &weaponSprite(Weapon weapon) {
    static constexpr const Clip *guns[] = {&art::plasma, &art::laser};
    static_assert(sizeof guns / sizeof *guns == weaponCount);
    return *guns[int(weapon)];
}

static void drawBeam(Canvas &canvas, const Beam &beam) {
    auto [x, y] = beam.start.pixels();
    auto [endX, endY] = beam.end.pixels();
    int sx = endX > x ? 1 : -1, sy = endY > y ? 1 : -1;
    int dx = (endX - x) * sx, dy = (endY - y) * sy;
    int error = dx - dy;
    while (x >= 0 && x < width && y >= 0 && y < height) {
        if (beam.ticks == beamTicks && x && y && x < width - 1 && y < height - 1) {
            // Draw the glow perpendicular to the beam.
            if (dx >= dy)
                canvas.box(x, y + hud - 1, 1, 3, 0xf829);
            else
                canvas.box(x - 1, y + hud, 3, 1, 0xf829);
        }
        canvas.box(x, y + hud, 1, 1, beam.ticks == 1 ? pink : white);
        if (x == endX && y == endY)
            break;
        int twice = 2 * error;
        if (twice > -dy) {
            error -= dy;
            x += sx;
        }
        if (twice < dx) {
            error += dx;
            y += sy;
        }
    }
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

    if (g.pickup.available()) {
        auto p = g.pickup.pos.pixels();
        int rim = g.fieldAge % hz < 13 ? gold : white;
        box(p.x - 10, p.y + hud - 9, 21, 18, rim);
        box(p.x - 9, p.y + hud - 8, 19, 16, ink);
        sprite(*weaponSprite(g.pickup.weapon).sample(4, 0), {p.x - 2, p.y + 2});
    }
    if (g.grass.available)
        sprite(*art::grass.sample(0, g.fieldAge), g.grass.pos.pixels());
    for (int i = 0; i < maxCalves; ++i) {
        const auto &c = g.calves[i];
        if (!c.alive)
            continue;
        int d = c.velocity.x || c.velocity.y ? heading(c.velocity, 8) : 4;
        sprite(*art::calf.sample(d, g.fieldAge + i * 5), c.pos.pixels());
    }
    for (const auto &f : g.foes)
        if (const Calf *target = g.targetCalf(f)) {
            auto [x, y] = target->pos.pixels();
            // Keep the warning inside the pasture even at the top edge.
            int top = y + hud + (y < 15 ? 6 : -13);
            box(x - 2, top - 1, 5, 9, ink);
            box(x - 1, top, 3, 4, f.type == FoeType::Dog ? gold : violet);
            box(x - 1, top + 5, 3, 2, white);
        }
    for (const auto &f : g.foes) {
        if (!f.alive)
            continue;
        if (f.type == FoeType::Snake) {
            drawSnake(*this, f);
            continue;
        }
        Point direction = f.velocity;
        if (!direction.x && !direction.y) {
            const auto *target = g.targetCalf(f);
            direction = (target ? target->pos : g.player) - f.pos;
        }
        const Clip &foe = f.type == FoeType::Dog       ? art::dog
                          : f.type == FoeType::Rustler ? art::rustler
                                                       : art::stampeder;
        sprite(*foe.sample(heading(direction, 8), f.gait), f.pos.pixels());
    }
    if (g.beam.ticks)
        drawBeam(*this, g.beam);
    for (const auto &burst : g.blasts)
        if (auto frame = art::explosion.sample(0, burst.age))
            sprite(*frame, burst.pos.pixels());
    for (const auto &s : g.shots)
        if (s.active)
            sprite(*art::bolt.sample(0, 0), s.pos.pixels());
    const Frame *impact = nullptr;
    if (g.death.age < art::hit.duration() + art::death.duration()) {
        int d = heading(g.lastFacing, 8);
        impact = g.death.age < art::hit.duration()
                     ? art::hit.sample(d, g.death.age)
                     : art::death.sample(d, g.death.age - art::hit.duration());
    }
    if (impact) {
        sprite(*impact, g.death.pos.pixels());
    } else {
        const Clip &pose = g.walking ? art::walk : art::idle;
        auto body = pose.sample(heading(g.facing, 8), g.poseAge);
        Point aim = g.phase == Phase::Ready ? g.aim - g.player : g.direction;
        Point pos = g.player.pixels();
        if (g.grazing) {
            Point tuft = g.grass.pos.pixels();
            bool bite = (g.poseAge / 4) % 2;
            if (bite) {
                pos.x += (tuft.x - pos.x) / 4;
                pos.y += (tuft.y - pos.y) / 4;
            }
            sprite(*art::grass.sample(0, g.fieldAge), tuft);
            int y = tuft.y + hud - 16;
            box(tuft.x - 9, y, 18, 4, ink);
            box(tuft.x - 8, y + 1, 16 * (hz - g.grazing) / hz, 2, mint);
        }
        auto muzzle = drawRider(*this, pos, *body, weaponSprite(g.arsenal.selected), aim);
        if (auto flash = art::flash.sample(0, g.flashAge))
            sprite(*flash, muzzle);
    }
    for (const auto &e : g.effects) {
        if (!e.ticks)
            continue;
        auto p = e.pos.pixels();
        int age = calfEffectTicks - e.ticks;
        if (e.saved)
            p.y = maxI(5, p.y - age);
        if (auto frame = (e.saved ? art::rescue : art::loss).sample(0, age))
            sprite(*frame, p);
    }
    if (g.extraLife.age < hz) {
        auto [x, y] = g.extraLife.pos.pixels();
        x = maxI(1, minI(width - 29, x - 14));
        y = hud + maxI(1, y - 16 - int(g.extraLife.age) / 2);
        box(x - 1, y - 1, 30, 7, ink);
        box(x, y + 2, 3, 1, gold);
        box(x + 1, y + 1, 1, 3, gold);
        text(x + 4, y, "1 LIFE", gold);
    }
    // The simulation already accepts Enter. Only delay the panel, so it
    // cannot obscure an impact at the centre of the field.
    if (!impact && g.phase == Phase::Ready) {
        box(77, 42, 166, 23, mint);
        box(78, 43, 164, 21, ink);
        text(101, 46, "COW ATTACK", gold, 3);
        if (g.level == 4)
            text(68, 68, "LEVEL 5   LUNCH BREAK", white, 2);
        else if (g.level == 3)
            text(44, 68, "LEVEL 4   SNAKE IN THE GRASS", white, 2);
        else if (g.level == 2)
            text(72, 67, "LEVEL 3   OFF THE LEAD", white, 2);
        else
            text(81, 78, g.level ? "LEVEL 2   SPLIT HERD" : "LEVEL 1   HOME FIELD", white, 2);
        box(68, 120, 184, 25, ink);
        if (g.level == 4)
            text(78, 124, g.grass.available ? "EAT GRASS FOR A LIFE   STOP FOR ONE SECOND"
                                           : "GRASS GONE   RESCUE THE CALVES", gold);
        else if (g.level == 3)
            text(78, 124, "DODGE THE MARK   SHOOT THE COILED SNAKE", gold);
        else if (g.level == 2)
            text(82, 124, "DOGS CHASE CALVES   MOVE IN TO SCARE THEM", gold);
        else if (g.level == 1)
            text(84, 124, "PURPLE MARKS SHOW WHICH CALVES TO GUARD", violet);
        else
            text(78, 124, "TOUCH CALVES TO SAVE THEM   CLICK TO SHOOT", white);
        text(105, 134, "ENTER TO START", mint, 2);
        if (g.level == 0)
            text(80, 179, "WASD OR ARROWS TO MOVE   MOUSE TO AIM", white);
        else if (g.pickup.available())
            text(76, 179, "TOUCH THE LASER   SPACE TO SWITCH WEAPONS", gold);
        else if (g.arsenal.owned[int(Weapon::Laser)])
            text(112, 179, "SPACE TO SWITCH WEAPONS", gold);
    } else if (!impact && g.phase != Phase::Playing) {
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
            text(98, 103, "SAVED", white);
            number(122, 103, g.saved, 1, mint);
            text(146, 103, "LOST", white);
            number(166, 103, g.lost, 1, g.lost ? pink : white);
            text(186, 103, "BONUS", white);
            number(210, 103, g.lost ? 0 : 1000, g.lost ? 1 : 4, gold);
            if (g.lost)
                text(92, 114, "SAVE EVERY CALF FOR THE 1000 BONUS", pink);
            else
                text(132, 114, "PERFECT RESCUE", mint);
        } else
            text(118, 107, "THE HERD NEEDS YOU", pink);
        text(104, 125, g.phase == Phase::Clear ? "ENTER FOR NEXT" : "ENTER TO RETRY", mint, 2);
    }
    if (g.phase == Phase::Playing || g.phase == Phase::Ready) {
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
    int exposed = g.exposed();
    if (prevEnemies > 0 && exposed == 0) {
        text(242, 5, "SHOOT", gold);
        number(266, 5, prevEnemies, 1, white);
        text(274, 5, prevEnemies == 1 ? "FOE" : "FOES", gold);
    } else if (prevEnemies == 0 && exposed > 0) {
        text(242, 5, "RESCUE", gold);
        number(270, 5, exposed, 1, white);
        text(278, 5, exposed == 1 ? "CALF" : "CALVES", gold);
    } else {
        text(247, 5, "IN DANGER", gold);
        number(289, 5, exposed, 1, white);
    }
    for (int i = 0; i < hud; ++i) {
        left[i] = width;
        right[i] = 0;
    }
}
} // namespace cow
