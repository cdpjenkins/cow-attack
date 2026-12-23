#!/bin/sh
# Run from the project root on macOS with CrossMiNT on PATH.
set -eu
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
sh tools/package-macos.sh
make -f Makefile.falcon build-falcon/COW.PRG

mkdir -p build/release
stage=$(mktemp -d build/.release.XXXXXXXX)
trap 'rm -rf "$stage"' EXIT
cp build-falcon/COW.PRG "$stage/"
cat > "$stage/README.TXT" <<'TXT'
COW ATTACK  /  ATARI FALCON030
Run COW.PRG from TOS or EmuTOS with a colour monitor and a mouse.
Artwork and sound are embedded. Avoid MIDI use during play.

Enter starts a level, advances or restarts. Escape quits.
Move with WASD or arrows. Aim with the mouse and hold left to fire.
Walk over a laser to equip it. Space cycles through your guns.
Plasma reaches 112 pixels. The laser pierces foes up to 96 pixels away.
Touch calves to rescue them. Purple marks show Rustler targets.
Shoot all enemies and rescue all survivors to finish a level.
Save every calf for a 1000 point bonus. A hit costs a life and
resets the current level and its points. You have three lives.
TXT
sed -i '' 's/$/'"$(printf '\r')"'/g' "$stage/README.TXT"
(cd "$stage" && zip -q Cow-Attack-Falcon.zip COW.PRG README.TXT)
ditto -c -k --keepParent "build/Cow Attack.app" "$stage/Cow-Attack-macOS.zip"
ditto -x -k "$stage/Cow-Attack-macOS.zip" "$stage/test"
codesign --verify --deep --strict "$stage/test/Cow Attack.app"
SDL_AUDIO_DRIVER=dummy SDL_VIDEODRIVER=dummy "$stage/test/Cow Attack.app/Contents/MacOS/cow_attack" --smoke
unzip -p "$stage/Cow-Attack-Falcon.zip" COW.PRG > "$stage/test/COW.PRG"
cmp build-falcon/COW.PRG "$stage/test/COW.PRG"
mv "$stage"/*.zip build/release/
