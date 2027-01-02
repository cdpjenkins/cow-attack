#pragma once
#include <stdint.h>
#include "audio/mixer.hpp"

namespace cow {
constexpr int width = 320, height = 184, hud = 16, scale = 256, hz = 25;
constexpr int maxFoes = 32, maxCalves = 8, maxShots = 16;
struct Point {
    int x, y;
    Point operator+(Point b) const { return {x + b.x, y + b.y}; }
    Point operator-(Point b) const { return {x - b.x, y - b.y}; }
    Point pixels() const { return {x / scale, y / scale}; }
};
constexpr Point at(int x, int y) { return {x * scale, y * scale}; }
// The field is covered in square tiles. Half of the bottom row is out of sight.
// assets/sprites/tiles.png has a picture of each, in the same order.
constexpr int tileSize = 16, tileColumns = width / tileSize;
constexpr int tileRows = (height + tileSize - 1) / tileSize, tileCount = tileColumns * tileRows;
enum class Tile : uint8_t {
    Grass, LastTuft = 5, // Plain, then several kinds of tuft
    Cheese, BittenCheese, LastBite, Crumbs,
    Hedge, ThickHedge, // Two pictures of the same thing
    Daisies, Buttercups, Clover,
    Blanket, PicnicCrumbs,
    Straw, Mud, Ruts,
    DeadGrass, Slab, Leaves,
    Triangles, Spiral, Dust,
    BluePanel, PurplePanel, TealPanel, // A dance floor
    Void, Stars, BrightStars, MilkyWay, BrightMilkyWay,
    Glow, LastGlow = Glow + 19, // Round a sun, four across and five down. Maps cannot use them.
    Count
};
constexpr bool edible(Tile tile) { return tile >= Tile::Cheese && tile < Tile::Crumbs; }
// Hedges surround every level, and only shots can cross them. Within lies a plain
// rectangle, so anything that walks straight at its target can always get there.
constexpr bool sky(Tile tile) { return tile >= Tile::Void && tile < Tile::Count; }
constexpr bool solid(Tile tile) { return tile == Tile::Hedge || tile == Tile::ThickHedge; }
constexpr int west = tileSize, east = width - tileSize;
constexpr int north = tileSize, south = (tileRows - 1) * tileSize;
struct Field {
    alignas(4) Tile tiles[tileCount]; // Row by row
};
struct Input {
    int dx = 0, dy = 0;
    Point aim = at(220, 92);
    bool fire = false, enter = false, cycle = false;
};
enum class Phase { Ready, Playing, Clear, Victory, Over };
// What the sun's pull has added to a speed but is still too small to count, in parts of a
// unit. Without it, orbits would wander.
struct Grain {
    int16_t x = 0, y = 0;
};
struct Calf {
    Point pos, velocity;
    int turns;
    bool alive;
    Grain grain{};
};
// The sun is always in the middle of the screen.
constexpr Point sunSpot = at(width / 2, height / 2);
constexpr int sunRadius = 14;
constexpr int glowColumns = 4, glowRows = 5, glowLeft = 8, glowTop = 3; // In tiles
enum class FoeType { Stampeder, Rustler, Dog, Snake, Sheep, Mandelbrot, Can, Zombie, ZombieCalf,
                     Rat, BigRat, GiantRat, AI, Grenade, Asteroid, Boulder, Pebble,
                     Grinner, Saucer, SmallSaucer, Triangle, Fragment, Shard };
// A rat turns into the next size up when it finishes a piece of cheese.
constexpr bool isRat(FoeType type) { return type >= FoeType::Rat && type <= FoeType::GiantRat; }
constexpr bool hungry(FoeType type) { return type == FoeType::Rat || type == FoeType::BigRat; }
constexpr bool isSaucer(FoeType type) {
    return type == FoeType::Saucer || type == FoeType::SmallSaucer;
}
// Rats step over calves until they are giants, grenades roll past, and grinners and flying
// saucers only want Mr Cow.
constexpr bool sparesCalves(FoeType type) {
    return hungry(type) || type == FoeType::Grenade || type == FoeType::Grinner || isSaucer(type);
}
// A Sierpinski triangle falls apart into the three smaller ones it is made of.
constexpr bool sierpinski(FoeType type) { return type >= FoeType::Triangle; }
constexpr bool splits(FoeType type) {
    return type == FoeType::Triangle || type == FoeType::Fragment;
}
// Asteroids drift through space, off one side of the screen and back on the other. Each
// breaks into two or three of the next size down.
constexpr bool isRock(FoeType type) { return type >= FoeType::Asteroid && type <= FoeType::Pebble; }
// The foes that belong in space, and nowhere else
constexpr bool spaceborne(FoeType type) { return isRock(type) || isSaucer(type); }
// The most foes that one can turn into.
constexpr int offspring(FoeType type) {
    return type == FoeType::Triangle || type == FoeType::Asteroid ? 9 : type == FoeType::AI ? 5 : type == FoeType::Fragment || type == FoeType::Boulder ? 3 : 1;
}
constexpr int fullHealth(FoeType type) {
    return type == FoeType::Mandelbrot || type == FoeType::AI ? 24
           : type == FoeType::GiantRat ? 6
           : type == FoeType::Sheep || type == FoeType::Triangle || type == FoeType::BigRat ? 3
           : type == FoeType::Zombie || type == FoeType::Fragment || type == FoeType::Saucer ? 2
                                       : 1;
}
// The AI lobs grenades of slop at Mr Cow. They cannot touch anything until they land, and
// then roll straight on, bouncing off the hedges, until the fuse runs out.
constexpr int throwTicks = 4 * hz, thinkTicks = hz, swingTicks = 5, lobTicks = hz, fuseTicks = 2 * hz;
// Flying saucers stay out of sight until it is their turn to come in. Their lights flash
// before each shot.
constexpr int firstSaucerTicks = 5 * hz, nextSaucerTicks = 8 * hz, lightTicks = 8;
enum class SnakeState { Wandering, Preparing, Striking, Recovering, Eating };
struct Snake {
    SnakeState state = SnakeState::Wandering;
    Point lock{}, start{};
    unsigned age = 0;
    bool finished = false;
};
// A can rolls along until a hit shakes it up, then takes off the way it was hit.
enum class CanState { Rolling, Shaken, Launched };
struct Can {
    CanState state = CanState::Rolling;
    unsigned age = 0; // Ticks since it was shaken or launched
};
constexpr unsigned shakeTicks = 12, launchTicks = 2 * hz;
constexpr int maxCheeses = 6, biteTicks = 8;
struct Cheese {
    Point pos{};
    uint8_t tile = 0; // Where it is in the field, which shows how much is left
};
struct Rat {
    int8_t cheese = -1; // The one it is after
    bool eating = false;
    uint8_t chewed = 0; // Ticks since the last bite
};
struct Foe {
    Point pos, velocity;
    FoeType type;
    bool alive;
    bool fleeing = false;
    bool waiting = false; // A saucer that has not come in yet
    uint8_t trigger = 0;  // Ticks until a saucer fires
    int wanderTicks = 0;  // Also until the AI throws, or until a grenade goes off
    unsigned gait = 0;
    Snake snake{};
    int health = 1;
    unsigned hurt = UINT32_MAX; // Ticks since a hit it survived
    Can can{};
    Rat rat{};
    unsigned grown = UINT32_MAX; // Ticks since a rat grew
    // Ticks until a zombie is out of the ground or a piece has flown clear of its
    // triangle. Nothing can touch it, or be touched by it, until then.
    int rising = 0;
    Grain grain{};
    bool solid() const { return alive && !rising && !waiting; }
    bool flashing() const { return isSaucer(type) && trigger && trigger <= lightTicks; }
    bool airborne() const { return type == FoeType::Grenade && wanderTicks > fuseTicks; }
    bool failing() const { return 3 * health <= fullHealth(type); }
    bool thinking() const { return type == FoeType::AI && wanderTicks && wanderTicks <= thinkTicks; }
    bool throwing() const { return type == FoeType::AI && wanderTicks > throwTicks - swingTicks; }
};
// The foes about in one tick, in spawn order, so that nested loops need not visit
// empty slots. Check each with solid() or alive, as some die during the tick.
// Any that appear later in the tick cannot touch anything until the next.
struct Roll {
    Foe *list[maxFoes];
    uint8_t slots[maxFoes]; // Where each one is in the game's own list
    int count = 0;
    bool present[int(FoeType::Shard) + 1]{};
    explicit Roll(Foe (&foes)[maxFoes]) {
        int slot = 0;
        for (auto &f : foes) {
            if (f.alive) {
                present[int(f.type)] = true;
                slots[count] = slot;
                list[count++] = &f;
            }
            ++slot;
        }
    }
    bool has(FoeType type) const { return present[int(type)]; }
    Foe *const *begin() const { return list; }
    Foe *const *end() const { return list + count; }
};
enum class Weapon { Plasma, Laser, Count };
constexpr int weaponCount = int(Weapon::Count);
struct Arsenal {
    bool owned[weaponCount]{true};
    Weapon selected = Weapon::Plasma;
    void cycle();
};
struct Pickup {
    Point pos{};
    Weapon weapon = Weapon::Count;
    bool available() const { return weapon != Weapon::Count; }
};
constexpr int beamTicks = 3;
struct Beam {
    Point start{}, end{};
    int ticks = 0;
    bool strong = false;
};
constexpr int laserRange = 96;
constexpr int plasmaSpeed = 200, plasmaRange = 112;
static_assert(plasmaRange * hz % plasmaSpeed == 0);
struct Shot {
    Point pos, velocity;
    bool active;
    int ticksLeft = plasmaRange * hz / plasmaSpeed;
    bool strong = false; // Fired under the influence of tea
    bool feline = false; // Fired by Mr Cat
    Grain grain{};
};
constexpr int maxShrapnel = 32, shrapnelPieces = 8;
constexpr int shrapnelSpeed = 120, shrapnelRange = 48;
struct Shrapnel {
    Point pos{}, velocity{};
    int ticksLeft = 0; // In flight while positive
    bool slop = false; // From a grenade
    int8_t gunner = -1; // The slot of the saucer that fired it, if it is a bullet
    Grain grain{};
    bool bullet() const { return gunner >= 0; }
};
// Zombies climb out of the ground in waves. No more than a crowd are about at
// once, not counting calves that have joined them.
constexpr int riseTicks = 30, waveTicks = 4 * hz, maxCrowd = 12;
constexpr int partTicks = 8; // While the pieces of a triangle fly apart
constexpr int calfEffectTicks = 15;
struct Effect {
    Point pos;
    int ticks;
    bool saved;
};
// Visual event ages saturate so a completed one-shot never reappears.
struct VisualEvent {
    Point pos{};
    unsigned age = UINT32_MAX;
    void advance() {
        if (age != UINT32_MAX)
            ++age;
    }
};
constexpr int maxLives = 9;
// Something in the field for Mr Cow to eat or drink.
struct Treat {
    Point pos{};
    bool available = false;
};
// Tea makes Mr Cow bigger. The first hit costs him the tea instead of a life
// and then nothing can touch him for a moment.
constexpr int teaTicks = 8 * hz, safeTicks = hz;
constexpr unsigned resizeTicks = hz / 2; // Flicker between sizes
// What the AI says. A later one can interrupt those before it.
enum class Phrase : uint8_t { None, Kicker, Right, Sorry, StepBack, Thinking, Again, Done, Count };
struct Speech {
    Phrase phrase = Phrase::None;
    int ticks = 0;       // Until it stops talking
    int quiet = 0;       // Until it can chat again
    bool faltered = false; // Whether it has said that its health is low
};
// Mr Cow's sidekick. The player only decides where he shoots.
struct Cat {
    Point pos{}, velocity{}, facing = {0, scale};
    Point direction = {8 * scale, 0}; // Of his gun
    bool alive = false;
    int cooldown = 0;
    unsigned gait = 0, flash = UINT32_MAX; // Ticks since he set off or sat down, and since he fired
};
constexpr int catBonus = 500; // For bringing him through a level alive
struct Level;
struct Game {
    Cues sounds = Moo; // Initial Ready screen, then one mask per tick.
    Arsenal arsenal{};
    Pickup pickup{};
    Beam beam{};
    Field field{};
    Cheese cheeses[maxCheeses]{};
    int cheeseCount = 0;
    Treat grass{}, cup{};
    int buried = 0; // Zombies still to rise
    int grazing = 0, tea = 0, safe = 0; // Ticks left
    unsigned resized = UINT32_MAX;       // Ticks since Mr Cow grew or shrank
    VisualEvent extraLife{};
    Speech speech{};
    Phase phase = Phase::Ready;
    int level = 0, lives = 3, score = 0, checkpoint = 0, saved = 0, lost = 0, cooldown = 0;
    uint32_t seed = 1, random = 1;
    Point player{}, aim = at(220, 92), direction = {8 * scale, 0};
    Point facing{0, 1};
    bool space = false; // The keys push Mr Cow about instead of walking him
    Point drift{};      // His speed there
    Grain grain{};
    bool sun = false;   // It pulls on everything that drifts
    int incoming = 0;   // Ticks until the next saucer comes in
    bool walking = false;
    uint32_t poseAge = 0, fieldAge = 0;
    int neighbour = 0; // Which zombie each one makes room for this tick
    Calf calves[maxCalves]{};
    Foe foes[maxFoes]{};
    Shot shots[maxShots]{};
    Shrapnel shrapnel[maxShrapnel]{};
    Cat cat{};
    VisualEvent blasts[maxFoes]{}, death{}, catDeath{};
    unsigned flashAge = UINT32_MAX;
    Point lastFacing{};
    Effect effects[maxCalves]{};
    explicit Game(uint32_t initial = 1);
    static int levelCount();
    void tick(Input input);
    const Calf *targetCalf(const Foe &foe) const;
    Point quarry(Point from) const;    // Whichever of Mr Cow and Mr Cat is nearer
    bool chasesCat(const Foe &dog) const;
    int girth() const; // Mr Cow's collision radius
    int enemies() const; // Not counting grenades
    int exposed() const;
    // To Mr Cow, who can be on both sides of space at once
    Point nearest(Point p) const { return space ? around(p) : p; }
    // Subtracting pointers would divide a 32-bit number.
    int slotOf(const Foe &foe) const {
        return uint16_t(reinterpret_cast<const char *>(&foe) - reinterpret_cast<const char *>(foes)) /
               uint16_t(sizeof(Foe));
    }
    void load(); // Start the level again
    void begin(const Level &level);
    void serve(Point tile); // Put a piece of cheese on a tile, by column and row
    void serve(int tile);
    void lob(const Foe &ai);
    bool ready(const Foe &saucer) const; // To fire
    void shoot(const Foe &saucer);
    void say(Phrase phrase);

  private:
    Point around(Point p) const;
    void resize(Cues cues);
    void fire();
    void moveCat();
    void fireCat(bool trigger);
    void endangerCat(const Roll &roll);
    void resolveShots(const Roll &roll);
    void damage(Foe &foe, int amount, Point direction);
    void destroy(Foe &foe, Cues cues);
    void moveCans(const Roll &roll);
    Foe *spawn(Point pos, FoeType type);
    void split(const Foe &foe);
    void crumble(const Foe &rock);
    void coast(Point push);
    void tumble(Calf &calf);
    void raise(Point pos, FoeType type);
    void raiseWave();
    void admit();
    void burnUp(const Roll &roll);
    void burnFuses(const Roll &roll);
    void explode(Point centre, bool slop);
    void moveShrapnel(const Roll &roll);
    void feedSnakes(const Roll &roll);
};
} // namespace cow
