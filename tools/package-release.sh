#!/bin/sh
# Run from the project root on macOS with CrossMiNT on PATH.
set -eu
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
sh tools/package-macos.sh
make -f Makefile.falcon
programs="COW.PRG COW256.PRG COW16.PRG"

mkdir -p build/release
stage=$(mktemp -d build/.release.XXXXXXXX)
trap 'rm -rf "$stage"' EXIT
for program in $programs; do
    cp "build-falcon/$program" "$stage/"
done
cp LICENCE "$stage/LICENCE.TXT"
cat > "$stage/README.TXT" <<'TXT'
COW ATTACK  /  ATARI FALCON030
Run one of these from TOS or EmuTOS with a colour monitor and a mouse.
  COW.PRG     True colour
  COW256.PRG  256 colours
  COW16.PRG   16 colours, STE low resolution. Needs a Falcon.
Artwork and sound are embedded. Avoid MIDI use during play.

Enter starts a level, advances or restarts. Escape quits.
Move with WASD or arrows. Aim with the mouse and hold left to fire.
Walk over a laser to equip it. Space cycles through your guns.
Plasma reaches 112 pixels. The laser pierces foes up to 96 pixels away.
Touch calves to rescue them. Purple marks show Rustler targets.
Shoot all enemies and rescue all survivors to finish a level.
Shot sheep explode: keep your distance.
Shot cans of fizzy pop take off the way you shot them and flatten
anything in their path, including you.
Zombies rise in waves and take two plasma shots each. Calves they
catch come back as zombies.
Triangles split into three smaller ones. Finish one family first.
Tea makes you bigger, faster and stronger for eight seconds. A hit
while you are big costs you the tea. Any other hit costs a life and
resets the current level and its points. You have three lives.
Save every calf for a 1000 point bonus.

Copyright (C) 2026 Chris Jenkins. Free software under the GNU General
Public License version 3, with no warranty. See LICENCE.TXT.
Source: https://github.com/cdpjenkins/cow-attack
TXT
sed -i '' 's/$/'"$(printf '\r')"'/g' "$stage/README.TXT" "$stage/LICENCE.TXT"
(cd "$stage" && zip -q Cow-Attack-Falcon.zip $programs README.TXT LICENCE.TXT)
ditto -c -k --keepParent "build/Cow Attack.app" "$stage/Cow-Attack-macOS.zip"
ditto -x -k "$stage/Cow-Attack-macOS.zip" "$stage/test"
codesign --verify --deep --strict "$stage/test/Cow Attack.app"
SDL_AUDIO_DRIVER=dummy SDL_VIDEODRIVER=dummy "$stage/test/Cow Attack.app/Contents/MacOS/cow_attack" --smoke
for program in $programs; do
    unzip -p "$stage/Cow-Attack-Falcon.zip" "$program" > "$stage/test/$program"
    cmp "build-falcon/$program" "$stage/test/$program"
done
mv "$stage"/*.zip build/release/
