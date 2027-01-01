#!/bin/sh
# Run the Falcon and STE diagnostics in Hatari, compare them with the desktop build and
# print frame timings. Run from the project root with CrossMiNT on PATH.
# Point HATARI at a command-line Hatari and TOS at a Falcon-compatible ROM.
# STE_TOS is the ROM for the STE. The default suits EmuTOS, which runs on both.
set -eu
: "${HATARI:=hatari}" "${TOS:?Set TOS to a Falcon-compatible ROM image}" "${STE_TOS:=$TOS}"
cmake --build build --target cow_frames cow_replay
profiles="PROFILE PROF256 PROF16"
make -j4 -f Makefile.falcon $(printf 'build-falcon/%s.PRG ' FRAMES REPLAY $profiles)
make -j4 -f Makefile.ste build-ste/COWSTE.PRG build-ste/PROFSTE.PRG build-ste/FRAMES.PRG build-ste/REPLAY.PRG build-ste/EDGES.PRG build-ste/BLEND.PRG
root=$PWD
work=$(mktemp -d "$root/build/.falcon.XXXXXXXX")
trap 'rm -rf "$work"' EXIT

# Each program gets its own emulated drive, so results cannot be mixed up.
run() {
    machine=falcon rom=$TOS
    if [ "$2" = ste ]; then
        machine=ste rom=$STE_TOS
        set -- "$1" "$2" "$3" rgb
    fi
    mkdir "$work/$1-$2"
    cp "build-$machine/$1.PRG" "$work/$1-$2/"
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$HATARI" --machine $machine --memsize 4 \
        --monitor "${4:-$2}" --tos "$rom" --fast-forward true --confirm-quit false \
        --run-vbls "$3" "$work/$1-$2/$1.PRG" > "$work/$1-$2/log" 2>&1 || true
}
# Emulate everything at once. Timings use the emulated clock, so they do not
# depend on how busy the host is.
run REPLAY vga 4500 &
run FRAMES vga 5700 &
run REPLAY ste 39000 &
run FRAMES ste 5400 &
run PROFSTE ste 36000 &
run EDGES ste 14000 &
run BLEND ste 8000 &
for monitor in vga rgb; do
    for app in $profiles; do
        run "$app" "$monitor" 10000 &
    done
done
(cd "$work" && "$root/build/cow_frames")
wait
for machine in vga ste; do
    cmp tests/replay.expected "$work/REPLAY-$machine/REPLAY.TXT"
done
echo "Replay matches"
for frames in FRAMES.BIN FRAME256.BIN FRAME16.BIN; do
    cmp "$work/$frames" "$work/FRAMES-vga/$frames"
done
cmp "$work/FRAME16.BIN" "$work/FRAMES-ste/FRAME16.BIN"
echo "Frames match"
for test in EDGES BLEND; do
    echo "$test: $(cat "$work/$test-ste/$test.TXT")"
    grep -q "^0 mistakes" "$work/$test-ste/$test.TXT"
done
for monitor in vga rgb; do
    for app in $profiles; do
        sed "s/^/$app $monitor, /" "$work/$app-$monitor/TIMES.TXT"
    done
done
sed "s/^/PROFSTE ste, /" "$work/PROFSTE-ste/TIMES.TXT"
