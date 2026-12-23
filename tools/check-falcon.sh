#!/bin/sh
# Run the Falcon diagnostics in Hatari, compare them with the desktop build and
# print frame timings. Run from the project root with CrossMiNT on PATH.
# Point HATARI at a command-line Hatari and TOS at a Falcon-compatible ROM.
set -eu
: "${HATARI:=hatari}" "${TOS:?Set TOS to a Falcon-compatible ROM image}"
cmake --build build --target cow_frames cow_replay
make -f Makefile.falcon build-falcon/FRAMES.PRG build-falcon/REPLAY.PRG build-falcon/PROFILE.PRG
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
run REPLAY vga 2400
cmp tests/replay.expected "$work/REPLAY-vga/REPLAY.TXT"
echo "Replay matches"
run FRAMES vga 2400
(cd "$work" && "$root/build/cow_frames")
cmp "$work/FRAMES.BIN" "$work/FRAMES-vga/FRAMES.BIN"
echo "Frames match"
for monitor in vga rgb; do
    run PROFILE "$monitor" 2000
    echo "$monitor: $(cat "$work/PROFILE-$monitor/TIMES.TXT")"
done
