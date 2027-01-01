#!/bin/sh
# Run from the project root on macOS with CrossMiNT on PATH.
set -eu
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
sh tools/package-macos.sh
make -f Makefile.falcon
make -f Makefile.ste
programs="COW.PRG COW256.PRG COW16.PRG"

mkdir -p build/release
stage=$(mktemp -d build/.release.XXXXXXXX)
trap 'rm -rf "$stage"' EXIT
cp LICENCE "$stage/LICENCE.TXT"
cat > "$stage/controls" <<'TXT'

Enter starts a level, advances or restarts. Escape quits.
Move with WASD or arrows. Aim with the mouse and hold left to fire.
Walk over a laser to equip it. Space cycles through your guns.
Plasma reaches 112 pixels. The laser pierces foes up to 96 pixels away.
Touch calves to rescue them. Purple marks show Rustler targets.
Shoot all enemies and rescue all survivors to finish a level.
Rats grow each time they finish some cheese. Shoot them while they
are small. Snakes eat them too, until they become giants.
Shot sheep explode: keep your distance.
Shot cans of fizzy pop take off the way you shot them and flatten
anything in their path, including you.
Zombies rise in waves and take two plasma shots each. Calves they
catch come back as zombies.
Triangles split into three smaller ones. Finish one family first.
The AI throws grenades that roll and bounce. Shoot them from afar, or
just as it throws them.
Grinners swarm straight at you, but one shot pops each of them. They
do not hurt calves.
In space, the keys push you about. Push the other way to slow down.
Flying saucers aim at where you are, so keep moving. Small ones aim at
where you are going, so keep changing direction. They do not hurt calves.
Mr Cat follows you, shoots at your crosshair and eats rats. Dogs run
from you but chase him, so keep him close. He is worth 500 points if
he survives.
Tea makes you bigger, faster and stronger for eight seconds. A hit
while you are big costs you the tea. Any other hit costs a life and
resets the current level and its points. You have three lives.
Save every calf for a 1000 point bonus.

To play other levels, put them beside the program as LEVELS.TXT. The
file LEVELS.md at the address below explains how to write them.

Copyright (C) 2026 Chris Jenkins. Free software under the GNU General
Public License version 3, with no warranty. See LICENCE.TXT.
Source: https://github.com/cdpjenkins/cow-attack
TXT
sed -i '' 's/$/'"$(printf '\r')"'/g' "$stage/LICENCE.TXT"

# Zip some programs from a build directory, with a readme that starts with standard input.
pack() {
    zip=$1 folder=$2
    shift 2
    mkdir "$stage/$zip"
    cat - "$stage/controls" | sed 's/$/'"$(printf '\r')"'/' > "$stage/$zip/README.TXT"
    cp "$stage/LICENCE.TXT" "$stage/$zip/"
    for program in "$@"; do
        cp "$folder/$program" "$stage/$zip/"
    done
    (cd "$stage/$zip" && zip -q "../$zip.zip" "$@" README.TXT LICENCE.TXT)
    for program in "$@"; do
        unzip -p "$stage/$zip.zip" "$program" | cmp "$folder/$program" -
    done
}
pack Cow-Attack-Falcon build-falcon $programs <<'TXT'
COW ATTACK  /  ATARI FALCON030
Run one of these from TOS or EmuTOS with a colour monitor and a mouse.
  COW.PRG     True colour
  COW256.PRG  256 colours
  COW16.PRG   16 colours
They all need a Falcon. There is a separate version for the STE.
Artwork and sound are embedded. Avoid MIDI use during play.
TXT
pack Cow-Attack-STE build-ste COWSTE.PRG <<'TXT'
COW ATTACK  /  ATARI STE
Run COWSTE.PRG from TOS or EmuTOS with a colour monitor and a mouse.
It needs an STE or Mega STE with at least 1 MB of memory. It uses the
blitter and DMA sound, so it does not run on an ST.
The screen stays black for a few seconds at the start, and crowded
scenes are slow. It has been tested in an emulator only.
Artwork and sound are embedded. Avoid MIDI use during play.
TXT

ditto -c -k --keepParent "build/Cow Attack.app" "$stage/Cow-Attack-macOS.zip"
ditto -x -k "$stage/Cow-Attack-macOS.zip" "$stage/test"
codesign --verify --deep --strict "$stage/test/Cow Attack.app"
SDL_AUDIO_DRIVER=dummy SDL_VIDEODRIVER=dummy "$stage/test/Cow Attack.app/Contents/MacOS/cow_attack" --smoke
mv "$stage"/*.zip build/release/
