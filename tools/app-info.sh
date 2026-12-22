#!/bin/bash
set -euo pipefail
version=$(cat VERSION)
sed -e "s/@BASE_VERSION@/${version%%-*}/g" -e "s/@VERSION@/$version/g" src/Info.plist > "$1"
plutil -lint "$1"
