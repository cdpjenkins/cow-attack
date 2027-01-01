# Mr Cow in space

Mr Cow is in space. The movement keys no longer walk him about: they accelerate him in the direction pressed, and he keeps drifting when they are released. His weapon still fires towards the crosshair.

There are asteroids. A large one breaks into two or three medium ones when shot, a medium one into two or three small ones, and a small one is gone.

This is built. The Milky Way is now level 9, so run `./build/cow_attack --level 9` to play it. Three more levels in space and [flying saucers](flying-saucers.md) came later. The twists at the end are not built.

## Decisions

1. Things that leave one side of the screen come back on the other.
2. There are calves to rescue in space.
3. It is a level or two in the main game, not a separate set.

## Why it is worth doing

It is the biggest change of feel for the least new machinery. In the original *Asteroids* you fire the way you are facing. Here you drift one way and shoot another, which is what Cow Attack is already about.

Much of what it needs exists. The [Sierpinski triangles](../SPRITES.md) already come in 32, 16 and 8-pixel sizes, split when shot and fly apart unharmed for a moment.

## Moving

- **Acceleration:** 120 pixels a second, every second. He reaches his normal walking speed (80) in two thirds of a second, and needs 27 pixels to stop again.
- **Top speed:** 120. Without a limit he would be impossible to control on a field only 320 pixels wide.
- **Drag:** none to begin with. If he is too hard to control, add a little before lowering the acceleration.
- **Shots:** they fly towards the crosshair, whatever his own speed. Adding his speed would be truer to physics, but shots would miss the crosshair.
- **Looks:** a space helmet, and a jet of flame opposite the way he accelerates.

## The edges

There are no hedges in space. Mr Cow, the calves and the asteroids leave on one side and come back on the other, as in *Asteroids*.

Asteroids go completely out of sight before they come back, so they never have to be in two places. Mr Cow would be hard to follow if he did that. He crosses at once instead, and is drawn on both sides while he does. Both sides of him can catch calves and be hit.

Shots stop at the edge, as they do now.

## Asteroids

| Size | Pixels | Speed | Breaks into |
| --- | --- | --- | --- |
| Large | 32 × 32 | 15 to 25 | Two or three medium |
| Medium | 16 × 16 | 25 to 45 | Two or three small |
| Small | 8 × 8 | 40 to 70 | Nothing |

- They drift in straight lines, tumble, and pass through each other.
- One shot breaks any of them. The laser goes through several, which could fill the screen quickly.
- **At most three large ones at once.** Each can become nine small ones, and the game has room for 32 foes. More could drift in as space is made.
- Clearing one large asteroid takes about 10 shots on average, so three take about 29. The scripted player never has more than 16 about at once.

## The calves

Calves drift about in space suits, which stops this from being just *Asteroids* with a cow. Mr Cow has to catch them before an asteroid does. Catching something while you cannot stop quickly is a good challenge, and the scoring and the bonus for saving everyone carry on as they are.

## Things to watch

- **Rules that differ by level:** this is the main design decision. [PLAN.md](../PLAN.md) says that levels cannot change the rules for now. A single `space` line in the level file would be the smallest exception.
- **Hedges:** the level reader insists on a hedge all round, and most of the movement code stops things there. Space levels need another way at each of those places.
- **Scripted player:** it assumes that Mr Cow stops when told to. It has a new way of steering for space: it imagines each way to push, then compares how close that comes to every asteroid and to the nearest calf. It wins 99 times in 100 and saves every calf 62 times.
- **Other foes:** cows' usual enemies do not belong in space. Start with asteroids only. The [UFO](../IDEAS.md#more-foes) was the obvious one to add next, and became the [flying saucers](flying-saucers.md).
- **Fairness:** wrapping can bring an asteroid in right on top of Mr Cow. Losing a life restarts the level, so that would hurt.
- **Background:** stars and planets are tiles, which are painted once and cost nothing per frame. The 16-colour palette already has black and dark blue.
- **STE speed:** it should be close to Three Is a Herd, at about 23 fps, since the sizes and numbers are similar.

## Stages

1. **Try the movement (built):** one space level with stand-in artwork, three large asteroids and no calves yet. Play it, and settle the acceleration and how wrapping feels before going on.
2. **Rules (built):** calves, the level file and tests.
3. **Artwork (built):** Mr Cow's helmet and jet, asteroids, calves in space suits and stars.
4. **The level (built):** start with one, and add a second only if it is fun. This includes the scripted player, the editor, Atari timings and the documents.

## Name

**The Milky Way.** It could hardly be anything else.

## Twists to add later

- Firing pushes Mr Cow backwards.
- A planet or black hole whose gravity bends everything's path.
- Tea makes him accelerate harder.
- He jumps over the moon.
