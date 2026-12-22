#!/bin/bash
# Cross-compile against local Amber8 Pi OS snapshots. Never package the sysroots.
set -euo pipefail
version=$(cat VERSION)
tools=${PI_TOOLCHAINS:-../tiroknee/amber8/build/toolchains}
case "$1" in
    armv6)
        root="$tools/pi-sysroot"
        arch=arm-linux-gnueabihf
        cpu=(-mcpu=arm1176jzf-s -mfpu=vfp -mfloat-abi=hard -marm)
        loader=ld-linux-armhf.so.3
        emulation=armelf_linux_eabi
        ;;
    arm64)
        root="$tools/arm64-sysroot"
        arch=aarch64-linux-gnu
        cpu=(-march=armv8-a)
        loader=ld-linux-aarch64.so.1
        emulation=aarch64linux
        ;;
    *) echo "Expected armv6 or arm64" >&2; exit 1 ;;
esac
inc="$root/usr/include"
lib="$root/usr/lib/$arch"
gcc=("$root/usr/lib/gcc/$arch"/*)
if [[ ${#gcc[@]} != 1 || ! -f "$gcc/libgcc.a" ]]; then
    echo "Expected one GCC snapshot in $root. See README.md for setup." >&2
    exit 1
fi
lld="$tools/emsdk/upstream/bin/lld"
[[ -x "$lld" ]] || lld=lld
name="sound-rescue-$version-pi-$1"
mkdir -p build/release
stage=$(mktemp -d build/pi.XXXXXX)
dir="$stage/$name"
mkdir "$dir"
"${PI_CXX:-clang++}" --target="$arch" "${cpu[@]}" --sysroot="$root" -nostdinc++ \
    -isystem "$inc/c++/${gcc##*/}" -isystem "$inc/$arch/c++/${gcc##*/}" \
    -isystem "$inc/$arch" -isystem "$inc" -isystem "$root/include" \
    -Isrc -Ivendor/amber8/include -Ivendor/amber8/backends -D_REENTRANT \
    -DSOUND_RESCUE_VERSION="\"$version\"" -std=c++17 -O2 -fPIE -Wall -Wextra \
    -c src/main.cpp -o "$stage/main.o"
"${PI_LLD:-$lld}" -flavor gnu -m "$emulation" -pie -z relro -z now -s \
    --dynamic-linker "/lib/$loader" "$lib/Scrt1.o" "$lib/crti.o" "$gcc/crtbeginS.o" \
    "$stage/main.o" -L"$lib" -L"$root/lib/$arch" -l:libSDL3.so.0 -l:libstdc++.so.6 \
    -l:libm.so.6 -l:libgcc_s.so.1 -l:libc.so.6 "$gcc/libgcc.a" \
    "$gcc/crtendS.o" "$lib/crtn.o" -o "$dir/sound-rescue"
file "$dir/sound-rescue"
cp LICENSE "$dir/"
cp vendor/amber8/include/amber8/LICENSE "$dir/Amber8-LICENSE.txt"
printf 'Sound Rescue %s (%s)\nRequires Raspberry Pi OS with SDL3 (libSDL3.so.0).\nRun ./sound-rescue from a graphical session. Use WASD to fly and Space for the basket.\n' "$version" "$arch" > "$dir/README.txt"
COPYFILE_DISABLE=1 tar -czf "$stage/$name.tar.gz" -C "$stage" "$name"
tar -xOzf "$stage/$name.tar.gz" "$name/sound-rescue" | cmp - "$dir/sound-rescue"
bash tools/package-deb.sh "$1" "$dir"
mv "$stage/$name.tar.gz" build/release/
