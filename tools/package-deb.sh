#!/bin/bash
# Build a Debian 2.0 archive with macOS bsdtar, without root or a Linux host.
set -euo pipefail
umask 022
version=$(cat VERSION)
case "$1" in
    armv6) arch=armhf ;;
    arm64) arch=arm64 ;;
    *) exit 1 ;;
esac
src=$2
deb="sound-rescue-${version}-${arch}.deb"
work=$(mktemp -d build/deb.XXXXXX)
data="$work/data/usr"
mkdir -p "$work/control" "$data/bin" "$data/share/applications" "$data/share/doc/sound-rescue"
install -m 755 "$src/sound-rescue" "$data/bin/sound-rescue"
cat "$src/LICENSE" "$src/Amber8-LICENSE.txt" > "$data/share/doc/sound-rescue/copyright"
cat > "$data/share/applications/sound-rescue.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Sound Rescue
Comment=Fly a helicopter and rescue survivors in Puget Sound
Exec=sound-rescue
Icon=applications-games
Terminal=false
Categories=Game;ArcadeGame;
DESKTOP

# Debian sorts ~rc before the corresponding stable version.
cat > "$work/control/control" <<CONTROL
Package: sound-rescue
Version: ${version/-/~}
Architecture: $arch
Section: games
Priority: optional
Maintainer: tiroknee <tiroknee@users.noreply.github.com>
Homepage: https://github.com/tiroknee/sound-rescue
Depends: libsdl3-0 (>= 3.2.10), libc6 (>= 2.38), libstdc++6 (>= 13.2), libgcc-s1
Description: helicopter rescue arcade game set on Puget Sound
 Fly from Seattle, find survivors and lower a rescue basket to bring them
 back to rooftop hospitals.
CONTROL

(
    cd "$work"
    export COPYFILE_DISABLE=1
    printf '2.0\n' > debian-binary
    owner=(--uid 0 --gid 0 --uname root --gname root)
    for part in control data; do
        tar --format=ustar "${owner[@]}" -czf "$part.tar.gz" -C "$part" .
    done
    tar --format=arsvr4 "${owner[@]}" -cf "$deb" debian-binary control.tar.gz data.tar.gz
    tar -xOf "$deb" debian-binary | cmp - debian-binary
    tar -xOf "$deb" control.tar.gz | tar -xzOf - ./control | cmp - control/control
    tar -xOf "$deb" data.tar.gz | tar -xzOf - ./usr/bin/sound-rescue | cmp - data/usr/bin/sound-rescue
)
mv "$work/$deb" build/release/
