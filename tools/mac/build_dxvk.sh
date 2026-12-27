#!/bin/bash
# Builds DXVK 3.1.1's Direct3D 9 for macOS on arm64, patched by dxvk/mac.patch.py, and installs it
# where the engine's configure finds it. DXVK publishes no macOS build, so this compiles one.
#
#   tools/mac/build_dxvk.sh [--src DIR] [--prefix DIR]
#
# --src is a DXVK v3.1.1 checkout with its submodules, cloned when absent.
# Needs Homebrew's meson, ninja, pkg-config, sdl2 and glslang. tools/mac/build.sh then builds the engine against it
set -euo pipefail

DXVK_VERSION=3.1.1
SRC=$HOME/src/dxvk-mac
PREFIX=$HOME/.local/dxvk-native-$DXVK_VERSION
while [ $# -gt 0 ]; do
    case $1 in
        --src) SRC=$2; shift 2 ;;
        --prefix) PREFIX=$2; shift 2 ;;
        *) echo "usage: $0 [--src DIR] [--prefix DIR]" >&2; exit 2 ;;
    esac
done

REPO=$(cd "$(dirname "$0")/../.." && pwd)
export PATH=/opt/homebrew/bin:/usr/local/bin:$PATH

for t in meson ninja pkg-config; do
    command -v "$t" >/dev/null || { echo "missing $t: brew install $t" >&2; exit 1; }
done
command -v glslang >/dev/null || command -v glslangValidator >/dev/null ||
    { echo "missing glslang: brew install glslang" >&2; exit 1; }
pkg-config --exists sdl2 || { echo "missing SDL2: brew install sdl2" >&2; exit 1; }

if [ ! -d "$SRC" ]; then
    git clone -q --branch "v$DXVK_VERSION" --depth 1 --recurse-submodules --shallow-submodules \
        https://github.com/doitsujin/dxvk "$SRC"
fi
[ "$(git -C "$SRC" describe --tags 2>/dev/null)" = "v$DXVK_VERSION" ] ||
    { echo "$SRC is not DXVK v$DXVK_VERSION" >&2; exit 1; }

python3 "$REPO/tools/mac/dxvk/mac.patch.py" "$SRC"

# Direct3D 9 and the SDL2 window backend only, which is all the engine uses
BUILD=$SRC/build-mac
if [ ! -f "$BUILD/build.ninja" ]; then
    meson setup "$BUILD" "$SRC" --buildtype release --prefix "$PREFIX" \
        -Denable_d3d8=false -Denable_d3d10=false -Denable_d3d11=false -Denable_dxgi=false \
        -Dnative_sdl2=enabled -Dnative_sdl3=disabled -Dnative_glfw=disabled
fi
ninja -C "$BUILD" install >/dev/null
echo "DXVK $DXVK_VERSION (D3D9) installed in $PREFIX"
ls "$PREFIX"/lib/libdxvk_d3d9*.dylib
