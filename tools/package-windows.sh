#!/bin/bash
# Cross-build on macOS with the official universal LLVM-MinGW toolchain.
set -euo pipefail
version=$(cat VERSION)
deps="$PWD/build/deps"
mkdir -p "$deps" build/release
stage=$(mktemp -d build/windows.XXXXXX)
llvm=llvm-mingw-20261215-ucrt-macos-universal
sdl=SDL3-devel-3.4.20-mingw.tar.gz
fetch() {
    local file="$deps/${1##*/}"
    if [[ ! -f "$file" ]]; then
        curl -fLsS --retry 2 "$1" -o "$stage/download"
        echo "$2  $stage/download" | shasum -a 256 -c -
        mv "$stage/download" "$file"
    else
        echo "$2  $file" | shasum -a 256 -c -
    fi
}
fetch "https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/$llvm.tar.xz" \
    b4351e7d29b9b0a706802a29e9006b0c617e06608d8d781d521d463c783bf46c
fetch "https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/$sdl" \
    d2d3bf3fb97a90b22e908a306d7362631ef1bab229d988fe6669595dc29cd9ed
if [[ ! -d "$deps/$llvm" ]]; then
    tar -xf "$deps/$llvm.tar.xz" -C "$stage"
    mv "$stage/$llvm" "$deps/"
fi
bin="$deps/$llvm/bin"
sdk=SDL3-3.4.20/x86_64-w64-mingw32
tar -xf "$deps/$sdl" -C "$stage" "$sdk"
sdk="$stage/$sdk"
name="sound-rescue-$version-windows-x64"
out="$stage/$name"
mkdir "$out"
"$bin/x86_64-w64-mingw32-clang++" -DSOUND_RESCUE_VERSION="\"$version\"" \
    -std=c++17 -O2 -Wall -Wextra -mwindows -static -s \
    -Isrc -Ivendor/amber8/include -Ivendor/amber8/backends -I"$sdk/include" \
    src/main.cpp "$sdk/lib/libSDL3.dll.a" -o "$out/sound-rescue.exe"
cp "$sdk/bin/SDL3.dll" "$out/"
cp "$sdk/share/licenses/SDL3/LICENSE.txt" "$out/SDL3-LICENSE.txt"
cp "$deps/$llvm/LICENSE.TXT" "$out/LLVM-MinGW-LICENSE.txt"
cp LICENSE "$out/Sound-Rescue-LICENSE.txt"
cp vendor/amber8/include/amber8/LICENSE "$out/Amber8-LICENSE.txt"

(cd "$stage" && zip -q -X "$name.zip" "$name"/* && unzip -q "$name.zip" -d unpacked)
check="$stage/unpacked/$name"
diff -r "$out" "$check"
for file in sound-rescue.exe SDL3.dll; do
    "$bin/llvm-objdump" -p "$check/$file" > "$stage/$file.info"
    grep -q 'file format coff-x86-64' "$stage/$file.info"
    awk '/DLL Name:/ {print tolower($3)}' "$stage/$file.info" > "$stage/$file.imports"
    while read -r dll; do
        case "$dll" in
            sdl3.dll|kernel32.dll|user32.dll|msvcrt.dll|api-ms-win-crt-*.dll) ;;
            advapi32.dll|gdi32.dll|imm32.dll|ole32.dll|oleaut32.dll|setupapi.dll) ;;
            shell32.dll|version.dll|winmm.dll) ;;
            *) echo "Unexpected dependency in $file: $dll" >&2; exit 1 ;;
        esac
    done < "$stage/$file.imports"
done
grep -qx 'sdl3.dll' "$stage/sound-rescue.exe.imports"
grep -q 'Windows GUI' "$stage/sound-rescue.exe.info"
mv "$stage/$name.zip" build/release/
echo "Verified build/release/$name.zip"
