# Cow Attack

Rescue the wandering calves and shoot every enemy. A dead calf costs you the perfect rescue bonus, but you can still finish the level. Getting hit costs one of three lives and resets the current field and its points.

Press **Enter** to start, advance or replay. Move with **WASD** or the **arrow keys**, aim with the **mouse**, and hold the **left button** to fire. **Escape** quits. On Split Herd, try shooting at one purple claw while running towards the other.

## Desktop

Use CMake 3.20 or newer, a C++20 compiler and SDL 3 with its CMake package installed. On macOS, Homebrew provides the dependencies via `brew install cmake sdl3`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/cow_attack
```

With a multi-configuration generator, look in the Release subdirectory. On macOS with a single-configuration Homebrew build, run `sh tools/package-macos.sh` to create `build/Cow Attack.app` with SDL bundled. This is an ad hoc signed local build.

## Atari Falcon030

Use the CrossMiNT mintelf compiler and GNU Make. For the local macOS toolchain run the following from the project root.

```sh
export PATH="$HOME/opt/crossmint/gcc-15.2.0-mintelf-20250810-bin-macos/opt/cross-mint/bin:$PATH"
make -f Makefile.falcon
```

Copy **build-falcon/COW.PRG** to the Falcon and launch it from the desktop with a colour monitor and a mouse. All artwork is embedded. Use plain TOS or EmuTOS with exclusive access to the keyboard and mouse. The program temporarily takes over the ACIA interrupt, so avoid concurrent MIDI use. Escape restores the vector and screen. The game uses RGB565 double buffering in ST RAM and centres the 320 × 200 field on VGA. The base runtime avoids requiring an optional FPU.

In Hatari, choose Falcon, 4 MiB ST RAM, VGA and a Falcon-compatible ROM, then open COW.PRG as the program to autostart. A command-line Hatari build can run it directly.

```sh
hatari --machine falcon --monitor vga --tos "$HOME/Dropbox/AtariST/TOS/emutos-1024k-1.1.1/etos1024k.img" "$PWD/build-falcon/COW.PRG"
```

## Verification

The game tests cover close calls, retries, calf wandering, both endings and scoring. The SDL smoke test uses the dummy video driver. The replay test plays both levels via normal inputs from seed 1 and writes checkpoints every eight ticks to `build/REPLAY.TXT`. CTest checks all 32 checkpoints against [the reference trace](tests/replay.expected), as well as the final victory, lives and score.

After an intentional gameplay change, run `ctest --test-dir build -C Release -R replay --output-on-failure` and inspect the differences with `git diff --no-index tests/replay.expected build/REPLAY.TXT`. If the new behaviour is correct, copy the reviewed trace to `tests/replay.expected`, rerun the tests and commit the updated reference alongside the change.

```sh
make -f Makefile.falcon build-falcon/REPLAY.PRG build-falcon/PROFILE.PRG
```

Run each diagnostic separately from a writable Falcon drive. REPLAY.PRG writes REPLAY.TXT. Compare it with the same reference using `cmp tests/replay.expected build-falcon/REPLAY.TXT` if build-falcon is the emulated drive. PROFILE.PRG repeats a full 16-shot Split Herd workload for 100 frames, then writes TIMES.TXT. Elapsed, update and draw counts are in 5 ms units. Update includes resetting the benchmark scene. Elapsed includes presentation and waiting for refresh.

### MVP test record

- Apple silicon macOS, AppleClang 17, SDL 3.4.20 and CMake 4.3.4. All three tests and the packaged app smoke test passed.
- CrossMiNT GCC 15.2.0, command-line Hatari 2.6.1-devel built from the local source, EmuTOS 1.1.1, 4 MiB and VGA. Verified launch, movement, mouse aim, firing, a kill and Escape to the desktop. The 256-tick replay matched the desktop trace byte for byte, with seven rescues, three lives and 4,450 points.
- Hatari stress sample averaged 24.7 fps over 100 frames, with 2.5 ms for setup and update and 23.5 ms for drawing per frame. Physical Falcon timing, RGB monitor output, desktop systems beyond macOS and playtesting with a new player remain unverified.

See [DESIGN.md](DESIGN.md) for the rules, initial tuning and milestones. The shared simulation lives in src/game, the software renderer in src/view, the SDL entry point in main.cpp and the native backend in src/falcon.
