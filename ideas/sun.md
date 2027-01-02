# A sun with gravity

A sun in the middle of the screen pulls on everything that drifts. Mr Cow, the calves and the asteroids start in orbit round it, and bullets bend as they pass.

All five stages are built. Run `./build/cow_attack --level 17` to try the sun, or `./build/cow_attack --levels tests/sun.txt` for three trial levels. The decisions come first, then how it all works, then a [plan in five stages](#plan).

## Decisions

1. The sun pulls Mr Cow, the calves, the asteroids, the saucers' bullets and Mr Cow's own plasma.
2. Mr Cow, the calves and the asteroids all start in orbit.
3. The sun comes first in a new, gentler level with only asteroids, and then in They Come in Peace.
4. Close Encounters, where the saucers first appear, has no sun.

### Also settled

- **Touching the sun** kills Mr Cow. An asteroid burns up and scores nothing.
- **The sun stops every shot**, including the laser, so it is something to hide behind.
- **The laser stays straight.** It hits at once, and this gives it a use that plasma does not have.
- **Saucers have engines**, so the pull does not affect them. They steer around the sun.
- **Name:** the new level is called Here Comes the Sun.
- **Where it goes:** see below.

## The levels

One more level makes 21. The new one goes between Second Summer of Love and Not Slop, so that there are two levels on the ground before space comes back. That breaks the pattern of space once in every five levels. Keeping to it would take four more levels on the ground.

| Level | Name | What is in it |
| ---: | --- | --- |
| 4 | One Small Steer | As now |
| 9 | The Milky Way | As now |
| 14 | Close Encounters | As now, with no sun |
| 17 | Here Comes the Sun | The sun, one large asteroid and two calves. The trial had two asteroids, which was too difficult for a first meeting. |
| 20 | They Come in Peace | The sun, one large asteroid instead of two, two calves and the same three saucers |
| 21 | Final Iteration | As now |

Levels 1 to 16 keep their numbers. Not Slop and When the Cat's Away become 18 and 19.

## The pull

It gets weaker with the square of the distance, as real gravity does. These numbers come from a small simulation outside the game, and the game uses the same strength:

| Distance from the middle | Speed to stay in orbit | Once round | Pull |
| ---: | ---: | ---: | ---: |
| 32 pixels | 61 pixels a second | 3.3 s | 117 |
| 50 | 49 | 6.4 s | 48 |
| 60 | 45 | 8.4 s | 33 |
| 78 | 39 | 12.5 s | 20 |

The sun is 28 pixels across. Mr Cow's jet pushes at 120, so it beats the pull anywhere beyond 32 pixels. From an orbit at 50, he can push straight at the sun for 0.6 seconds and still get away. After 0.8 seconds it is too late.

**Bullets** bend by this much, depending on how close they pass:

| | 40 pixels | 60 pixels | 80 pixels |
| --- | ---: | ---: | ---: |
| Flying saucer's | 68° | 48° | 34° |
| Small saucer's | 28° | 18° | 13° |
| Mr Cow's plasma | 8° | 5° | 3° |

Plasma usually stops sooner than in this table, as it only reaches 112 pixels, so it bends a little less.

## Starting in orbit

Everything goes round the same way. Until something is shot, nobody can hit anybody:

- **Mr Cow and the calves** go round at 50 pixels from the middle, at the same speed. He has to change orbit to catch them, which is the first thing the level teaches.
- **Large asteroids** go round at 78. That leaves 10 pixels clear between them and Mr Cow, and just keeps them on the screen.

Touching nothing is therefore safe, until the saucers arrive in They Come in Peace. That makes a kind start.

## How it fits into the game

- **Level file:** a line that says `sun`, only in a level with `space`. Everything that drifts then starts at the right speed for its distance. The sun is always in the middle.
- **Flaws to report:** anything that starts on the sun, or too far out for its orbit to fit on the screen.
- **Finer speeds:** positions count in 1/256 of a pixel, and so do speeds. Out at 78 pixels the pull adds only 8 of those each tick. Rounded to whole numbers, that orbit wandered between 77 and 97 pixels in the simulation. In steps of 1/16 as big, it stayed between 78 and 80. So each thing that drifts needs to remember a small remainder.
- **Working it out:** a table of the pull at each distance, then two multiplications. That should suit an STE, and gives the same answer on every machine.
- **Crossing an edge:** the pull is the same size on both sides and always towards the middle, so nothing jumps.
- **Editor:** a key adds or removes the sun. It shows each orbit as a faint ring.

## How it turned out

- **Orbits** stay steady for two minutes: Mr Cow between 48.8 and 51.0 pixels from the middle, and large asteroids between 76.8 and 78.5.
- **Asteroids** break up more gently near a sun. Of the medium pieces, 2% burn within 5 seconds and 34% within 30.
- **The scripted player** wins Here Comes the Sun every time and saves every calf. In They Come in Peace it wins 96 times in 100 and saves every calf 83 times.
- **The glow** is made of background tiles, and the sun itself is a sprite, so that it can churn.
- **STE speed:** both levels run at 25 fps in recorded games.

## Things to watch

These were the worries before it was built.

- **The sun does the work.** In the simulation, pieces of a large asteroid flew off at the speeds they have now, added to the speed of its orbit. About 45% were in the sun within 5 seconds and over 90% within 30. Mr Cow could break the large ones and wait. Gentler explosions would keep more pieces in orbit. Scoring nothing for those that burn also helps.
- **Chaos.** The screen is only 184 pixels high. Anything in a wide orbit leaves at the top and comes back at the bottom, and its path is then hard to predict.
- **Calves** cannot steer, so nothing may ever push them out of orbit.
- **Saucers that aim** do not allow for the bend, so they miss more. That could make They Come in Peace easier, and it might not need to lose an asteroid.
- **Telling what is safe:** the sun needs a glow that shows where it starts to be dangerous.
- **The scripted player** must allow for the pull when it looks ahead, both for itself and for everything else.
- **STE speed:** the sun is drawn every frame unless it is made of background tiles. Tiles cost nothing each frame, but could only flicker slowly. Try tiles first.

## Plan

One commit for each stage.

### Stage 1: gravity, and levels to try

- The pull, orbits, the `sun` line and what the sun does to things that touch it, with tests. One checks that orbits stay steady for two minutes.
- Trial levels in `tests/sun.txt`: orbiting with calves only to catch and one asteroid far out, then the two planned levels.
- A plain disc as a stand-in picture.
- **Then you play it, and we settle the strength of the pull, the size of the sun and how asteroids break up before going on.**

### Stage 2: the scripted player

- It allows for the pull, and keeps away from the sun.
- Estimates for the trial levels. The other three levels in space must play exactly as before.

### Stage 3: artwork and sound

- The sun and its glow, in full colour and 16 colours.
- A sizzle when something burns up.

### Stage 4: the levels

- Here Comes the Sun, and the sun in They Come in Peace.
- **Then you play both.**

### Stage 5: the rest

- The editor and its estimate, the recorded game, test pictures, a profiler scene, the documents and the full checks, with timings on both Ataris.

## Ideas for later

- Two suns that circle each other.
- A black hole, which also bends the laser.
- A comet on a long, thin orbit.
- A planet for a saucer to hide behind.
