#!/bin/bash
# Run from the project root. Keep downloaded libraries outside the source tree.
set -euo pipefail
version=$(cat VERSION)
deps="$PWD/build/deps"
mkdir -p "$deps" build/release
dmg="$deps/SDL3-3.4.20.dmg"
if [[ ! -f "$dmg" ]]; then
    curl -fL --retry 2 https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20.dmg -o "$dmg.download"
    mv "$dmg.download" "$dmg"
fi
echo "36b7e4cefcf7d55d227b3df5e686f8f33ab34193173a976445d1b57c80009e44  $dmg" | shasum -a 256 -c -
if [[ ! -d "$deps/SDL3.framework" || ! -f "$deps/SDL3-LICENSE.txt" ]]; then
    mount=$(mktemp -d "$deps/volume.XXXXXX")
    hdiutil attach -readonly -nobrowse -mountpoint "$mount" "$dmg"
    trap 'hdiutil detach "$mount"' EXIT
    ditto "$mount/SDL3.xcframework/macos-arm64_x86_64/SDL3.framework" "$deps/SDL3.framework"
    cp "$mount/LICENSE.txt" "$deps/SDL3-LICENSE.txt"
    hdiutil detach "$mount"
    trap - EXIT
fi
codesign --verify --strict "$deps/SDL3.framework"
stage=$(mktemp -d build/mac.XXXXXX)
app="$stage/Sound Rescue.app"
contents="$app/Contents"
exe="$contents/MacOS/sound-rescue"
mkdir -p "$contents"/{MacOS,Resources,Frameworks}
bash tools/app-info.sh "$contents/Info.plist"
ditto "$deps/SDL3.framework" "$contents/Frameworks/SDL3.framework"
cp "$deps/SDL3-LICENSE.txt" "$contents/Resources/"
cp LICENSE "$contents/Resources/Sound-Rescue-LICENSE.txt"
cp vendor/amber8/include/amber8/LICENSE "$contents/Resources/Amber8-LICENSE.txt"
"${CXX:-c++}" -DSOUND_RESCUE_VERSION="\"$version\"" -std=c++17 -O2 -Wall -Wextra -arch arm64 -arch x86_64 -mmacosx-version-min=11.0 \
    -Isrc -Ivendor/amber8/include -Ivendor/amber8/backends -F"$deps" src/main.cpp -framework SDL3 \
    -Wl,-rpath,@executable_path/../Frameworks -o "$exe"
for arch in arm64 x86_64; do lipo -archs "$exe" | grep -qw "$arch"; done
test "$("$exe" --version)" = "Sound Rescue $version"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
archive="sound-rescue-$version-macos-universal.zip"
ditto -c -k --keepParent --norsrc "$app" "$stage/$archive"
ditto -x -k "$stage/$archive" "$stage/unpacked"
testapp="$stage/unpacked/Sound Rescue.app"
codesign --verify --deep --strict "$testapp"
SDL_VIDEO_DRIVER=dummy "$testapp/Contents/MacOS/sound-rescue" --smoke
SDL_VIDEO_DRIVER=dummy "$testapp/Contents/MacOS/sound-rescue" --smoke --bell47 --plain
mv "$stage/$archive" build/release/
(cd build/release && shasum -a 256 "$archive" > "$archive.sha256" && shasum -a 256 -c "$archive.sha256")
echo "Verified $testapp"
