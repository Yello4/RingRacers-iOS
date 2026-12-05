#!/usr/bin/env bash
# Build the static iOS (arm64, iOS 14+) dependencies for the Ring Racers iOS port.
#
#   ios/build-deps.sh <install-prefix>
#
# Builds: SDL2, libpng, Opus, libcurl (HTTP/HTTPS via Secure Transport).
# zlib comes from the iOS SDK. Ring Racers does its own audio mixing
# (SDL audio + xmp-lite + stb_vorbis in thirdparty/), so SDL2_mixer is not needed.
#
# Requires macOS with Xcode, cmake and ninja.
set -euo pipefail

PREFIX="${1:?usage: build-deps.sh <install-prefix>}"

SDL2_VERSION="${SDL2_VERSION:-2.32.10}"
LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.44}"
OPUS_VERSION="${OPUS_VERSION:-1.5.2}"
CURL_VERSION="${CURL_VERSION:-8.14.1}"   # last curl release with Secure Transport
IOS_MIN="${IOS_MIN:-14.0}"

mkdir -p "$PREFIX"
PREFIX="$(cd "$PREFIX" && pwd)"
WORK="${WORK_DIR:-$(dirname "$PREFIX")/deps-src}"
mkdir -p "$WORK"
SDK="$(xcrun --sdk iphoneos --show-sdk-path)"

COMMON=(
	-G Ninja
	-DCMAKE_SYSTEM_NAME=iOS
	-DCMAKE_OSX_SYSROOT=iphoneos
	-DCMAKE_OSX_ARCHITECTURES=arm64
	-DCMAKE_OSX_DEPLOYMENT_TARGET="$IOS_MIN"
	-DCMAKE_BUILD_TYPE=Release
	-DCMAKE_INSTALL_PREFIX="$PREFIX"
	-DCMAKE_PREFIX_PATH="$PREFIX"
	-DCMAKE_FIND_ROOT_PATH="$PREFIX"
	-DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH
	-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=BOTH
	-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=BOTH
	-DBUILD_SHARED_LIBS=OFF
	-DCMAKE_POSITION_INDEPENDENT_CODE=ON
)

fetch() { # url dir
	local url="$1" dir="$2"
	if [[ ! -d "$WORK/$dir" ]]; then
		echo "==> downloading $url"
		curl -fsSL --retry 3 "$url" | tar -xz -C "$WORK"
	fi
}

build() { # srcdir builddir [cmake args...]
	local src="$1" bld="$2"; shift 2
	cmake -S "$src" -B "$bld" "${COMMON[@]}" "$@"
	cmake --build "$bld" --config Release
	cmake --install "$bld" --config Release
}

# --- SDL2 -------------------------------------------------------------------
fetch "https://github.com/libsdl-org/SDL/releases/download/release-${SDL2_VERSION}/SDL2-${SDL2_VERSION}.tar.gz" "SDL2-${SDL2_VERSION}"
build "$WORK/SDL2-${SDL2_VERSION}" "$WORK/build-sdl2" \
	-DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DSDL2_DISABLE_SDL2MAIN=ON

# --- libpng (zlib from the iOS SDK) ---------------------------------------------
fetch "https://github.com/pnggroup/libpng/archive/refs/tags/v${LIBPNG_VERSION}.tar.gz" "libpng-${LIBPNG_VERSION}"
build "$WORK/libpng-${LIBPNG_VERSION}" "$WORK/build-libpng" \
	-DPNG_SHARED=OFF -DPNG_STATIC=ON -DPNG_FRAMEWORK=OFF \
	-DPNG_TESTS=OFF -DPNG_TOOLS=OFF -DPNG_EXECUTABLES=OFF \
	-DPNG_HARDWARE_OPTIMIZATIONS=OFF -Dld-version-script=OFF \
	-DZLIB_LIBRARY="$SDK/usr/lib/libz.tbd" -DZLIB_INCLUDE_DIR="$SDK/usr/include"

# --- Opus (voice chat codec) ----------------------------------------------------
fetch "https://downloads.xiph.org/releases/opus/opus-${OPUS_VERSION}.tar.gz" "opus-${OPUS_VERSION}"
build "$WORK/opus-${OPUS_VERSION}" "$WORK/build-opus" \
	-DOPUS_BUILD_SHARED_LIBRARY=OFF -DOPUS_BUILD_TESTING=OFF -DOPUS_BUILD_PROGRAMS=OFF \
	-DOPUS_INSTALL_PKG_CONFIG_MODULE=ON -DOPUS_INSTALL_CMAKE_CONFIG_MODULE=ON

# --- libcurl (master server + HTTP add-on downloads) ------------------------------
fetch "https://curl.se/download/curl-${CURL_VERSION}.tar.gz" "curl-${CURL_VERSION}"
build "$WORK/curl-${CURL_VERSION}" "$WORK/build-curl" \
	-DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF -DBUILD_LIBCURL_DOCS=OFF -DBUILD_MISC_DOCS=OFF \
	-DENABLE_CURL_MANUAL=OFF -DHTTP_ONLY=ON -DCURL_DISABLE_LDAP=ON \
	-DCURL_USE_SECTRANSP=ON -DCURL_USE_OPENSSL=OFF -DCURL_ENABLE_SSL=ON \
	-DCURL_USE_LIBPSL=OFF -DCURL_USE_LIBSSH2=OFF -DUSE_LIBIDN2=OFF -DUSE_NGHTTP2=OFF \
	-DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DCURL_ZLIB=OFF

echo "==> dependencies installed in $PREFIX"
ls -1 "$PREFIX/lib"
ls -1 "$PREFIX/lib/cmake" || true
