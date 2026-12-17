#!/bin/sh
# Builds Clockwise.app for macOS (Apple Silicon native; universal arm64 + x86_64 by default).
# Needs Xcode Command Line Tools only:  xcode-select --install
#   ./build-macos.sh                  universal binary (arm64 + x86_64)
#   CLOCKWISE_ARCH=arm64 ./build-macos.sh
set -eu
cd "$(dirname "$0")"

ARCHS="${CLOCKWISE_ARCH:-}"
ARCHFLAGS=""
if [ -z "$ARCHS" ]; then
    ARCHFLAGS="-arch arm64 -arch x86_64"
else
    for a in $ARCHS; do ARCHFLAGS="$ARCHFLAGS -arch $a"; done
fi

APP="Clockwise.app"
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"

# shellcheck disable=SC2086
clang $ARCHFLAGS -O2 -std=gnu11 -fobjc-arc -Isrc \
    src/main_macos.m src/frames_data.c src/art_blobs.c src/puff.c \
    -framework Cocoa -framework QuartzCore \
    -o "$APP/Contents/MacOS/Clockwise"

cp res/Info-macos.plist "$APP/Contents/Info.plist"
if [ -f res/clockwise.icns ]; then
    cp res/clockwise.icns "$APP/Contents/Resources/clockwise.icns"
fi

# ad-hoc sign (required for arm64 to run outside a signed bundle; replace with a
# Developer ID identity + notarization for distribution)
codesign --force --deep -s - "$APP" >/dev/null 2>&1 || true

echo "Done: $APP"
file "$APP/Contents/MacOS/Clockwise"
echo "Run:  open $APP        (menu-bar icon: left-click = wave, right-click = menu)"
echo "      $APP/Contents/MacOS/Clockwise [tiny|medium|big] [--scale=F]"
