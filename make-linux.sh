#!/bin/bash
# Builds "big-clock-linux/" in this folder: the app plus the one library most systems don't have.
# Run it on 64-bit Intel or AMD Linux. The README lists the packages it needs.
set -euo pipefail
cd "$(dirname "$0")"

VERSION=0.0.24
WGPU=v29.0.1.1
[ "$(uname -sm)" = "Linux x86_64" ] || { echo "Run this on 64-bit Intel or AMD Linux."; exit 1; }

BLOOD="$HOME/.blood/toolchains/v$VERSION/blood"
if [ ! -x "$BLOOD" ]; then
    echo "Blood $VERSION isn't installed. Install it with:"
    echo "  curl -fsSLO https://github.com/anomalyco/blood/raw/v$VERSION/tools/install/install.sh && sh install.sh --version $VERSION"
    exit 1
fi
command -v patchelf >/dev/null || { echo "First install patchelf."; exit 1; }
# Without these files Blood still builds, but the app can't open a window.
if [ ! -f /usr/local/include/webgpu/wgpu.h ] || [ ! -f /usr/local/lib/libwgpu_native.so ]; then
    echo "wgpu-native isn't in /usr/local. Install it with:"
    echo "  curl -fsSLO https://github.com/gfx-rs/wgpu-native/releases/download/$WGPU/wgpu-linux-x86_64-release.zip"
    echo "  sudo unzip wgpu-linux-x86_64-release.zip 'include/*' lib/libwgpu_native.so -d /usr/local"
    exit 1
fi

"$BLOOD" pkg fetch
OUT=big-clock-linux
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT
mkdir -p "$STAGE/$OUT/lib"
# "generic" also runs on processors from before about 2013.
BLOOD_CPU=generic "$BLOOD" build big_clock.main -o "$STAGE/$OUT/big-clock"
cp -L /usr/local/lib/libwgpu_native.so "$STAGE/$OUT/lib/"
cp licenses/wgpu-native.txt "$STAGE/$OUT/lib/"
patchelf --set-rpath '$ORIGIN/lib' "$STAGE/$OUT/big-clock"
if ldd "$STAGE/$OUT/big-clock" | grep "not found"; then echo "Some libraries are missing."; exit 1; fi
for lib in wayland-client xcb wgpu_native; do
    ldd "$STAGE/$OUT/big-clock" | grep -q "lib$lib" || { echo "Built without $lib, so it couldn't open a window. Check the packages in the README."; exit 1; }
done
rm -rf "./$OUT"
mv "$STAGE/$OUT" "./$OUT"
echo "Built $PWD/$OUT"
echo "Open it with: $PWD/$OUT/big-clock"
