#!/bin/sh
# Run the Falcon diagnostics in Hatari, compare them with the desktop build and
# print frame timings. Run from the project root with CrossMiNT on PATH.
# Point HATARI at a command-line Hatari and TOS at a Falcon-compatible ROM.
set -eu
: "${HATARI:=hatari}" "${TOS:?Set TOS to a Falcon-compatible ROM image}"
cmake --build build --target cow_frames cow_replay
profiles="PROFILE PROF256 PROF16"
make -j4 -f Makefile.falcon $(printf 'build-falcon/%s.PRG ' FRAMES REPLAY $profiles)
make -f Makefile.falcon ste-check
root=$PWD
work=$(mktemp -d "$root/build/.falcon.XXXXXXXX")
trap 'rm -rf "$work"' EXIT

# Each program gets its own emulated drive, so results cannot be mixed up.
run() {
    mkdir "$work/$1-$2"
    cp "build-falcon/$1.PRG" "$work/$1-$2/"
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$HATARI" --machine falcon --memsize 4 \
        --monitor "$2" --tos "$TOS" --fast-forward true --confirm-quit false \
        --run-vbls "$3" "$work/$1-$2/$1.PRG" > "$work/$1-$2/log" 2>&1 || true
}
# Emulate everything at once. Timings use the emulated clock, so they do not
# depend on how busy the host is.
run REPLAY vga 1500 &
run FRAMES vga 2700 &
for monitor in vga rgb; do
    for app in $profiles; do
        run "$app" "$monitor" 1500 &
    done
done
(cd "$work" && "$root/build/cow_frames")
wait
cmp tests/replay.expected "$work/REPLAY-vga/REPLAY.TXT"
echo "Replay matches"
for frames in FRAMES.BIN FRAME256.BIN FRAME16.BIN; do
    cmp "$work/$frames" "$work/FRAMES-vga/$frames"
done
echo "Frames match"
for monitor in vga rgb; do
    for app in $profiles; do
        echo "$app $monitor: $(cat "$work/$app-$monitor/TIMES.TXT")"
    done
done
