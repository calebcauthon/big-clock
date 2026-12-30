#!/bin/bash
# Builds "Big Clock.app" in this folder. Run it on an Apple Silicon Mac with macOS 15 or newer.
set -euo pipefail
cd "$(dirname "$0")"

VERSION=0.0.24
[ "$(uname -sm)" = "Darwin arm64" ] || { echo "Run this on an Apple Silicon Mac."; exit 1; }
xcode-select -p >/dev/null 2>&1 || { echo "First install Apple's tools: xcode-select --install"; exit 1; }

BLOOD="$HOME/.blood/toolchains/v$VERSION/blood"
if [ ! -x "$BLOOD" ]; then
    echo "Blood $VERSION isn't installed. Install it with:"
    echo "  curl -fsSLO https://github.com/anomalyco/blood/raw/v$VERSION/tools/install/install.sh && sh install.sh --version $VERSION"
    exit 1
fi

# Downloads the packages in package.lock the first time; later runs reuse them.
"$BLOOD" pkg fetch

APP="Big Clock.app"
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT
mkdir -p "$STAGE/$APP/Contents/MacOS" "$STAGE/$APP/Contents/Resources"
cp icon/icon.icns "$STAGE/$APP/Contents/Resources/"
"$BLOOD" build big_clock.main -o "$STAGE/$APP/Contents/MacOS/big-clock"
cat > "$STAGE/$APP/Contents/Info.plist" <<'P'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
    <key>CFBundleName</key><string>Big Clock</string>
    <key>CFBundleIdentifier</key><string>local.big-clock</string>
    <key>CFBundleExecutable</key><string>big-clock</string>
    <key>CFBundleIconFile</key><string>icon</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>0.1.0</string>
    <key>CFBundleVersion</key><string>1</string>
    <key>LSMinimumSystemVersion</key><string>15.0</string>
    <key>NSHighResolutionCapable</key><true/>
</dict></plist>
P
codesign --force --sign - "$STAGE/$APP"
rm -rf "./$APP"
mv "$STAGE/$APP" "./$APP"
echo "Built $PWD/$APP"
echo "Open it with: open \"$PWD/$APP\""
