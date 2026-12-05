#!/usr/bin/env bash
# Build RingRacers.app for iOS and package an UNSIGNED .ipa (Payload/RingRacers.app).
#
#   ios/build-app.sh <deps-prefix> <output-dir>
#
#   deps-prefix : prefix produced by ios/build-deps.sh
#   output-dir  : where RingRacers.ipa is written
#
# The .ipa contains NO game data. The app reads bios.pk3 and data/*.pk3 from
# its Documents folder (Files app > On My iPhone > Ring Racers), see README.md.
#
# Environment: RR_IOS_BUNDLE_ID (default org.kartkrew.ringracers.ios.unofficial),
#              RR_IOS_BUILD_NUMBER (default 1), BUILD_DIR (default build-ios).
set -euo pipefail

DEPS="$(cd "${1:?usage: build-app.sh <deps-prefix> <output-dir>}" && pwd)"
OUT="${2:?missing output-dir}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build-ios}"
SDK="$(xcrun --sdk iphoneos --show-sdk-path)"
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"

ARGS=(
	-G Ninja
	-DCMAKE_SYSTEM_NAME=iOS
	-DCMAKE_OSX_SYSROOT=iphoneos
	-DCMAKE_OSX_ARCHITECTURES=arm64
	-DCMAKE_OSX_DEPLOYMENT_TARGET=14.0
	-DCMAKE_BUILD_TYPE=Release
	-DCMAKE_PREFIX_PATH="$DEPS"
	-DCMAKE_FIND_ROOT_PATH="$DEPS"
	-DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH
	-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=BOTH
	-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=BOTH
	-DSDL2_DIR="$DEPS/lib/cmake/SDL2"
	-DOpus_DIR="$DEPS/lib/cmake/Opus"
	-DCURL_DIR="$DEPS/lib/cmake/CURL"
	-DPNG_LIBRARY="$DEPS/lib/libpng16.a"
	-DPNG_PNG_INCLUDE_DIR="$DEPS/include"
	-DZLIB_LIBRARY="$SDK/usr/lib/libz.tbd"
	-DZLIB_INCLUDE_DIR="$SDK/usr/include"
	-DRR_IOS_DEPS_DIR="$DEPS"
	-DSRB2_SDL2_EXE_NAME=RingRacers
	-DSRB2_CONFIG_HWRENDER=OFF
	-DSRB2_CONFIG_ENABLE_WEBM_MOVIES=OFF
	-DSRB2_CONFIG_ENABLE_DISCORDRPC=OFF
	-DSRB2_CONFIG_EXECINFO=OFF
	-DSRB2_CONFIG_STATIC_STDLIB=OFF
	-DSRB2_CONFIG_USEASM=OFF
	-DSRB2_CONFIG_SKIP_COMPTIME=OFF
	-DRR_IOS_BUNDLE_ID="${RR_IOS_BUNDLE_ID:-org.kartkrew.ringracers.ios.unofficial}"
	-DRR_IOS_BUILD_NUMBER="${RR_IOS_BUILD_NUMBER:-1}"
)

echo "==> configuring"
cmake -S "$ROOT" -B "$BUILD_DIR" "${ARGS[@]}"
echo "==> building"
cmake --build "$BUILD_DIR" --config Release -- -k 0

APP="$(find "$BUILD_DIR" -maxdepth 3 -type d -name 'RingRacers.app' | head -n1)"
if [[ -z "$APP" ]]; then
	echo "RingRacers.app not found under $BUILD_DIR" >&2
	find "$BUILD_DIR" -maxdepth 3 -name '*.app' >&2 || true
	exit 1
fi
echo "==> app bundle: $APP"

# Home screen icons from srb2.png (loose PNGs, no asset catalog needed)
if command -v sips >/dev/null 2>&1; then
	sips -s format png -z 120 120 "$ROOT/srb2.png" --out "$APP/AppIcon60x60@2x.png" >/dev/null || true
	sips -s format png -z 180 180 "$ROOT/srb2.png" --out "$APP/AppIcon60x60@3x.png" >/dev/null || true
	sips -s format png -z 76 76   "$ROOT/srb2.png" --out "$APP/AppIcon76x76~ipad.png" >/dev/null || true
	sips -s format png -z 152 152 "$ROOT/srb2.png" --out "$APP/AppIcon76x76@2x~ipad.png" >/dev/null || true
fi

# Licenses and credits travel with the binary (GPL-2.0)
cp "$ROOT/LICENSE" "$APP/LICENSE.txt"
cp "$ROOT/LICENSE-3RD-PARTY.txt" "$APP/LICENSE-3RD-PARTY.txt" 2>/dev/null || true
cp "$ROOT/ios/CREDITS.txt" "$APP/CREDITS.txt" 2>/dev/null || true

# Refuse to ship game data by accident
if find "$APP" -iname '*.pk3' | grep -q .; then
	echo "error: game data (.pk3) found inside the app bundle; refusing to package" >&2
	exit 1
fi

# Strip debug info to keep the .ipa small
xcrun strip -S -x "$APP/RingRacers" || true

# Ad-hoc signature only (no certificate). SideStore / AltStore / Sideloadly
# re-sign with your Apple ID.
codesign --force --sign - --timestamp=none "$APP" || echo "warning: ad-hoc codesign failed, continuing unsigned"

plutil -lint "$APP/Info.plist"

echo "==> packaging"
STAGE="$(mktemp -d)"
mkdir -p "$STAGE/Payload"
cp -R "$APP" "$STAGE/Payload/"
( cd "$STAGE" && rm -f "$OUT/RingRacers.ipa" && zip -qry "$OUT/RingRacers.ipa" Payload )
rm -rf "$STAGE"
ls -lh "$OUT/RingRacers.ipa"
