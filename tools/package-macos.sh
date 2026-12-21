#!/bin/sh
# Package the local Homebrew SDL build for Finder.
set -eu
app="build/Cow Attack.app"
contents="$app/Contents"
sdl="$(brew --prefix sdl3)"
mkdir -p "$contents/MacOS" "$contents/Frameworks" "$contents/Resources"
cp build/cow_attack "$contents/MacOS/cow_attack"
cp "$sdl/lib/libSDL3.0.dylib" "$contents/Frameworks/"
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
SDL_VIDEODRIVER=dummy "$bin" --smoke
