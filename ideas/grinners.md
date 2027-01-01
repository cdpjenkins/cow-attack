# Grinners

A grinner is a yellow smiley face, like the ones that were everywhere around 1990. One shot pops it. But there are loads of them, and they all swarm straight at Mr Cow.

All four stages are built, as level 14, which later became level 16. The decisions come first, then what a trial showed, then a [plan in four stages](#plan).

## Decisions

1. Grinners run straight at Mr Cow. They do not dance in formation.
2. Touching one kills Mr Cow.
3. There are 30 in the level, all there from the start. No more arrive. That may change after playing it.
4. Calves are safe from them. In the trial, a swarm that killed calves left almost nobody able to save them all. This way, calves give the player a reason to run through the swarm.
5. They are called grinners. I believe "Smiley" and its logo are trademarks in many countries, so the face is our own drawing too.
6. They get a new level of their own: level 14, **Second Summer of Love**, between Three Is a Herd and Not Slop. That makes 17 levels.

## What a trial showed

I made a rough stand-in from an existing 8 × 8 foe in a copy of the game. The scripted player played each version 300 times with the plasma gun. Here grinners still killed calves.

| Speed in pixels a second | Wins, 30 in all | Wins, 60 in all | Wins, 90 in all |
| --- | ---: | ---: | ---: |
| 15 to 27 | 100% | 100% | 100% |
| 25 to 37 | 100% | 85% | 79% |
| 35 to 47 | 99% | 60% | 50% |
| 45 to 57 | 94% | 12% | 1% |

- **Speed matters most.** Mr Cow walks at 80, so he can always outrun them, but not for ever. Start with 25 to 37.
- **It is quick.** Winning against 30 took 8 seconds on average.
- **Calves:** even at the slowest speed with 30 grinners, every calf was saved in only 26% of games. At 25 to 37 it was 7%.

The scripted player is not a person, so these only say where to start.

With the real foe, which spares calves, and 30 starting in a ring round the field, he always wins and nearly always saves every calf, even if they run at 65 to 77. He is good at running round a swarm while shooting at it. So how hard this is has to be judged by playing it.

### Speed on an STE

| Scene | Rules | Sound | Drawing | Total |
| --- | ---: | ---: | ---: | ---: |
| 30 grinners | 17.7 ms | 0.6 ms | 26.8 ms | 45.1 ms |
| 20 grinners | 13.5 ms | 0.7 ms | 21.4 ms | 35.6 ms |
| Fast Food, for comparison | 15.9 ms | 0.6 ms | 16.3 ms | 32.7 ms |

These are for the real foe, in stage 1. Stage 3 made them [much faster](#stage-3-make-it-fast-on-an-ste-built). Each tick lasts 40 ms, so 30 at once is about 5 ms too slow to show every frame. The game still runs at full speed, but less smoothly until about ten have popped. A Falcon takes 17.7 ms for 30 in true colour, and shows every frame.

## How they work

- **Swarming:** each heads for whichever of Mr Cow and Mr Cat is nearer. They take turns to choose a new direction, each once every four ticks, and run at slightly different speeds. As with zombies, each checks one neighbour a tick and moves apart if they overlap, so that they make a crowd and not a single blob.
- **Popping:** one shot, or anything else that kills a foe. It is worth 10 points.
- **Laser:** it pierces, so it can pop a whole row.
- **Look:** 8 × 8, yellow with a dark outline, two eyes and a smile, rocking from side to side as it runs. They all rock together, at 125 beats a minute. Yellow is also the colour of cheese and buttercups, so the level has neither.
- **Sound:** a small pop.
- **Editor:** grinners and the dance floor are in the palette, which is a tile wider to fit them. Its estimate says 100 wins in 100, saving every calf. That makes the level look far easier than it is, as the scripted player never reacts late.
- **Level file:** `grinner 24 26`, like any other foe. At most two other foes fit beside 30 of them, as the game has room for 32.

## Plan

### Stage 1: the rules, and a level to try (built)

- The new foe, with tests.
- A trial level in `tests/`, drawn with a simple yellow face, for you to play before anything else is settled.

### Stage 2: artwork and sound (built)

- The face, its bobbing and how it pops, in full colour and 16 colours.
- The pop.
- A dance floor: dull blue, purple and teal panels that keep the faces easy to see.

### Stage 3: make it fast on an STE (built)

Every game still plays exactly as before. With 30 grinners on the screen:

| Step | Rules | Foes drawn | Total |
| --- | ---: | ---: | ---: |
| Before | 17.7 ms | 13.6 ms | 44.7 ms |
| Less repeated work | 10.8 ms | 11.2 ms | 35.4 ms |
| Pre-shifted faces | 10.8 ms | 8.0 ms | 32.1 ms |

In real play on the trial level, that is 21.0, 23.5 and then 23.9 frames a second. A Falcon went from 17.7 ms to 14.6 ms in true colour.

- **Rules:** a run of grinners moves in one loop, and no time goes on looking for cans, grenades or snakes in a level without any.
- **Pre-shifted faces:** the processor draws them all together, from copies already shifted to each of the 16 places. Setting up the blitter takes too long for anything so small. The copies take 9 KB of memory and are made when first needed, so the program hardly grows.

### Stage 4: the level (built)

- Second Summer of Love, with the layout and speed from the trial level.
- The level editor and its estimate, the recorded game, test pictures, a profiler scene, the documents and the full checks.

## Ideas for later

- More arrive as others pop. The trial suggests that 60 in all would still be fair.
- They dance: everyone steps on the beat, or they come as a conga line.
- An acid bass line that speeds up as the swarm grows.
- A giant grinner that bursts into small ones.
