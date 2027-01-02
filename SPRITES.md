# Cow Attack sprite system

**Art direction A — traditional 16-bit arcade pixel art.** Draw directly overhead, with natural proportions, crisp silhouettes and small clusters of light and shade. Check each design at native size on the 320 × 200 game screen before investing in the animation.

## Art brief

Mr Cow is a friendly South Devon cow. Use the supplied photograph for coat colour, ear shape and the pale muzzle. Give him a warm reddish-brown back, wide ears, two small ivory horns and a pale pink nose. Omit the ear tag and spots. Keep the mutation subtle. From above, the muzzle and ears should identify his facing even when the cannon points backwards. Keep the calves recognisably the same breed, with lighter coats so they stand out on the pasture.

| Asset | Frame size | Readability check |
| --- | --- | --- |
| Mr Cow | 16 × 16 | Head and tail are distinct in all eight directions |
| Big Mr Cow | 24 × 24 | Redrawn for the larger size, with the same clips and headings. Used while the tea lasts. |
| South Devon calf | 8 × 8 | Easy to distinguish from enemies and projectiles |
| Stampeder and Rustler | 8 × 8 | Preserve the red wedge and purple claw silhouettes |
| Dog | 12 × 12 | White blaze and muzzle, brown ears, dark collar and wagging tail. Four running frames per heading. Fleeing advances the animation twice as fast. |
| Background tiles | 16 × 16 | Plain grass and five arrangements of tufts, low in contrast so that nothing gets lost against them. A wedge of cheese, whole, with one bite gone, with two gone and as crumbs. Two pictures of a hedge. Seventeen kinds of scenery, three of them for a dance floor, kept dull so that sprites stand out. Five kinds of sky for levels in space, two of them for the Milky Way. Twenty more make up the glow of the sun, four across and five down. |
| Grass | 12 × 12 | Two swaying frames with yellow tips. Mr Cow dips toward the tuft under a progress bar, then a floating +1 LIFE confirms the reward. |
| Snake | 16 × 16 | Green scales and a forked tongue. Four slither frames, three coil frames, three strike frames and two recovery frames, plus two feeding frames. Flash corners around the locked target position during the warning. |
| Exploding sheep | 14 × 14 | White fleece, dark face and legs, and a burning fuse on its back. Four trotting frames and a red hit flash per heading. |
| Zombie | 14 × 14 | Green head and outstretched arms, torn blue shirt. Four shambling frames and a red hit flash per heading. Six frames climbing out of the earth and a six-frame splat. |
| Zombie calf | 8 × 8 | The calf in rotten green with a bloody muzzle |
| Rat | 8 × 8, 16 × 16 and 24 × 24 | Grey-brown with a pink tail, ears and feet, and red eyes. Two running frames per heading, and a white hit flash for the larger two. |
| Can of fizzy pop | 16 × 16 | Red with a cream stripe that turns as it rolls. Four rolling, two rattling and two flying frames per heading. Foam sprays from the top, which points backwards. A 24 × 24 splash leaves a crushed can. |
| Sierpinski triangles | 32 × 32, 16 × 16 and 8 × 8 | Blue glass, computed from Pascal's triangle. Every size repeats the same 8 × 8 shard, so a triangle matches the pieces that replace it exactly. Four frames move a glint and a fifth is the hit flash. A six-frame shatter. |
| Mandelbrot monster | 32 × 32 | Computed from the real set. Six frames cycle the colour bands outwards and a seventh is the hit flash. It never turns. |
| Grinner | 8 × 9 | A yellow smiley face with a dark outline. Four frames rock it from side to side and lift it a pixel each time it is upright. It pops in four frames of 16 × 16, a ring that swells and breaks up. |
| The AI | 32 × 32 | A boxy grey robot with red eyes, jagged teeth and "AI" on its chest. It faces the player instead of being seen from above, as it never turns and would lose its face. Four patrolling frames, three that count up dots as it thinks, one throwing and a hit flash. An 8 × 8 wisp of smoke rises from its head when its health is low. |
| Slop grenade | 8 × 8 | Brown with a bright green edge. It flashes red, faster as the fuse burns down. |
| Slop | 6 × 6 | Brown with a bright yellow and green edge, and larger than shrapnel so that it stands out. A six-frame 32 × 32 burst has the shape of the big explosion. |
| Mr Cow in space | 16 × 16 | A white suit with orange braces, and his own face behind a glass helmet with a glint on it. A 12 × 12 jet has three flickering frames for each way he can be pushed. |
| Calf in space | 8 × 8 | A white suit and a tiny helmet. It turns head over heels as it drifts. |
| Mr Cat | 16 × 16 | Slate grey, with a white blaze and muzzle, amber eyes, a pink nose, white paws and a thick dark tail hooked at the tip. Four running frames. When he sits, his tail curls round him and he washes his face. A dark edge sets him apart from the rats, which have pink ones. His gun is 14 × 14 at 32 angles, with a pink tip to match his shots. He vanishes in a 20 × 20 puff of fur. |
| Asteroids | 32 × 32, 16 × 16 and 8 × 8 | Grey, lumpy and cratered. They tumble in 16, 16 and 8 frames, but the light always comes from the top left. In 16 colours the shaded side is a chequered pattern, as plain dark blue vanishes against black. |
| Sun | 32 × 32 | Six frames of churning fire with a pale middle and a ragged edge. Asteroids sink into it, as it is drawn on top of them. Its glow is part of the background, so it costs nothing each frame, and ends where the pull beats the jet. In 16 colours the glow is a dotted pattern. |
| Flying saucers | 24 × 16 and 16 × 10 | The large one is silver and violet with a little green pilot under glass, and the small one gold with a green dome. Lights run round the rim, and all flash white and red before a shot. The large one has a hit flash. Like the AI, they are seen from the side. Both blow up in a six-frame 32 × 32 ring of light with bits of hull flying out. |
| Saucer bullet | 6 × 6 | Two pulsing frames, red and orange with a hot middle, unlike anything Mr Cow fires |
| Shrapnel | 4 × 4 | Two spinning gold and orange frames |
| Big explosion | 32 × 32 | Six frames for sheep and the Mandelbrot monster |
| Cup of tea | 14 × 14 | Three frames of rising steam |
| Target mark | 5 × 9 | An exclamation mark over a calf that a foe is after: gold for a dog and violet for a Rustler |
| Strong shot | 6 × 6 | Larger and gold, for shots fired after tea |
| Plasma cannon | 16 × 16 | Visible cyan muzzle, independent of body facing |
| Laser | 16 × 16 | Pink forked muzzle and white core. Use the same artwork in the flashing pickup frame and on the cow. |
| Laser pickup | 21 × 18 | The laser in a panel with a gold rim, then a white one |
| Big plasma cannon and laser | 24 × 24 | The same 32 angles, sized for big Mr Cow |
| Crosshair | 15 × 15 | Four white arms around an open middle, so the target stays visible |
| Bullet | 4 × 4 | Bright against the pasture and enemy sprites |
| Explosion | 16 × 16 | Brief enough to keep nearby threats visible |

The frame sizes are artwork budgets. Support rectangular sprites and keep gameplay collision radii independent of transparent padding. Recheck contact readability when replacing the current enemy art.

## Assets and rendering

1. Store original RGBA PNG sheets under `assets/sprites/`. Use columns for animation frames and rows for directions. A companion manifest records frame dimensions, origins, attachment points, direction mappings, clip names and durations in simulation ticks.
2. Run a host-side converter from CMake and Makefile.falcon. Check sheet dimensions, frame references, origins, durations and alpha values. Accept only fully transparent or opaque pixels initially. Emit the same C++ tables for both targets, with numeric RGB565 values so each compiler handles byte order. Neither executable needs a PNG decoder.
3. Encode each row as opaque runs with an x offset, length and offset into the colour array. Empty rows contain no runs. Preserve all colours, including black. Leave transparent pixels untouched. Compare speed and storage against colour-key drawing on the smallest frames before settling on the encoding.
4. Add sprite drawing to the shared `Canvas` in `src/view/`. Position a frame by its origin, clip runs to the playfield below the HUD and copy visible pixels. Record the area drawn on the active buffer so that the next frame can restore it. Keep the SDL upload and Falcon page flip unchanged.

## Direction and animation

Use eight body directions clockwise from north. Draw north, northeast, east, southeast and south, then mirror the three eastern views where appropriate. Mirror origins and mounts with the artwork using `width - 1 - x`. Keep the last walking direction when idle.

| Clip | Frames | Playback |
| --- | ---: | --- |
| Mr Cow idle | 2 | Loop |
| Mr Cow walk | 4 | Loop |
| Hit | 2 | Once |
| Death | 6 | Once |
| Calf walk | 4 | Loop |
| Calf rescued | 4 | Once |
| Enemy destruction | 6 | Once |

Advance animation on the 25 Hz simulation clock. Rendering the same tick twice must show the same frame. Keep visual effects alive independently of removed actors. Preserve instant life loss and retry rules. Preview hit and death effects against the Ready overlay before choosing their final timing.

Draw the weapon separately at the current body frame’s back mount. Each weapon supplies its own frames, pivot and muzzle positions. Select the nearest of 32 pre-rendered angles, spaced 11.25° apart. Quantise only the artwork. Keep the existing continuous projectile direction and collision origin. Use the visual muzzle for flashes. Test swapping in a second fixture weapon without editing the cow frames.

## Implementation plan

- [x] **1. Engine and converter.** Build a small fixture sheet, converter, clipped blitter and animation player. Test transparent holes, fully transparent rows, overlapping sprites, all four edges, HUD protection and alternating buffers. Compare incremental rendering with a clean redraw.
- [x] **2. Mr Cow and cannon.** Review a native-size arcade pose and an armed diagonal pose before drawing the complete set. Verify all eight movement directions against all 32 aim angles, especially shots fired behind the cow.
- [x] **3. Calves and enemies.** Replace the procedural characters. Test both layouts, Rustler warnings, simultaneous rescues and crowded contact points.
- [x] **4. Effects and verification.** Add the one-shot clips, muzzle flashes and explosions. Verify clipping and cleanup through deaths, retries and level changes. Run the existing replay unchanged and compare desktop and Falcon frames.

Use Hatari as the Falcon reference environment. At each stage measure the full 16-shot Split Herd scene, executable size and sprite storage. Compare against the [MVP measurements](README.md#original-mvp-test-record-before-bitmap-sprites) and the 25 fps target. Start in C++ and profile before considering assembly.

## Editing the sheets

Edit the PNGs in `assets/sprites/` directly for the true-colour and 256-colour modes, and those in `assets/sprites/16/` for the 16-colour mode. Export the first set as non-interlaced 8-bit RGBA. Each entry in `manifest.json` gives the cell size, origin and named clips. Clip values are [first column, frame count, ticks per frame, loop]. Direction entries are zero-based source rows. A negative entry mirrors row `-entry - 1`. Omitted direction lists use all rows in order. Anchors default to the origin, or specify one [x,y] pair per row or a list of pairs per frame in each row. The build generates an atlas header for each colour depth with Python 3 and no external modules. The small rectangular fixture is for tests.

### Background tiles

`tiles.png` is one row of 16 × 16 tiles without transparency, in the same order as `Tile` in `src/game/game.hpp`. It is not in the manifest. The field is 20 tiles across and 11½ down, so only the top half of the last row shows. Hedges fill the outermost tiles. Each level has a [map](LEVELS.md#the-map) with a letter for each tile. The renderer paints them on a clean copy of the field, then draws the line around the edge on top. Each screen buffer remembers which tiles it shows and repaints only those that change. When a new level changes most of them, it repaints up to four rows a frame before play starts and two during play, so the new field wipes in from the top. Painting it all in one frame would interrupt the sound.

| Levels | Scenery |
| --- | --- |
| 1 to 3, 5 and 6 | Daisies, buttercups and clover, in a different mix each time. Level 5 has fallen leaves too. |
| 4 | Scattered stars |
| 7, 10 and 11 | Scraps of checked blanket, with clover on levels 7 and 10 and crumbs on level 11. Among the rats, crumbs would look like eaten cheese. |
| 8 | Straw, dried mud and a cart track |
| 9, 14 and 20 | Stars, with the Milky Way running across them, a different way each time |
| 12 | Dead grass, fallen leaves and grave slabs lying flat |
| 13 | Daisies, buttercups and clover |
| 15 and 21 | Triangles, with spirals on level 21 |
| 16 | A dance floor of blue, purple and teal panels |
| 17 | Scattered stars round the sun |
| 18 | Dead grass and grave slabs, with a muddy track where the AI patrols |
| 19 | Straw, dried mud and scraps of checked blanket |

### Colour modes

All modes share `manifest.json`, so matching sheets must have the same size and layout.

- **65536 colours** converts the RGBA sheets to RGB565. `inks.json` holds the colours used for text, panels and the line around the field. Pasture and Blade must match the plain grass and the tufts in `tiles.png`.
- **256 colours** uses the same sheets and inks. The converter collects every RGB565 colour into a palette, so nothing is lost. It currently needs 166 entries and rejects artwork with more than 256.
- **16 colours** has its own indexed sheets. `assets/sprites/16/palette.json` lists the 16 colours in STE `#rgb` form and assigns an index to each ink. Colour 0 is also the screen border.

The 16-colour sheets have an extra transparent entry, which leaves all 16 colours available for drawing. Save them as non-interlaced indexed or RGBA PNGs using only colours from the palette. The converter matches pixels by colour, so your editor may reorder the palette. After changing a palette colour, update the sheets to match.

`tools/reduce.py` made the first version of the 16-colour sheets. It keeps existing files unless you pass `--force`, which discards any retouching. Add a file name to convert just that sheet. `tools/mandelbrot.py` computes the RGBA sheet for the Mandelbrot monster, and `tools/sierpinski.py` the sheets for the triangles.

Bitplane sprites are at most 32 pixels wide, stored as one or two 16-pixel strips. Each row of a strip stores a mask word, then one word per plane, and is shifted into position when drawn. The renderer remembers which 16-pixel groups changed on each row and restores only those from a clean copy of the field.

### Measured formats and performance

The default format stores opaque runs. Set `"keyed": true` for a dense bitmap. The converter picks an RGB565 value absent from the frame after quantisation, so black and any other visible colour can still appear. The calf, Stampeder, Rustler and bolt use keyed bitmaps. The cow, cannon and effects use runs.

In a Hatari microbenchmark of 5,000 unclipped draws, the bolt took 70 timer ticks with runs and 28 with a colour key. The calf took 117 and 83, and the Rustler took 183 and 81. Each timer tick is 5 ms. The microbenchmark used a simple colour-key loop. The production renderer also clips to the field.

| Stage | COW.PRG bytes | Sprite data bytes | Mean draw time | Presented fps |
| --- | ---: | ---: | ---: | ---: |
| Engine and test fixture | 72,506 | 0 | 23.60 ms | 24.7 |
| Cow and cannon | 91,955 | 17,820 | 22.10 ms | 24.7 |
| Herd, enemies and shots | 96,723 | 22,398 | 10.80 ms | 24.8 |
| Effects and mixed formats | 113,087 | 36,094 | 11.25 ms | 24.8 |

Sprite data counts pixels and run records, excluding descriptors and fixtures. The final format trades some memory for cheaper small sprites. These are 100-frame Split Herd stress runs with 16 shots in Hatari, VGA, 4 MiB, EmuTOS 1.1.1. The final sample took 806 five-millisecond ticks including waits, with 50 ticks in setup and update and 225 in drawing. Presentation remains slightly below the 25 Hz simulation target.

#### With sound and weapons

The same stress run on the five-level game with sound, before adding the 256- and 16-colour modes. Times are per frame.

| Hatari monitor | COW.PRG bytes | Setup and update | Draw | Presented fps |
| --- | ---: | ---: | ---: | ---: |
| VGA | 864,941 | 5.00 ms | 12.50 ms | 24.8 |
| RGB | 864,941 | 4.25 ms | 14.00 ms | 24.8 |

#### Bitplane modes

The same stress run with all three programs.

| Program | Bytes | Sprite data bytes | VGA draw | VGA fps | RGB draw | RGB fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| COW.PRG | 867,193 | 67,125 | 11.95 ms | 24.8 | 13.65 ms | 24.8 |
| COW256.PRG | 886,254 | 89,784 | 10.25 ms | 25.2 | 10.60 ms | 25.1 |
| COW16.PRG | 845,594 | 49,880 | 9.30 ms | 25.0 | 9.15 ms | 25.1 |

Setup and update took 3.95–4.95 ms. The game runs at 25 fps, so figures slightly above that come from the short sample.

The first 256-colour version took 21 ms to draw. Restoring only the changed groups, copying with long moves instead of calling memcpy, and drawing planes in pairs halved that. Unrolling the plane loops was slower.

#### Seven levels

The Split Herd stress run again, then Final Iteration with the Mandelbrot monster, 16 shots, 32 pieces of shrapnel and two big explosions. Every run presented 24.8–25.2 fps.

| Program | Bytes | Sprite data bytes | Split Herd draw, VGA / RGB | Final Iteration draw, VGA / RGB |
| --- | ---: | ---: | ---: | ---: |
| COW.PRG | 964,093 | 86,125 | 12.20 / 12.35 ms | 16.90 / 16.35 ms |
| COW256.PRG | 989,334 | 115,848 | 10.70 / 10.90 ms | 17.30 / 17.40 ms |
| COW16.PRG | 936,949 | 64,360 | 7.75 / 8.95 ms | 14.00 / 14.20 ms |

Setup and update took up to 6.55 ms on Split Herd and 8.65 ms on Final Iteration, so the busiest frames use about 26 ms of the 40 ms budget.

#### Big Mr Cow

The same workloads, with the 24 × 24 cow and cannon in Final Iteration. Every run presented 24.9–25.2 fps.

| Program | Bytes | Sprite data bytes | Split Herd draw, VGA / RGB | Final Iteration draw, VGA / RGB |
| --- | ---: | ---: | ---: | ---: |
| COW.PRG | 1,068,701 | 139,053 | 12.20 / 12.25 ms | 16.65 / 16.85 ms |
| COW256.PRG | 1,136,974 | 212,616 | 10.80 / 11.00 ms | 16.95 / 16.45 ms |
| COW16.PRG | 1,041,413 | 118,120 | 7.85 / 8.95 ms | 14.30 / 14.05 ms |

Setup and update took up to 10.00 ms on Final Iteration, so the busiest frames use about 27 ms of the 40 ms budget.

#### Eight levels

The same workloads, with a can added to Final Iteration. Every run presented 24.8–25.2 fps.

| Program | Bytes | Sprite data bytes | Split Herd draw, VGA / RGB | Final Iteration draw, VGA / RGB |
| --- | ---: | ---: | ---: | ---: |
| COW.PRG | 1,183,957 | 159,739 | 12.30 / 12.40 ms | 16.70 / 17.15 ms |
| COW256.PRG | 1,256,567 | 238,284 | 10.80 / 10.90 ms | 17.10 / 17.05 ms |
| COW16.PRG | 1,149,553 | 132,380 | 7.65 / 8.55 ms | 14.35 / 15.05 ms |

Setup and update took up to 10.65 ms on Final Iteration, so the busiest frames use about 28 ms of the 40 ms budget.

#### Nine levels

The enemy pool grew from 8 to 24, which costs every level a little update time. A third workload shows Night of the Grazing Dead with 16 zombies, 3 zombie calves, a can and big Mr Cow. Every run presented 24.7–25.2 fps.

| Program | Bytes | Sprite data bytes | Split Herd draw, VGA / RGB | Grazing Dead draw, VGA / RGB | Final Iteration draw, VGA / RGB |
| --- | ---: | ---: | ---: | ---: | ---: |
| COW.PRG | 1,330,961 | 176,584 | 12.60 / 11.05 ms | 19.05 / 18.85 ms | 17.40 / 16.70 ms |
| COW256.PRG | 1,403,718 | 256,212 | 11.30 / 11.20 ms | 16.85 / 16.75 ms | 17.45 / 17.20 ms |
| COW16.PRG | 1,288,706 | 142,340 | 8.25 / 7.70 ms | 12.20 / 12.45 ms | 14.35 / 14.30 ms |

Setup and update took up to 13.20 ms on Night of the Grazing Dead and 13.75 ms on Final Iteration, so the busiest frames use about 32 ms of the 40 ms budget.

#### Ten levels

A fourth workload shows Three Is a Herd with all 18 shards, and Final Iteration gained a medium triangle. Every run presented 24.7–25.2 fps. Draw times are VGA / RGB.

| Program | Bytes | Sprite data bytes | Split Herd | Grazing Dead | Three Is a Herd | Final Iteration |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| COW.PRG | 1,379,269 | 183,954 | 12.40 / 10.90 ms | 18.75 / 18.35 ms | 12.90 / 13.05 ms | 18.00 / 18.70 ms |
| COW256.PRG | 1,453,949 | 265,716 | 11.20 / 11.05 ms | 16.80 / 16.60 ms | 12.65 / 13.50 ms | 17.80 / 18.40 ms |
| COW16.PRG | 1,334,696 | 147,620 | 8.20 / 7.80 ms | 12.10 / 12.20 ms | 10.15 / 10.35 ms | 14.90 / 14.95 ms |

Setup and update took up to 11.30 ms on Three Is a Herd and 14.25 ms on Final Iteration, so the busiest frames use about 33 ms of the 40 ms budget.

#### Where the time goes

The setup and update times above overstate the rules. They include reloading the level before every frame, which restarted the zombies' first wave each time, and mixing the sound. The profiler now times each part alone, averaged over 100 repeats without waiting for the screen. These are milliseconds per frame in Hatari with VGA. RGB is within 0.15 ms on every figure.

| Scene | Program | Rules | Sound | Restore field | Paint foes | Paint the rest | Total |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Grazing Dead | COW.PRG | 6.05 | 2.60 | 7.00 | 6.00 | 2.95 | 24.60 |
| | COW256.PRG | 6.15 | 2.60 | 3.85 | 7.65 | 5.00 | 25.25 |
| | COW16.PRG | 6.20 | 2.60 | 2.55 | 5.95 | 4.05 | 21.35 |
| Final Iteration | COW.PRG | 6.05 | 4.45 | 8.85 | 1.65 | 7.55 | 28.55 |
| | COW256.PRG | 5.95 | 4.45 | 4.40 | 2.65 | 11.25 | 28.70 |
| | COW16.PRG | 6.10 | 4.40 | 2.95 | 2.15 | 9.85 | 25.45 |

Listing the living foes once per tick, ruling out distant pairs before multiplying and finding square roots without multiplying cut the rules from 7.20 to 6.05 ms on Grazing Dead and from 7.95 to 6.05 ms on Final Iteration in COW.PRG. Play is unchanged.

#### A crowd of 24

The pool then grew from 24 to 32 enemies and the zombie crowd from 16 to 24. These are milliseconds per frame with VGA. Wave Rising is the single tick, at most once every four seconds, when 16 zombies join 8 others.

| Scene | Program | Rules | Sound | Restore field | Paint foes | Paint the rest | Total |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Grazing Dead | COW.PRG | 7.75 | 3.65 | 7.70 | 8.25 | 2.70 | 30.05 |
| | COW256.PRG | 7.80 | 3.65 | 4.35 | 10.95 | 3.85 | 30.60 |
| | COW16.PRG | 7.85 | 3.65 | 2.55 | 8.30 | 3.15 | 25.50 |
| Wave Rising | COW.PRG | 9.65 | 3.75 | 7.55 | 4.35 | 3.30 | 28.60 |
| | COW256.PRG | 9.75 | 3.75 | 5.45 | 9.20 | 5.30 | 33.45 |
| | COW16.PRG | 9.65 | 3.75 | 3.45 | 6.95 | 4.25 | 28.05 |

Every sustained scene presented 24.6–25.1 fps. Repeating the wave tick without a break dropped COW256.PRG to 19.8 fps, so in play that frame may be late. The programs are 1,381,870, 1,456,541 and 1,337,289 bytes.

#### Restoring the true-colour field

COW.PRG used to repaint each row from its leftmost change to its rightmost, one pixel at a time. It now remembers the rectangle of everything it draws and restores only those, with a separate loop for each width. Restore and total times are milliseconds per frame with VGA.

| Scene | Restore before | Restore after | Total before | Total after |
| --- | ---: | ---: | ---: | ---: |
| Split Herd | 6.60 | 2.95 | 16.35 | 12.90 |
| Grazing Dead | 7.70 | 5.20 | 30.05 | 27.65 |
| Wave Rising | 7.55 | 5.25 | 28.60 | 26.55 |
| Three Is a Herd | 6.20 | 3.05 | 22.00 | 19.05 |
| Final Iteration | 8.80 | 5.70 | 28.50 | 25.55 |

Restoring 20 areas of 14 × 14 pixels took 4.65 ms with one general loop and 2.10 ms with a loop per width, because the bookkeeping for each short row cost more than its pixels. These alternatives were slower on the Falcon, though some looked better on paper:

- Marking 16-pixel groups, as the bitplane modes do. A 14-pixel zombie nearly always straddles two, so Grazing Dead took 6.35 ms and Wave Rising 7.90 ms.
- Unrolling the copies for rows with tufts of grass, which took 6.45 ms on Grazing Dead. The larger loop probably no longer fits the 68030's 256-byte instruction cache.
- Filling straight over the tufts and drawing them again on top, which took 5.40 ms on Grazing Dead and 7.25 ms on Final Iteration.

#### Copying the field instead

COW.PRG now keeps a clean copy of the field, as the other modes do, and always copies from it. It takes 125 KB but lets the field contain anything. Copying a large area takes about 55% longer than filling it with one colour. Most areas are small, though, and working out what to fill cost more than it saved. Restore times are milliseconds per frame with VGA.

| Scene | Fills and tufts | Clean copy | Clean copy with tiles |
| --- | ---: | ---: | ---: |
| Split Herd | 2.90 | 2.20 | 2.30 |
| Grazing Dead | 3.80 | 3.45 | 3.55 |
| Wave Rising | 3.45 | 3.25 | 3.30 |
| Three Is a Herd | 3.10 | 3.00 | 3.00 |
| Final Iteration | 3.20 | 3.15 | 3.10 |
| Stress Test | 5.70 | 4.90 | 4.75 |

The last column includes 0.10 ms to check whether any tiles have changed. Changing every tile takes about 88 ms per buffer, against 56 ms in COW256.PRG and 38 ms in COW16.PRG. Filling plain areas and copying only the rest was slower everywhere, at 4.50 ms on Split Herd.

Hatari gives VGA and RGB nearly the same times, so it may not count the memory that the video chip uses. A real Falcon could be slower.

#### Drawing bitplane sprites

A sprite that straddles two 16-pixel groups used to read its artwork twice, once for each. Reading it once for both cut the frame on Grazing Dead from 30.90 to 29.75 ms in COW256.PRG and from 25.90 to 24.60 ms in COW16.PRG with VGA. About 0.3 ms of the first and 0.4 ms of the second came from faster restoring, probably because the code moved in memory.

These did not help:

- Skipping empty halves or empty rows made no useful difference.
- Unrolling the loop and skipping empty halves together took COW256.PRG to 33.60 ms, probably by outgrowing the instruction cache.
- Pre-shifted sprites could save at most 1.5 ms in either mode, measured by leaving the shifts out. The 68030 shifts by any distance in the same time. Zombies alone would need about 320 KB in 256 colours. A plain 68000 would gain far more.

To repeat the measurements and compare the replay and rendered frames with the desktop build, run `HATARI=/path/to/hatari TOS=/path/to/rom.img sh tools/check-falcon.sh`.

### Verification

Run CTest for clipping, playback, converter validation, weapon alignment, both layouts and the gameplay reference. To compare rendered output, build the two optional diagnostics.

```sh
cmake --build build --target cow_frames
(cd build && ./cow_frames)
make -f Makefile.falcon build-falcon/FRAMES.PRG
```

Run FRAMES.PRG on a writable Hatari drive with at least 24 MiB free. It writes FRAMES.BIN in RGB565, FRAME256.BIN and FRAME16.BIN. If the drive is build-falcon, compare each file as in `cmp build/FRAMES.BIN build-falcon/FRAMES.BIN`. The files contain 97 320 × 200 screens exactly as they appear in Falcon memory. They cover most levels, movement, firing, rescue, loss, explosion, hit, death and retry. Scenes 9 and 10 show the dog-only level at Ready and during pursuit and flight. Scenes 11–14 cover the snake level. Scenes 15–17 show Lunch Break at Ready, during grazing and after the reward. Scenes 18–20 show laser collection, firing and switching back to plasma. Scenes 21–28 cover Baa Baa Boom, with tea, a wounded sheep and a chain of explosions. Scenes 29–34 show the Mandelbrot monster at Ready, creeping, flashing when hit and being blown up. Scenes 35–38 show Mr Cow growing, walking about at full size, being hit and shrinking. Scenes 39–43 show Shaken Not Stirred at Ready, then a can rattling, flying and lying crushed. Scenes 44–48 show Night of the Grazing Dead at Ready, then zombies rising, closing in and turning a calf. Scenes 49–54 show Three Is a Herd at Ready, then a triangle gliding, flashing and falling apart into shards. Scenes 55–60 show The Big Cheese at Ready, then rats eating and growing, and a giant flashing and being shot. Scenes 61–67 show Not Slop at Ready, then the AI thinking, throwing, its grenades in the air and on the ground, and the AI flashing and being destroyed. Scenes 68–71 show Fast Food at Ready, then a snake coiling beside a rat, striking and feeding. Scenes 72–76 show The Milky Way at Ready, then Mr Cow under way, crossing a corner of the screen, breaking two asteroids and catching a calf. Scenes 77–83 show They Come in Peace at Ready, then saucers coming in, flashing, firing, being hit and blowing up. Scenes 84–87 show Here Comes the Sun at Ready, then in orbit, and an asteroid sinking into the sun and burning up. Scenes 88–91 show Raining Cats and Dogs at Ready, then Mr Cat shooting a dog, washing himself and being caught. Scenes 92–94 show When the Cat's Away at Ready, then Mr Cat eating a giant rat and surviving the level. Scenes 95–97 show Second Summer of Love at Ready, then grinners popping and closing in. The expected file sizes are 12,416,000, 6,208,000 and 3,104,000 bytes.

The hit and death clips run for 16 ticks together. The game accepts Enter immediately. Waiting shows the impact at the contact point before the panel appears. Starting the retry clears the animation.
