# Flying saucers, and more levels in space

Space comes round once in every five levels, and gets harder each time. The later visits bring two new foes that shoot at Mr Cow: a flying saucer, and a small one that is faster and aims better.

All five stages are built. Run `./build/cow_attack --level 14` to meet the saucers, or `./build/cow_attack --levels tests/saucers.txt` for four trial levels. The decisions come first, then how it all works, then a [plan in five stages](#plan).

[A sun with gravity](sun.md) came later. It moved They Come in Peace to level 20 and took away one of its asteroids, so the level numbers below are out of date.

## Decisions

1. Three new levels in space join [The Milky Way](cow-in-space.md), which makes four.
2. Saucer bullets do not hurt calves. Calves cannot dodge, and asteroids already threaten them.
3. Saucer bullets do not break asteroids. They pass over them.
4. The first two levels in space have no saucers at all. They are hard to deal with at first, so learn to drift before meeting one on level 14.
5. Saucers fly in after a few seconds, and are not there at the start. The level ends when they and all the asteroids are gone.

### Also settled

- **Touching a saucer** kills Mr Cow, but saucers pass over calves and asteroids without harm. Otherwise one could wipe out the herd without anybody meaning it to.
- **Bullets cannot be shot down.** They are small and quick, so this would mostly be luck.

## The levels

The 16 levels on the ground and four in space make 20.

| Level | Name | What is in it |
| ---: | --- | --- |
| 4 | One Small Steer | Three medium asteroids and two calves, to learn how to drift |
| 9 | The Milky Way | As it is now: three large asteroids and three calves |
| 14 | Close Encounters | Two large asteroids, then two flying saucers, one after the other |
| 19 | They Come in Peace | Two large asteroids, then a flying saucer and two small ones |

The ground levels keep their order, and Final Iteration is still last:

| | Ground levels | Then, in space |
| --- | --- | --- |
| 1 to 3 | Home Field, Split Herd, Off the Lead | One Small Steer |
| 5 to 8 | Snake in the Grass, Lunch Break, The Big Cheese, Baa Baa Boom | The Milky Way |
| 10 to 13 | Fast Food, Shaken Not Stirred, Night of the Grazing Dead, Raining Cats and Dogs | Close Encounters |
| 15 to 18 | Three Is a Herd, Second Summer of Love, Not Slop, When the Cat's Away | They Come in Peace |
| 20 | Final Iteration | |

### How hard is the first one?

The scripted player tried some layouts 300 times each:

| Layout | Wins | Saves every calf |
| --- | ---: | ---: |
| The Milky Way, for comparison | 99% | 62% |
| Three medium asteroids, two calves | 100% | 89% |
| Four medium asteroids, two calves | 100% | 84% |
| Four medium asteroids, three calves | 100% | 64% |
| One large asteroid, two calves | 99% | 90% |

As built:

| Level | Wins | Saves every calf |
| --- | ---: | ---: |
| One Small Steer | 100% | 88% |
| The Milky Way | 99% | 62% |
| Close Encounters | 98% | 86% |
| They Come in Peace | 99% | 88% |

The two with saucers save more calves than The Milky Way because they have two calves and two large asteroids, and not three of each. Their danger is to Mr Cow, and the scripted player dodges bullets far better than people do.

Three medium ones are clearly easier than The Milky Way, and leave large asteroids as something new for level 9. The scripted player handles drifting far better than somebody doing it for the first time, so this needs playing.

## The two saucers

They should feel different, so that the small one is not just a faster copy.

| | Flying saucer | Small flying saucer |
| --- | --- | --- |
| Size | 24 × 16 | 16 × 10 |
| Speed | 35 pixels a second | 65 |
| Movement | Crosses the screen, weaving gently up and down | Changes direction suddenly, every second or so |
| Aims | At where Mr Cow is | At where he will be if he keeps drifting |
| How to beat it | Keep moving | Keep changing direction |
| Bullet speed | 70 | 110 |
| Time between shots | 2 seconds | 1.5 seconds |
| Hits to destroy | 2 | 1 |
| Points | 200 | 400 |

Mr Cow's top speed in space is 120, and his plasma travels at 200. Play has not changed any of these.

**Flying in**
- A saucer comes in from the side, out of sight to begin with. The first arrives after 5 seconds, and each of the others 8 seconds after the one before. If nothing else is left to shoot, the next comes at once.
- The FOES counter includes them from the start, so that an empty screen does not look like a finished level.
- After that, a saucer leaves on one side and comes back on the other, as asteroids do.

**Being fair**
- It waits a second after coming into sight before its first shot.
- Its lights flash for a third of a second before each shot. The aim is fixed when it fires, not when it starts to flash.
- It does not fire when Mr Cow is within 60 pixels, as he could not get out of the way in time.
- At most two bullets from each saucer are in the air at once.
- Like Mr Cow's shots, bullets stop at the edge of the screen. So saucers aim straight at him on the screen, and never across an edge.

**Bullets** are bright orange-red. Plasma is pale blue and the laser is pink, so nobody should mistake them for his own.

## How it fits into the game

- **Bullets** can share the 32 places for shrapnel, which already flies straight, stops at the edge and kills Mr Cow. They need a mark of their own, so that they skip calves and foes, as the AI's slop has now. There is no shrapnel in space, so there is always room.
- **Level file:** `saucer 20 60` and `smallsaucer 300 120`, like any other foe. The position says which side it comes from and how far down. They arrive in the order they are listed, and are only allowed in space.
- **Room for foes:** each saucer counts as one. Two large asteroids count as 18, so there is plenty of space under the limit of 31.
- **Editor:** both saucers go in the palette. It should show where they will come in.
- **Same on every machine:** the usual rules apply, such as never drawing two random numbers in one call.

## Things to watch

- **The scripted player** only knows about asteroids. It must learn to avoid bullets, or the estimates will mean nothing. Even then it reacts at once and never panics, so real play decides how hard the saucers are.
- **Waiting about:** if the asteroids go quickly, the gap before the next saucer could be dull. That is why it comes at once when nothing else is left.
- **Hiding at the edge:** bullets stop there and Mr Cow does not, so crossing over is a way to escape. That seems a good trick to learn, unless it makes saucers harmless.
- **Losing a life** starts the level again, saucers and all. They must not make level 19 too long to repeat.
- **STE speed:** The Milky Way shows nearly every frame, and this adds only a few sprites. Four recorded games ran at 24.8 to 25 frames a second on all four levels.
- **Level numbers move.** All but levels 1 to 3 get a new one, which affects the README and other guides, test scenes, the profiler and the recorded game. Links such as `?level=14` will open something else.

## Plan

One commit for each stage.

### Stage 1: the saucers, and a level to try

- Both foes and their bullets, with tests.
- Trial levels in `tests/saucers.txt`: one for each saucer, and one for both.
- Plain blocks as stand-in pictures.
- **Then you play it, and we settle the speeds, the aim and the arrival times before going on.**

### Stage 2: the scripted player

- It avoids bullets and saucers, and goes after saucers.
- Estimates for the trial levels, and for The Milky Way to see that it is no worse.

### Stage 3: artwork and sound

- Both saucers, their flashing lights, the bullets and how they blow up, in full colour and 16 colours.
- A shot, and a warble while a saucer is about. The small one's is higher.

### Stage 4: the easy level

- One Small Steer and the new order of the levels up to The Milky Way.
- **Then you play the first ten levels,** as somebody new to the game would.

### Stage 5: the other two levels

- Close Encounters and They Come in Peace, which completes the 20.
- The editor and its estimate, the recorded game, test pictures, a profiler scene, the documents and the full checks, with timings on both Ataris.

## Ideas for later

- The small saucer takes over when the big one is destroyed.
- Saucers fire at each other if Mr Cow gets between them.
- A saucer beams up a calf, as the [UFO](../IDEAS.md#more-foes) in the list of ideas does.
- A mother ship, as a boss for the last level in space.
