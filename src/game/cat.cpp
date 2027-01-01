#include "movement.hpp"

// Mr Cat goes where he likes, near Mr Cow but never right beside him. He eats rats and keeps
// out of trouble. He is only as good at that as his reactions are quick.
namespace cow {
namespace {
constexpr int run = 88;
constexpr unsigned ponder = 8; // Ticks between decisions
// How many ticks ahead he looks. The first is for a dog that would otherwise run right through
// him unseen, as the two of them close by 50 pixels between decisions.
constexpr int ahead[] = {ponder / 2, ponder, 2 * ponder};
constexpr int looks = sizeof ahead / sizeof *ahead;
constexpr int nearby = 30, astray = 66; // How close to Mr Cow is too close, or too far
constexpr int leash = 100; // How far from Mr Cow he will go for a rat
constexpr int sight = 72, horizon = 110; // How far away trouble can matter, and start

// Sitting still comes first. It is often the best, so the rest are soon ruled out.
struct Steps {
    Point of[9]{};
    constexpr Steps() {
        constexpr Point ways[] = {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
        for (int i = 0; i < 8; ++i)
            of[i + 1] = motion(at(32 * ways[i].x, 32 * ways[i].y), run);
    }
};
constexpr Steps steps;
// Somewhere to keep away from, at each of those times, in pixels
struct Hazard {
    int16_t x[looks], y[looks];
    int16_t reach, weight;
};
struct Hazards {
    static constexpr int most = 48;
    Hazard list[most];
    int count = 0;
    const Point centre;
    const Box view;
    explicit Hazards(Point cat) : centre(cat), view(cat, sight) {}
    void add(Point now, Point velocity, int reach, int weight) {
        if (count == most)
            return;
        Hazard &h = list[count];
        bool seen = false;
        for (int i = 0; i < looks; ++i) {
            const Point p{now.x + times(velocity.x, ahead[i]), now.y + times(velocity.y, ahead[i])};
            seen |= view.contains(p);
            h.x[i] = p.x / scale;
            h.y[i] = p.y / scale;
        }
        h.reach = reach;
        h.weight = weight;
        count += seen;
    }
    // Something too quick to dodge once it is close, so keep off its whole path.
    void lane(Point from, Point velocity, int stride, int steps, int reach) {
        for (int i = 0; i < steps; ++i) {
            add(from, {}, reach, 4);
            from = from + Point{times(velocity.x, stride), times(velocity.y, stride)};
        }
    }
};
void notice(const Foe &f, Hazards &hazards) {
    constexpr int room = 8; // Between him and anything dangerous
    const int reach = radius(f.type) + catBody + room;
    switch (f.type) {
    case FoeType::Snake:
        if (f.snake.state == SnakeState::Preparing || f.snake.state == SnakeState::Striking) {
            hazards.lane(f.snake.start, motion(f.snake.lock - f.snake.start, strikeRange * hz / 4), 1,
                         5, reach);
            return;
        }
        hazards.add(f.pos, f.velocity, reach + 10, 2);
        return;
    case FoeType::Can:
        if (f.can.state != CanState::Rolling) {
            hazards.lane(f.pos, f.velocity, 3, 4, reach);
            return;
        }
        break;
    case FoeType::Grenade:
        if (f.airborne()) {
            const int left = f.wanderTicks - fuseTicks;
            hazards.add(f.pos + Point{times(f.velocity.x, left), times(f.velocity.y, left)}, {},
                        reach + 10, 3);
            return;
        }
        // Get well away before it goes off.
        if (f.wanderTicks < hz / 2)
            hazards.add(f.pos, f.velocity, shrapnelRange, 2);
        hazards.lane(f.pos, f.velocity, 4, 4, reach);
        return;
    case FoeType::Sheep:
        // Somebody may shoot it at any moment.
        hazards.add(f.pos, f.velocity, shrapnelRange + catBody, 1);
        break;
    default:
        break;
    }
    if (f.rising)
        hazards.add(f.pos, {}, reach, 4);
    else
        hazards.add(f.pos, f.velocity, reach, 4);
}
} // namespace

void Game::moveCat() {
    ++cat.gait;
    if (remainder(fieldAge, ponder) == 1) {
        Hazards hazards(cat.pos);
        // Rats are not trouble but dinner. Go for the nearest, unless it would lead him astray.
        const Foe *rat = nullptr;
        int nearest = sight * sight * 256;
        for (const auto &f : foes)
            if (f.alive && isRat(f.type) && touches(f.pos, player, leash))
                if (const int distance = square(f.pos - cat.pos); distance < nearest) {
                    nearest = distance;
                    rat = &f;
                }
        const Box around(cat.pos, horizon), beside(cat.pos, shrapnelRange);
        for (const auto &f : foes)
            if (f.alive && !isRat(f.type) && (around.contains(f.pos) || f.type == FoeType::Grenade))
                notice(f, hazards);
        for (const auto &piece : shrapnel)
            if (piece.ticksLeft && beside.contains(piece.pos))
                hazards.lane(piece.pos, piece.velocity, 3, 3, catBody + 6);
        const Point friendly = player.pixels();
        Point choice{};
        int least = 0x7fffffff;
        for (int n = rat ? -1 : 0; n < 9; ++n) {
            const bool pounce = n < 0;
            const Point step = pounce ? motion(rat->pos + rat->velocity + rat->velocity - cat.pos, run) : steps.of[n];
            // Prefer to sit still, or else to carry on the same way.
            int cost = pounce                                                 ? -1
                       : !step.x && !step.y                                   ? 0
                       : step.x == cat.velocity.x && step.y == cat.velocity.y ? 20
                                                                              : 60;
            // Turning back looks foolish, and gets him caught if he keeps doing it.
            if (!pounce && times(step.x / 16, cat.velocity.x / 16) + times(step.y / 16, cat.velocity.y / 16) < 0)
                cost += 500;
            Point p[looks];
            for (int i = 0; i < looks; ++i)
                p[i] = clear(cat.pos + Point{times(step.x, ahead[i]), times(step.y, ahead[i])}, catBody).pixels();
            const Point d = p[looks - 1] - friendly;
            const int away = times(d.x, d.x) + times(d.y, d.y);
            if (pounce)
                ;
            else if (away < nearby * nearby)
                cost += (nearby * nearby - away) >> 1;
            else if (away > astray * astray)
                cost += (away - astray * astray) >> 2;
            for (const Hazard *h = hazards.list, *end = h + hazards.count; h != end && cost < least; ++h)
                for (int i = 0; i < looks; ++i) {
                    const int x = p[i].x - h->x[i], y = p[i].y - h->y[i];
                    if (!within(x, h->reach) || !within(y, h->reach))
                        continue;
                    const int deep = times(h->reach, h->reach) - times(x, x) - times(y, y);
                    if (deep > 0)
                        cost += times(deep, h->weight) << (i < looks - 1 ? 2 : 1);
                }
            if (cost < least) {
                least = cost;
                choice = step;
            }
        }
        const bool still = !choice.x && !choice.y;
        if (still != (!cat.velocity.x && !cat.velocity.y))
            cat.gait = 0;
        cat.velocity = choice;
        if (!still)
            cat.facing = choice;
    }
    cat.pos = clear(cat.pos + cat.velocity, catBody);
}
// He fires where the player is aiming, but only half as often as Mr Cow and always plasma.
void Game::fireCat(bool trigger) {
    if (cat.flash != UINT32_MAX)
        ++cat.flash;
    const Point delta = aim - cat.pos;
    if (square(delta))
        cat.direction = motion(delta, plasmaSpeed);
    if (cat.cooldown)
        --cat.cooldown;
    if (!trigger || cat.cooldown)
        return;
    for (auto &s : shots)
        if (!s.active) {
            s = {cat.pos, cat.direction, true};
            s.feline = true;
            sounds |= Plasma;
            cat.flash = 0;
            cat.cooldown = 2 * hz / 5;
            return;
        }
}
// Whatever would hurt Mr Cow kills him, except for rats, which he eats.
void Game::endangerCat(const Roll &roll) {
    bool struck = false;
    const Box reach(cat.pos, catBody + widest);
    for (Foe *f : roll) {
        if (!reach.contains(f->pos) || !f->solid() || f->airborne() ||
            !touches(cat.pos, f->pos, catBody + radius(f->type)))
            continue;
        if (isRat(f->type)) {
            // Eaten, so nothing is left to explode.
            destroy(*f, Chewing);
            blasts[slotOf(*f)] = {};
            continue;
        }
        struck = true;
        if (f->type == FoeType::Grenade)
            destroy(*f, Splat);
        if (f->type == FoeType::Snake && f->snake.state == SnakeState::Striking) {
            f->snake.state = SnakeState::Eating;
            f->snake.age = 0;
            f->velocity = {};
        }
    }
    for (auto &piece : shrapnel)
        if (piece.ticksLeft && !struck && touches(cat.pos, piece.pos, catBody + 1)) {
            piece.ticksLeft = 0;
            struck = true;
        }
    if (!struck)
        return;
    cat.alive = false;
    catDeath = {cat.pos, 0};
    sounds |= Yowl;
}
} // namespace cow
