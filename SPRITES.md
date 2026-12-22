# Cow Attack sprite system

**Art direction A — traditional 16-bit arcade pixel art.** Draw directly overhead, with natural proportions, crisp silhouettes and small clusters of light and shade. Check each design at native size on the 320 × 200 game screen before investing in the animation.

## Art brief

Mr Cow is a friendly South Devon cow. Use the supplied photograph for coat colour, ear shape and the pale muzzle. Give him a warm reddish-brown back, wide ears, two small ivory horns and a pale pink nose. Omit the ear tag and spots. Keep the mutation subtle. From above, the muzzle and ears should identify his facing even when the cannon points backwards. Keep the calves recognisably the same breed, with lighter coats so they stand out on the pasture.

| Asset | Frame size | Readability check |
| --- | --- | --- |
| Mr Cow | 16 × 16 | Head and tail are distinct in all eight directions |
| South Devon calf | 8 × 8 | Easy to distinguish from enemies and projectiles |
| Stampeder and Rustler | 8 × 8 | Preserve the red wedge and purple claw silhouettes |
| Larger enemy | 16 × 16 | Reserved for future designs |
| Plasma cannon | 16 × 16 | Visible cyan muzzle, independent of body facing |
| Bullet | 4 × 4 | Bright against the pasture and enemy sprites |
| Explosion | 16 × 16 | Brief enough to keep nearby threats visible |

The frame sizes are artwork budgets. Support rectangular sprites and keep gameplay collision radii independent of transparent padding. Recheck contact readability when replacing the current enemy art.

## Assets and rendering

1. Store original RGBA PNG sheets under `assets/sprites/`. Use columns for animation frames and rows for directions. A companion manifest records frame dimensions, origins, attachment points, direction mappings, clip names and durations in simulation ticks.
2. Run a host-side converter from CMake and Makefile.falcon. Check sheet dimensions, frame references, origins, durations and alpha values. Accept only fully transparent or opaque pixels initially. Emit the same C++ tables for both targets, with numeric RGB565 values so each compiler handles byte order. Neither executable needs a PNG decoder.
3. Encode each row as opaque runs with an x offset, length and offset into the colour array. Empty rows contain no runs. Preserve all colours, including black. Leave transparent pixels untouched. Compare speed and storage against colour-key drawing on the smallest frames before settling on the encoding.
4. Add sprite drawing to the shared `Canvas` in `src/view/`. Position a frame by its origin, clip runs to the playfield below the HUD and copy visible pixels. Update the existing left and right dirty bounds for each written row on the active buffer. Keep the SDL upload and Falcon page flip unchanged.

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

- [ ] **1. Engine and converter.** Build a small fixture sheet, converter, clipped blitter and animation player. Test transparent holes, fully transparent rows, overlapping sprites, all four edges, HUD protection and alternating buffers. Compare incremental rendering with a clean redraw.
- [ ] **2. Mr Cow and cannon.** Review a native-size arcade pose and an armed diagonal pose before drawing the complete set. Verify all eight movement directions against all 32 aim angles, especially shots fired behind the cow.
- [ ] **3. Calves and enemies.** Replace the procedural characters. Test both layouts, Rustler warnings, simultaneous rescues and crowded contact points.
- [ ] **4. Effects and verification.** Add the one-shot clips, muzzle flashes and explosions. Verify clipping and cleanup through deaths, retries and level changes. Run the existing replay unchanged and compare desktop and Falcon frames.

Use Hatari as the Falcon reference environment. At each stage measure the full 16-shot Split Herd scene, executable size and sprite storage. Compare against the [MVP measurements](README.md#mvp-test-record) and the 25 fps target. Start in C++ and profile before considering assembly.
