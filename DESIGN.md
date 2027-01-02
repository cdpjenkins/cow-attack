# Cow Attack

Game design and implementation plan · First playable release

**Cow Attack** is a single-screen, top-down arcade shooter inspired by Jeff Minter’s *Llamatron*. Mr Cow, a mutant cow with a gun strapped to his back, can run towards one calf while firing across the field to protect another. That split between movement and aim is the heart of the game.

The game delivers the same 21 playable levels in C++ on SDL 3 desktops and on a native Atari Falcon. A player should be able to start, lose a life, retry, win or lose the run, and play again on either build.

## Playing a level

Each level opens on a fixed pasture with all calves and enemies visible. There are no obstacles, reinforcements or scrolling. The player can study the field before pressing Enter to start. A small strip above the field shows level, lives, score, enemies left and calves saved, lost and still in danger.

| Input | Action |
| --- | --- |
| Arrow keys or WASD | Walk in eight directions. Opposite inputs cancel and diagonals have the same speed as straight lines. |
| Mouse | Move a visible crosshair independently of walking. The gun tracks it through a full circle. |
| Left mouse button | Fire immediately when ready. Hold for continuous fire. |
| Space | Cycle through collected weapons in order, once per press during play. |
| Enter | Start a ready level, advance after a clear or start a fresh run after victory or game over. |
| Escape | Quit cleanly from any screen. |

Mr Cow stays inside the field. Plasma shots travel in a straight line from the gun towards the crosshair’s position at firing time. Each shot travels up to 112 pixels from its firing position (14 ticks at 200 pixels/s). It disappears sooner at the boundary or on the first enemy hit. Calves are safe from friendly fire. If the crosshair is exactly over the gun, retain the previous aim, initially right.

### Rescue and threats

Calves wander slowly and independently while play is active. Each calf picks a random direction at the start and a new one every 1–3 seconds. It turns back into the field at a hedge. For the MVP, calves neither seek Mr Cow nor flee enemies.

Touching one removes it from danger and awards points. An enemy touching a calf kills it and continues moving. Any live enemy touching Mr Cow costs one life. Most enemies die in one hit. Zombies and medium triangles have 2 health, exploding sheep, medium rats and large triangles 3, giant rats 6 and the Mandelbrot monster 24. They all flash when hit. All but the zombies show a health bar once damaged.

| Enemy | Behaviour | How to read it |
| --- | --- | --- |
| Stampeder | Pursues Mr Cow directly, trampling calves in its path. | Red wedge pointing along its movement. Draw it away from the herd. |
| Rustler | Heads for the nearest exposed calf, then pursues Mr Cow once none remain. Break distance ties by spawn order. | Purple claw with a bright tip facing its target. A purple exclamation mark identifies the calf it is chasing, including on Ready. Intercept it or reach the calf first. |
| Dog | Runs towards the nearest exposed calf at 35 pixels/s. Within 48 pixels of Mr Cow, flees at 65 pixels/s until more than 72 pixels away. Wanders randomly when no calves remain and still avoids Mr Cow. | A gold mark identifies its target. Move in to drive it away, but avoid contact. |
| Snake | Wanders at 6 pixels/s. Locks onto the nearest calf or Mr Cow within 40 pixels, coils for 0.48 seconds, then lunges up to 48 pixels at 180 pixels/s through the original target position. | Dodge sideways when the marker flashes. One shot kills it in any state. |
| Exploding sheep | Trots towards Mr Cow at 26 pixels/s, trampling calves in its path. Explodes when killed. | White fleece with a burning fuse. Shoot it from at least 55 pixels away. |
| Rat | Wanders until it is within 60 pixels of some cheese, then runs over and eats. It moves at 44 pixels/s when small and 34 when medium. A giant heads straight for Mr Cow at 24. | Fat, with a pink tail. It gets bigger with every piece, and bites show in the cheese. Shoot it while it eats. |
| Zombie | Climbs out of the ground, then shambles towards Mr Cow at 11–17 pixels/s. A bitten calf returns as a zombie calf, which moves at 24 pixels/s. | Green with outstretched arms. Disturbed earth shows where one is about to appear. Keep moving and thin them out. |
| Can of fizzy pop | Rolls in a straight line at 36 pixels/s and bounces off the hedges. A hit shakes it up, then it takes off. | Red and silver can. Line it up with other enemies before shooting, then get out of the way. |
| Sierpinski triangle | Glides towards whichever of its three corners leads closest to Mr Cow, pauses, then chooses again. The three sizes move at 20, 32 and 48 pixels/s. Falls apart into three of the next size down. | Glass triangle made of smaller ones, all the way down. It always travels corner first. |
| Mandelbrot monster | Creeps towards Mr Cow at 12 pixels/s, crushing calves in its path. Its contact radius is 12 pixels, twice that of other enemies. | A black Mandelbrot set with colour bands flowing outwards. Keep moving and keep firing. |

A snake stops to eat for two seconds when it kills a calf during a strike. After a miss it rests for one second. Contact is lethal even while wandering, coiling, recovering or eating.

The [arcade sprite system](SPRITES.md) draws Mr Cow as a reddish-brown South Devon cow with small horns and a separately rotating plasma cannon. Calves are smaller with a bright outline. Use a hollow crosshair, high-contrast shots, a rising star on rescue and a fading X on loss. Keep the playfield quiet enough to see a shot passing beside a calf. Use the shared bitmap artwork on both targets.

### Hedges and scenery

A hedge surrounds every level, on all the outermost tiles. It leaves 18 × 10 tiles of field, or 288 × 160 pixels. Nobody can walk through it, foes included, but shots, the laser and shrapnel pass over. A body's whole contact radius stays clear of the hedge. The game rejects a level where anyone starts too close.

The rest of the ground is only for show and changes nothing in the rules. Each level has its own mix of tiles. They all lie flat, so nothing looks as if it might block the way.

### Rats and cheese

A piece of cheese is a background tile, so everything walks over it and shots pass above. A rat looks for some every fourth tick and stops beside it to eat. It takes a bite every 8 ticks, and three bites finish a piece. The bites stay if the rat dies. Two rats at one piece eat it twice as fast, but only the one that takes the last bite grows.

Small, medium and giant rats have 1, 3 and 6 health and contact radii of 4, 7 and 10 pixels. Growing restores full health, and the rat flickers between the two sizes for 12 ticks. A rat of any size is deadly to Mr Cow. Small and medium ones step over calves. Five pieces among four rats allow one or two giants. In 500 simulated games without any shooting, 94% ended up with one and 6% with two. The first appeared after about 12 seconds. The cheese comes back on a retry.

### Shrapnel

A dying sheep throws eight pieces outwards at fixed 45° angles. They travel at 120 pixels/s for 48 pixels, taking 0.4 seconds, and have a contact radius of 1 pixel. Each piece stops at the first enemy, calf or Mr Cow it touches. It does 3 damage to an enemy, which kills anything but the Mandelbrot monster or a healthy giant rat, and sets off other sheep. Enemies killed this way score as usual. The field is not clear until all shrapnel has landed. The pool holds 32 pieces, so a level can have at most four sheep.

### Fizzy pop

A hit from a gun, shrapnel or another can shakes up a rolling can. It rattles on the spot for 12 ticks, with dots marking its course, and ignores further hits. Then it flies in the direction of the first hit at 160 pixels/s for 50 ticks, bouncing off the hedges. It does 8 damage to each enemy it touches, which kills anything but the Mandelbrot monster, and bursts against an enemy that survives. It passes other cans and shakes up any that are rolling. Shots cannot burst it for the first 10 ticks of flight, so holding the trigger does not waste the launch. Shrapnel counts as a shot. A can is worth 150 points when it bursts or runs out of fizz, and enemies it kills score as usual. It is deadly to Mr Cow and calves in every state.

### The horde

Night of the Grazing Dead buries 30 zombies. A wave rises every 100 ticks, with 4 in the first, 6 in the second and up to 8 after that, but never more than 12 zombies at once. They come up near all four hedges in turn, at least 70 pixels from Mr Cow and 44 from any calf. Rising takes 30 ticks. Until then nothing can touch a zombie or be touched by it. Zombies still in the ground count as enemies on the HUD and keep the field from clearing.

Each has one of four speeds, and they push apart when they crowd together. A hit that leaves one alive shoves it back 5 pixels and stops it for 5 ticks. A calf killed by a zombie counts as lost and rises as a zombie calf with 1 health and a contact radius of 4 pixels. The pool of 32 enemies leaves room for a full crowd, the can and every calf.

### Falling apart

A triangle has 3 health and a contact radius of 12 pixels, a fragment 2 and 7, and a shard 1 and 4. Destroying either of the larger two leaves three of the next size exactly where they were in the artwork. They fly out through its corners at 48 pixels/s for 8 ticks, and until then nothing can touch them or be touched by them. This stops one laser pulse, can or burst of shrapnel from destroying two generations, and gives Mr Cow time to step back.

A glide lasts 24, 18 or 14 ticks by size plus up to 5 more at random, then a 6-tick pause. The random part stops the pieces from moving in step. A whole triangle makes 13 kills and never has more than 9 pieces about at once.

### The sun

A level in space can have a sun in the middle, at (160,92), with a radius of 14 pixels. It pulls on Mr Cow, calves, asteroids, plasma and saucers' bullets by 120,000 divided by the square of the distance, in pixels/s². That equals Mr Cow's jet of 120 at 32 pixels, where the glow ends. Saucers and the laser ignore it, and saucers steer round it.

Mr Cow, the calves and the asteroids start with the speed of a circular orbit, all going the same way. Near the edge the pull adds only 8/256 of a pixel each tick, so each thing that drifts also keeps the remainder. Without it, orbits wander.

Touching the sun kills Mr Cow. Calves never fall in, as nothing can push them out of orbit. An asteroid burns up without breaking or scoring. Every shot stops there, including the laser. The pieces of an asteroid fly apart more gently than in other levels, so that fewer fall straight in.

### The enemy limit

The pool holds 32 enemies. Two whole triangles need 18. Night of the Grazing Dead needs 17, for 12 zombies, 4 bitten calves and a can. The game rejects a level that could need more.

Empty slots cost little, because each tick lists the living foes once and the nested loops for shots, shrapnel, calves and contact visit only those. Living ones cost time to move and draw. In Hatari, a full crowd runs at 25 fps in all three colour modes. A pool of 48 with a crowd of 40 ran at 17 fps in true colour and just under 25 fps in 16 colours. See [where the time goes](SPRITES.md#where-the-time-goes).

### Resolving a frame of play

Run these steps once per simulation tick. On both platforms, use the same ordering for close calls.

1. Read movement, aim and fire. Move Mr Cow and all exposed calves, spawn eligible shots, then move enemies towards their targets using the updated positions.
2. Advance shots and test their paths against enemies. Then test launched cans against enemies, and move shrapnel and test it against enemies. Remove defeated enemies before resolving contact. For overlapping hits use the first intersection, then spawn order.
3. If a remaining enemy or a piece of shrapnel touches Mr Cow, resolve death immediately and stop the tick. Death takes priority over a level clear.
4. Rescue calves touching Mr Cow, then remove calves touching enemies or shrapnel. Mr Cow wins a simultaneous rescue. Each calf can be counted only once.
5. Clear the level when **no enemies, no exposed calves and no flying shrapnel remain**. If enemies die first, collect the remaining calves. If the last calf is lost, finish the fight. Even a level with no survivors can be cleared.

Use circular contact areas for actors. Actors can pass through each other. Keep the invariant `saved + lost + exposed = starting calves` throughout each attempt.

### Weapons

Each run starts with plasma. Before obtaining the laser, Mr Cow can find one at (196,92) on Split Herd, (116,92) on Off the Lead and (200,92) on Lunch Break. Contact within 12 pixels collects and equips it. Keep the inventory and selected weapon on retries and level changes. Hide pickups for owned weapons. Switching preserves the current cooldown and any shots in flight.

| Weapon | Range | Interval | Damage | Hit rule |
| --- | --- | --- | --- | --- |
| Plasma | 112 px | 5 ticks | 1 | A bolt travels at 200 px/s and hits only the first foe. |
| Laser | 96 px | 10 ticks | 2 | Each pulse hits every intersecting foe immediately. Its pink and white glow lasts three ticks and deals damage only on the first. |

Both guns ignore calves. To add a gun, extend the Weapon enum before Count, add its firing behaviour in src/game/weapons.cpp, register its sprite in weaponSprite and add its sound cue. The inventory and cycling code use the enum order.

### Tea

A cup waits at (124,92) on Baa Baa Boom, (160,140) on Night of the Grazing Dead and (200,92) on Final Iteration. Contact within 12 pixels drinks it. For 200 ticks, Mr Cow walks at 104 pixels/s and both weapons do double damage. He also grows from 16 × 16 to 24 × 24 pixels, and his collision radius from 6 to 8. Shots keep the strength they were fired with and look gold. A gold bar beneath Mr Cow drains and blinks for the last two seconds. Finishing the level ends the effect.

The first hit while he is big costs him the tea instead of a life. He shrinks, and nothing can hurt him for 25 ticks. He flickers between the two sizes for 12 ticks whenever he grows or shrinks, then blinks for the rest of the safe period. When the tea simply runs out, he shrinks without any protection. The cup returns on a retry.

### Sound cues

Play the full moo on the first Ready screen of a run and on Clear or Victory. Raise the pitch for a rescued calf. A dog killing a calf triggers a bark. Start the hiss when a snake locks its target so the sound and marker give the same warning. The plasma gun has a 160 ms zap and the laser a 270 ms electronic pulse. A short explosion confirms a kill, and a longer, deeper one marks a sheep or the Mandelbrot monster. A hit that an enemy survives makes a dull thud. Drinking tea makes a slurp and a rising wobble as Mr Cow grows. A falling wobble marks him shrinking, with a thud if a hit caused it. A shaken can rattles, fizzes as it takes off and clanks at each hedge and when it is spent. Each wave of zombies brings a groan and falling earth. A zombie dies with a squelch and a grinner with a pop. A flying saucer warbles every 20 ticks while it is about, a small one higher, and its shots buzz. Anything that burns up in the sun sizzles. A rat munches its cheese and squeaks as it grows, more deeply for a giant. Three crunches accompany grazing and stop if Mr Cow dies. A bleat marks each calf loss. Snap when the snake lunges. Play one gallop every 12 ticks while any Stampeder is within 64 pixels. Award a three-note chime with an extra life and a cowbell fanfare with the perfect rescue bonus. A descending moo interrupts action sounds on death. The last life gets a slower game-over moo instead. Different cues can overlap. Simultaneous events of one kind play a single cue.

### Grazing

In Lunch Break, a tuft at (124,92) lies on the way to the western calf. Only Mr Cow interacts with it. Below nine lives, contact commits him to eating for 25 ticks. He can aim but cannot move or shoot. The rest of the field stays active. After one second he gains a life and immediately resumes control. A death during grazing costs a life and forfeits the reward.

The first bite spends the tuft for this run, including retries. An untouched tuft remains available after death. At nine lives Mr Cow passes through it. Grass is optional. If the last objective resolves during grazing, finish the bite before showing the result.

### Lives and scoring

The following values and retry rules are proposed playtest defaults.

- Start a run with three lives and zero points. The Mandelbrot monster is worth 500 points, snakes, small rats and large triangles 200, dogs, exploding sheep and cans 150, medium rats and triangles 100, zombies, giant rats and shards 50, grinners 10, flying saucers 200 and small ones 400, other enemies 100 and rescues 250. A lost calf earns nothing and costs no life.
- Award 1,000 extra points once on clear if every starting calf was saved. Show the rescue tally and bonus on the clear screen.
- Display points as earned. On death, subtract one life and roll the score back to the level-entry total to prevent farming retries. Restore the original layout, calves, enemies and gun cooldown, remove all shots and return to Ready. At zero lives show Game Over instead.
- Carry score and remaining lives into the next level. Clearing the last level shows Victory and the final score. Require a fresh Enter press for each transition.

For example, clearing level one with three kills and two of three calves saved earns 800 points. Saving all three brings the total to 2,050.

## Levels

Use a proposed 320 × 200 logical screen with a 16-pixel HUD and a 320 × 184 playfield. Coordinates below are actor centres measured from the playfield’s top left. Keep starting positions fixed for reproducible testing.

| Level | Mr Cow | Calves | Stampeders | Rustlers | Dogs | Snakes | Sheep | Mandelbrot | Cans | Triangles |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 · Home Field | (160,92) | (90,80), (230,80), (160,148) | (26,26), (294,26), (26,166) | None | None | None | None | None | None | None |
| 2 · Split Herd | (160,92) | (68,60), (252,60), (104,146), (216,146) | (160,24), (160,168) | (24,152), (296,152) | None | None | None | None | None | None |
| 3 · Off the Lead | (160,92) | (96,76), (224,76), (105,143), (215,143), (160,28) | None | None | (24,26), (296,26), (160,168) | None | None | None | None | None |
| 4 · Snake in the Grass | (160,92) | (166,144), (81,86), (79,31), (232,33), (245,92) | None | None | None | (90,143), (30,64), (296,52), (40,156), (272,163) | None | None | None | None |
| 5 · Lunch Break | (160,92) | (68,92), (245,92) | (296,26), (26,160) | None | None | None | None | None | None | None |
| 6 · The Big Cheese | (160,92) | (108,76), (212,76), (108,144), (212,144) | None | (250,24), (40,168) | None | None | None | None | None | None |
| 7 · Baa Baa Boom | (160,92) | (54,100), (118,151), (151,38), (267,41), (268,95) | None | None | None | None | (26,26), (47,24), (290,168), (24,168) | None | None | None |
| 8 · Shaken Not Stirred | (160,92) | (36,40), (284,144), (284,40), (36,144) | None | (160,24), (160,168) | None | None | None | None | (100,26), (220,164), (290,92) | None |
| 9 · Night of the Grazing Dead | (160,92) | (64,48), (256,48), (64,140), (256,140) | None | None | None | None | None | None | (110,22) | None |
| 10 · Three Is a Herd | (160,92) | (100,140), (207,33), (46,149), (286,24) | None | None | None | None | None | None | None | (34,33), (276,162) |
| 11 · Final Iteration | (160,92) | (60,92), (104,24), (264,40), (264,158) | None | None | None | None | (26,26), (26,166) | (292,104) | (200,40) | (294,72), medium |

The Big Cheese also has rats at (24,92), (296,92), (110,26) and (210,168), and cheese centred on (56,40), (264,40), (56,136), (264,136) and (168,152).

Home Field teaches players to steer threats away from calves. Split Herd starts with two simultaneous rescue races. Move towards the lower calves to bring the Rustlers into range. Off the Lead isolates the dogs so players can practise scaring them away from calves. One Small Steer gives them slow, simple asteroids while they learn to drift. Snake in the Grass starts every snake out of striking range, so players can get their bearings before the first dodge. Lunch Break gives players a choice between grazing and racing to the western calf. The Big Cheese makes players choose between the Rustlers and the rats, which only get worse if left alone. Baa Baa Boom starts two sheep close enough to set each other off. Shaken Not Stirred sends two cans up and down between Mr Cow and the calves, and a third straight at him. Night of the Grazing Dead surrounds him with zombies, so the calves come first and the shooting later. Close Encounters brings the first flying saucers one at a time, once players have had two levels to learn to drift. Here Comes the Sun puts everything in orbit, so players can learn about the pull in their own time. They Come in Peace adds small saucers, which punish a steady course, and a sun to hide behind. Three Is a Herd puts the calves in the two corners without a triangle, so clearing one corner at a time is safer than running between them. Final Iteration ends the game with the Mandelbrot monster, a medium triangle, and two sheep and a can that can be used against them. A perfect eleven-level run scores up to 32,350 points, if every rat is shot while small.

Start with speeds of 80 logical pixels per second for Mr Cow, 8 for calves, 30 for Stampeders, 26 for sheep, 44, 34 and 24 for rats by size, 36 for rolling cans, 11–17 for zombies, 25–37 for grinners, 35 and 65 for flying saucers, 70 and 110 for their bullets, 24 for Rustlers, 20, 32 and 48 for triangles, 12 for the Mandelbrot monster and 200 for shots. Fire every 0.2 seconds. Start with contact radii of 6 pixels for Mr Cow and enemies, 12 for the Mandelbrot monster and large triangles, 10 for giant rats, 8 and 5 for flying saucers, 7 for medium rats and triangles, 4 for small rats, shards and calves and 1 for shots. Keep these values in a single shared tuning table.

## Engineering design

The repository starts with a CMake target named `cow_attack` and a C++20 starter in `main.cpp`. Keep that target for desktop. Compile the same gameplay sources for Falcon with a separate cross-build configuration. Confirm the common C++ language subset with a small native build before relying on newer features.

| Component | Responsibility |
| --- | --- |
| `src/game/` | Plain C++ state, level tables, fixed-step update, collision, scoring and transitions. No platform headers or wall-clock reads. |
| `src/view/` | Shared drawing order and bitmap text, with a renderer for true colour and another for 16- and 256-colour bitplanes. Draw directly into the supplied buffer and track changed areas for reuse. |
| `main.cpp` | SDL 3 window, events, timing and rendering. Scale the logical screen with letterboxing and map the mouse through the same viewport. |
| `src/falcon/` | Native executable, display setup, sprite drawing, keyboard and mouse input, clock and restoration on exit. No SDL dependency. |
| `src/ste/` | Display setup and 8-bit DMA sound for the STE, which otherwise shares the Falcon entry point. |
| `tests/` | Headless rule tests and short recorded input sequences with expected state at selected ticks. |

Keep calf movement in a separate shared function so future behaviours can replace wandering without changing rescue, collision or scoring rules. Store each calf’s heading and turn timer in its simulation state. Use the same seeded random generator on both builds. Choose a seed per level, reset it on retry and record it with replay inputs.

Each platform supplies a movement vector, logical crosshair coordinates, fire state and button edges. Preserve short clicks between ticks. Clamp the crosshair to the field and hide the system pointer during play. On Falcon, accumulate mouse deltas if the input interface supplies relative movement.

Start with a 25 Hz simulation and render independently. Use a time accumulator and integer subpixel positions. Normalize aim to the target vector independently of the gun sprite’s visual angle. Preallocate storage for 32 enemies, 8 calves, 16 shots and 32 pieces of shrapnel. Validate layouts against these limits. If the shot pool fills, skip the shot and retry next tick.

### Graphics modes

Every mode is 320 × 200 and runs the same simulation and drawing order.

| Colours | Layout | Artwork |
| ---: | --- | --- |
| 65536 | RGB565, one word per pixel | RGBA sheets |
| 256 | 8 interleaved bitplanes with an 18-bit palette | Generated losslessly from the RGBA sheets |
| 16 | 4 interleaved bitplanes with a 12-bit STE palette | Separate sheets, retouched by hand |

The desktop game selects a mode with `--colours` and uses the Atari screen layout in each. On the Falcon each mode is a separate program containing only its own artwork. COW16.PRG needs a Falcon. COWSTE.PRG is the same 16-colour game for the STE, compiled for a 68000 with its own display setup and 8-bit sound. It still needs [performance work](README.md#atari-ste).

### Native Falcon feasibility

Use a stock Falcon030 as the provisional performance target. Test a native TOS executable, a low-resolution RGB565 display and procedural sprites early. Record the actual toolchain, RAM, monitor and video mode used. Verify simultaneous diagonal movement, aiming and firing, including key releases. Restore the previous display, pointer and any installed input handlers on normal exit and setup failure.

Measure update and draw time separately with the busiest layout and a full shot pool. Aim for 25 presented frames per second within a 40 ms frame budget. If rendering runs over budget, first reduce redraw work and decorative effects. Preserve simulation speed and rules. Use emulation for quick iteration and verify responsiveness and timing on hardware before claiming hardware performance.

## Implementation plan

See [README.md](README.md) for build instructions and measured results. The remaining checks are new-player feedback and physical hardware validation. Each milestone ends with a playable or testable result. Keep both builds working after the first milestone.

- [x] **1. Prove both platform paths.** Replace the sample program with an SDL 3 loop and create the Falcon cross-build. On each, move a placeholder cow, aim a crosshair and fire while walking diagonally. Confirm clean exit, record build commands and measure the Falcon rendering budget.
- [x] **2. Build Home Field.** Add the shared tick, contact tests, shot pool, Stampeder pursuit, random calf wandering and calf outcomes. Run the first layout on both platforms. Demonstrate a rescue, a trampled calf, a last-moment shot and a player death.
- [x] **3. Complete the run.** Add Ready, Playing, Level Clear, Victory and Game Over states. Implement score rollback, bonuses, lives and retries. Add Rustlers and Split Herd. Verify that both winning and exhausting all lives lead to a fresh playable run.
- [x] **4. Make outcomes readable.** Shared sprites, HUD, Rustler target warnings and rescue and loss markers are implemented. The HUD prompts the player to rescue or shoot when only one objective remains. Results show saved and lost calves and explain the perfect rescue bonus.
  - [ ] Validate readability with a new player on both layouts using the playtest below.
- [x] **5. Verify and package.** Tuned both layouts, ran the automated release checks, profiled VGA and RGB in Hatari and verified the macOS and Falcon archives. See the [release record](README.md#original-mvp-test-record-before-bitmap-sprites).
  - [ ] Check responsiveness and timing on a physical Falcon030. Measure with PROFILE.PRG and play all 21 levels with simultaneous keyboard and mouse input.

### First-time player check

Let a new player try both layouts using only the on-screen instructions. Record their first answer to each question before offering help.

| When | Ask | What to look for |
| --- | --- | --- |
| Home Field, after a calf encounter | What happened to that calf? | They distinguish a rescue from a loss using the star, fading X or counters. |
| One objective remains | What do you need to do to finish? | They identify the remaining enemies or calves and the correct count. Try both completion orders. |
| Results after a loss | How could you earn the bonus? | They explain that every calf must survive and be rescued. |
| Split Herd, before pressing Enter | Which calves are in danger first? | They identify both marked calves and can explain what the purple claws will do. |

### Release checks

| Check | Expected result |
| --- | --- |
| Walk diagonally while firing backwards at a moving target | Constant walking speed, independent aim, no stuck keys or disappearing crosshair. |
| Watch calves from Ready through play and a retry | Calves wait for Enter, wander slowly in independent directions and stay inside the field. A retry repeats the initial movement with the same seed. |
| Kill the final enemy with one exposed calf | Play continues until the calf is rescued. |
| Lose one calf or all calves | No life deducted. Clear when all other objectives are resolved, without the bonus. |
| Rescue every calf before the last kill | Clear on the last kill and award the bonus exactly once. |
| Shoot an enemy on a contact tick or reach a calf alongside a Rustler | The shot prevents contact damage. A simultaneous rescue counts as saved. |
| Die after scoring on level two | Lose one life, keep level-one points and restart level two with its original population. |
| Replay identical seeds and tick inputs on both builds | Positions, shot hits, calf counts, lives, score and transitions agree at checkpoints. |
| Finish a run and quit on each platform | Victory and game over both allow replay. Quitting restores the host environment. |

The first playtest should answer whether protecting distant calves while moving feels rewarding, whether Rustlers give enough warning and whether aiming feels precise on Falcon. Defer procedural levels, persistent scores and elaborate visual effects until that loop works.
