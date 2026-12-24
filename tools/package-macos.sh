#!/bin/sh
# Package the local Homebrew SDL build for Finder.
set -eu
sdl="$(brew --prefix sdl3)"
target="build/Cow Attack.app"
stage=$(mktemp -d build/.package.XXXXXXXX)
app="$stage/Cow Attack.app"
contents="$app/Contents"

# Stage on the same filesystem so publishing only needs directory renames.
cleanup() {
    if [ -d "$stage/previous.app" ] && [ ! -e "$target" ]; then
        mv "$stage/previous.app" "$target" || {
            echo "Previous app preserved at $stage/previous.app" >&2
            return 1
        }
    fi
    rm -rf "$stage"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

mkdir -p "$contents/MacOS" "$contents/Frameworks" "$contents/Resources"
cp build/cow_attack "$contents/MacOS/cow_attack"
cp "$sdl/lib/libSDL3.0.dylib" "$contents/Frameworks/"
cp LICENSE "$contents/Resources/LICENSE.txt"
cp "$sdl/LICENSE.txt" "$contents/Resources/SDL3-LICENSE.txt"
cat > "$contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>cow_attack</string>
<key>CFBundleName</key><string>Cow Attack</string>
<key>CFBundleIdentifier</key><string>game.cowattack.desktop</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleVersion</key><string>1</string>
</dict></plist>
PLIST
bin="$contents/MacOS/cow_attack"
dep=$(otool -L "$bin" | awk '/libSDL3.0.dylib/ {print $1}')
install_name_tool -change "$dep" '@executable_path/../Frameworks/libSDL3.0.dylib' "$bin"
codesign --force --deep --sign - "$app"
codesign --verify --deep "$app"
SDL_AUDIO_DRIVER=dummy SDL_VIDEODRIVER=dummy "$bin" --smoke

# Only replace the existing bundle once the new one passes every check.
if [ -e "$target" ]; then
    mv "$target" "$stage/previous.app"
fi
mv "$app" "$target"
