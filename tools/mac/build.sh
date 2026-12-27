#!/bin/bash
# Builds LTCallisto for macOS with the Direct3D 9 renderer over DXVK. Run tools/mac/build_dxvk.sh first.
#
#   tools/mac/build.sh [cmake options...]
#
# Needs Homebrew's cmake, pkg-config, sdl2, openal-soft and mpg123, and mesa for its Vulkan driver.
# LT_MAC_BUILD names the build folder, and LT_DXVK_PREFIX the folder build_dxvk.sh installed into
set -euo pipefail

REPO=$(cd "$(dirname "$0")/../.." && pwd)
BUILD=${LT_MAC_BUILD:-$REPO/build}
DXVK_PREFIX=${LT_DXVK_PREFIX:-$HOME/.local/dxvk-native-3.1.1}
export PATH=/opt/homebrew/bin:/usr/local/bin:$PATH
export PKG_CONFIG_PATH=$DXVK_PREFIX/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}

for t in cmake pkg-config; do
    command -v "$t" >/dev/null || { echo "missing $t: brew install $t" >&2; exit 1; }
done
pkg-config --exists dxvk-d3d9 || { echo "no DXVK in $DXVK_PREFIX: run tools/mac/build_dxvk.sh" >&2; exit 1; }

# LTCALLISTO_STAMP set by the caller wins, so a release can share the Windows build's version.
# Without it the build stamps itself with the time.
export LTCALLISTO_STAMP=${LTCALLISTO_STAMP:-}
echo "stamp: ${LTCALLISTO_STAMP:-the time of this build}"

mkdir -p "$BUILD"
if [ ! -f "$BUILD/CMakeCache.txt" ] || [ $# -gt 0 ]; then
    cmake -S "$REPO" -B "$BUILD" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DENABLE_DXVK=ON \
        -DBUILD_SHOGO=ON -DBUILD_SHOGO_OBJECTDLL=ON -DBUILD_NOLF2=ON -DBUILD_BLOOD2=ON \
        -DBUILD_BLOOD2_OBJECTDLL=ON -DBUILD_BLOOD2_CLIENTSHELL=ON -DBUILD_BLOOD2_ADDON=ON \
        -DBUILD_NOLF=ON -DBUILD_DIEHARD=ON \
        -DBUILD_LAUNCHER=ON "$@" >"$BUILD/configure.log" 2>&1 \
        || { tail -30 "$BUILD/configure.log"; echo "configure failed, see $BUILD/configure.log"; exit 1; }
    echo "configured"
fi

set +e
make -C "$BUILD" -j"$(sysctl -n hw.ncpu)" ${LT_MAKE_FLAGS:-} >"$BUILD/build.log" 2>&1
CODE=$?
set -e
if [ $CODE -ne 0 ]; then
    grep -E "error|Error [0-9]" "$BUILD/build.log" | head -40 || true
    echo "build failed ($CODE), see $BUILD/build.log"
    exit $CODE
fi
echo "built: $BUILD/OUT"
