#!/bin/bash
# Makes a self-contained LTCallisto.app, a .dmg holding it beside a link to /Applications, and a .zip holding
# the app alone, named as LTCallisto's updater matches a release's assets. Run by the LTCallisto_DMG target.
# Every tool it uses comes with macOS or its command line tools.
#
#   bundle_mac.sh <OUT folder> <source root> <stamp file> <game>...
#
# Inside the app:
#   Contents/MacOS/LTCallisto, Lithtech         the launcher and the engine
#   Contents/Resources/Games/<game>/            each game's modules, its default configs, an empty Custom
#   Contents/Resources/vulkan/icd.d/            the Vulkan driver's manifest, naming the bundled driver
#   Contents/Frameworks/                        every library not in macOS, each named @rpath/<leaf>
#
# The libraries come from where this Mac's binaries were linked against them, plus three opened at run time:
# the Vulkan loader, which DXVK opens, KosmicKrisp, which the loader opens from the manifest, and SDL3, which sdl2-compat opens.
# VULKAN_LOADER, KOSMICKRISP_ICD and SDL3_LIB name them, and by default they are asked of brew.
# The app is signed ad hoc. It is not notarized, because that needs an Apple Developer ID.
set -euo pipefail

OUT=${1:?OUT folder}
SRC=${2:?source root}
STAMP_FILE=${3:?stamp file}
shift 3
GAMES=("$@")

die() { echo "bundle_mac: $*" >&2; exit 1; }

BREW=${BREW:-$(command -v brew || echo /opt/homebrew/bin/brew)}
brew_prefix() { "$BREW" --prefix "$1" 2>/dev/null || true; }

VULKAN_LOADER=${VULKAN_LOADER:-$(brew_prefix vulkan-loader)/lib/libvulkan.1.dylib}
SDL3_LIB=${SDL3_LIB:-$(brew_prefix sdl3)/lib/libSDL3.0.dylib}
KOSMICKRISP_ICD=${KOSMICKRISP_ICD:-$(brew_prefix mesa)/share/vulkan/icd.d/kosmickrisp_mesa_icd.aarch64.json}
for f in "$VULKAN_LOADER" "$SDL3_LIB" "$KOSMICKRISP_ICD"; do [ -f "$f" ] || die "missing $f"; done
KOSMICKRISP=$(plutil -extract ICD.library_path raw -o - "$KOSMICKRISP_ICD")
ICD_API=$(plutil -extract ICD.api_version raw -o - "$KOSMICKRISP_ICD")
[ -f "$KOSMICKRISP" ] || die "the manifest names $KOSMICKRISP, which is missing"

[ -d "$OUT/LTCallisto.app" ] || die "no $OUT/LTCallisto.app"
[ -x "$OUT/Lithtech" ] || die "no $OUT/Lithtech"

# The launcher's own build stamp is the bundle's version and names the zip and the image, so an updater can compare it with a release's tag
STAMP=$(cat "$STAMP_FILE" 2>/dev/null || true)
[[ "$STAMP" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || die "no build stamp in $STAMP_FILE"
grep -aq "$STAMP" "$OUT/LTCallisto.app/Contents/MacOS/LTCallisto" ||
    die "LTCallisto was not built with stamp $STAMP"
STAGE="$OUT/LTCallisto_dmg"
APP="$STAGE/LTCallisto.app"
C="$APP/Contents"
FW="$C/Frameworks"
ARCH=macos-arm64
DMG="$OUT/LTCallisto-${ARCH}_v$STAMP.dmg"
ZIP="$OUT/LTCallisto-${ARCH}_v$STAMP.zip"

rm -rf "$STAGE"
mkdir -p "$STAGE"
ditto "$OUT/LTCallisto.app" "$APP"
# Before signing, which seals Info.plist
plutil -replace CFBundleVersion -string "$STAMP" "$C/Info.plist"
plutil -replace CFBundleShortVersionString -string "$STAMP" "$C/Info.plist"
# The build tree's copy is org.ltcallisto.LTCallisto.dev, and the shipped one takes the plain id.
# Two apps with one id hide the installed copy from the Dock's Apps list.
plutil -replace CFBundleIdentifier -string org.ltcallisto.LTCallisto "$C/Info.plist"
# The category every app in /Applications names, which CMake's default Info.plist lacks
plutil -replace LSApplicationCategoryType -string public.app-category.games "$C/Info.plist"
cp "$OUT/Lithtech" "$C/MacOS/Lithtech"
mkdir -p "$FW" "$C/Resources/Games" "$C/Resources/vulkan/icd.d"

# The games' modules: only what the build made, never the configs, saves and logs a play-through left in OUT
for g in "${GAMES[@]}"; do
    from="$OUT/Games/$g"
    [ -d "$from" ] || { echo "bundle_mac: $g is not built, left out"; continue; }
    to="$C/Resources/Games/$g"
    mkdir -p "$to"
    # The four the engine loads by name.
    # A library staged beside them for the build tree, as NOLF 2's libServerDir is, goes to Frameworks like any other.
    for f in libCShell.so libCRes.so libSRes.so libObject.lto; do [ -f "$from/$f" ] && cp "$from/$f" "$to/"; done
    [ -d "$from/Game" ] && ditto "$from/Game" "$to/Game"
    echo "bundle_mac: $g: $(ls "$to" | tr '\n' ' ')"
done

# The same defaults LTCallisto_Zip ships, and the same empty Custom folders
add_default() { [ -d "$C/Resources/Games/$2" ] && cp "$SRC/$1" "$C/Resources/Games/$2/autoexec.cfg" || true; }
add_default games/Shogo/Config/autoexec.cfg Shogo
add_default games/Blood2/Config/autoexec.cfg Blood2
add_default games/Blood2/Config/autoexec.cfg Blood2/Nightmares
if [ -d "$C/Resources/Games/Shogo" ]; then cp "$SRC/games/Shogo/Config/defkeybd.cfg" "$C/Resources/Games/Shogo/"; fi
for g in Shogo Blood2; do [ -d "$C/Resources/Games/$g" ] && mkdir -p "$C/Resources/Games/$g/Custom"; done

# The run-time libraries, under the names their users open them by
add_lib() { cp "$1" "$FW/$2"; chmod u+w "$FW/$2"; }
add_lib "$VULKAN_LOADER" libvulkan.1.dylib
add_lib "$SDL3_LIB" libSDL3.dylib
add_lib "$KOSMICKRISP" libvulkan_kosmickrisp.dylib
cat > "$C/Resources/vulkan/icd.d/kosmickrisp_mesa_icd.json" <<EOF
{
    "ICD": {
        "api_version": "$ICD_API",
        "library_path": "../../../Frameworks/libvulkan_kosmickrisp.dylib"
    },
    "file_format_version": "1.0.1"
}
EOF

macho_files() {
    find "$C/MacOS" "$FW" "$C/Resources/Games" -type f | while read -r f; do
        file -b "$f" | grep -q '^Mach-O' && echo "$f"
    done
}

# Copies in every library a binary names that macOS does not provide, until none is left, and points each reference at @rpath/<leaf>
changed=1
while [ $changed = 1 ]; do
    changed=0
    while read -r f; do
        id=$(otool -D "$f" | tail -n +2)
        otool -L "$f" | tail -n +2 | awk '{print $1}' | while read -r dep; do
            [ "$dep" = "$id" ] && continue
            case "$dep" in /usr/lib/*|/System/*) continue ;; esac
            leaf=$(basename "$dep")
            case "$dep" in
                @rpath/*)
                    # One of this tree's own libraries, found beside a module in the build, as NOLF 2's libServerDir.so is
                    if [ ! -f "$FW/$leaf" ] && [ "$dep" != "@rpath/$(basename "$f")" ]; then
                        own=$(find "$OUT/.." -name "$leaf" -type f -not -path '*/CMakeFiles/*' \
                                   -not -path "$STAGE/*" | head -1)
                        [ -n "$own" ] || die "$f needs $dep, which is not in the build"
                        add_lib "$own" "$leaf"
                        echo "bundle_mac: + $leaf (for $(basename "$f"), from the build)"
                    fi
                    ;;
                @loader_path/*|@executable_path/*) ;;
                *)
                    if [ ! -f "$FW/$leaf" ]; then
                        [ -f "$dep" ] || die "$f needs $dep, which is missing"
                        add_lib "$dep" "$leaf"
                        echo "bundle_mac: + $leaf (for $(basename "$f"))"
                    fi
                    install_name_tool -change "$dep" "@rpath/$leaf" "$f" 2>/dev/null
                    ;;
            esac
            [ -f "$FW/$leaf" ] || [ "$dep" = "@rpath/$(basename "$f")" ] || die "$f needs $dep, not in the bundle"
        done
    done < <(macho_files)
    # A library added on this pass has its own references to walk
    for f in "$FW"/*; do
        [ "$(otool -D "$f" | tail -n +2)" = "@rpath/$(basename "$f")" ] && continue
        install_name_tool -id "@rpath/$(basename "$f")" "$f" 2>/dev/null
        changed=1
    done
done

# No search path outside the bundle, and one into its Frameworks from wherever each binary is
set_rpaths() {
    local f=$1 want=$2
    otool -l "$f" | awk '/cmd LC_RPATH/{getline; getline; print $2}' | while read -r rp; do
        [ "$rp" = "$want" ] || install_name_tool -delete_rpath "$rp" "$f" 2>/dev/null
    done
    otool -l "$f" | awk '/cmd LC_RPATH/{getline; getline; print $2}' | grep -qx "$want" ||
        install_name_tool -add_rpath "$want" "$f" 2>/dev/null
}
while read -r f; do
    case "$f" in
        "$C/MacOS/"*) set_rpaths "$f" "@executable_path/../Frameworks" ;;
        "$FW/"*) set_rpaths "$f" "@loader_path" ;;
        *)
            rel=${f#"$C/"}                 # Resources/Games/<game>/[Game/]lib...
            up=$(dirname "$rel" | awk -F/ '{for (i = 0; i < NF; i++) printf "../"}')
            set_rpaths "$f" "@loader_path/${up}Frameworks"
            ;;
    esac
done < <(macho_files)

# What is left must point nowhere outside the bundle
if macho_files | while read -r f; do otool -L "$f" | tail -n +2; otool -l "$f" | grep -A2 LC_RPATH; done |
    grep -E '/opt/homebrew|/usr/local|/Users/'; then
    die "a reference outside the bundle is left (above)"
fi

# Ad hoc signature: the inside first, then the app, which seals Resources
while read -r f; do
    [ "$f" = "$C/MacOS/LTCallisto" ] && continue
    codesign --force --sign - "$f" 2>/dev/null
done < <(macho_files)
codesign --force --sign - "$APP"
codesign --verify --strict --deep "$APP"

# The app alone, for an updater. ditto keeps the links and the signature, which zip would not.
rm -f "$OUT"/LTCallisto-${ARCH}_v*.dmg "$OUT"/LTCallisto-${ARCH}_v*.zip
ditto -c -k --keepParent "$APP" "$ZIP"

ln -s /Applications "$STAGE/Applications"

# The window the image opens in shows the app at the left, Applications at the right, and one line of text under them.
# A Finder window can show text only as its background picture, drawn at 1x and 2x and joined for Retina screens.
# Finder writes a window's layout only to a writable volume, so the image is made writable, laid out, and then compressed.
WIN_W=600 WIN_H=400 ICON_Y=180 TEXT_Y=320
TEXT="Drag LTCallisto into Applications to install"
mkdir "$STAGE/.background"
for s in 1 2; do
    swift "$SRC/tools/launcher/dmg_background.swift" "$STAGE/.background/bg@$s.png" \
        $WIN_W $WIN_H $TEXT_Y $s "$TEXT"
done
tiffutil -cathidpicheck "$STAGE/.background/bg@1.png" "$STAGE/.background/bg@2.png" \
    -out "$STAGE/.background/background.tiff" >/dev/null
rm "$STAGE"/.background/bg@?.png

VOL=LTCallisto
[ -e "/Volumes/$VOL" ] && die "/Volumes/$VOL is already mounted: eject it, so Finder lays out the new image"
RW="$OUT/LTCallisto_rw.dmg"
rm -f "$RW"
hdiutil create -volname "$VOL" -srcfolder "$STAGE" -ov -format UDRW \
    -size $(( $(du -sm "$STAGE" | cut -f1) + 20 ))m "$RW" >/dev/null
ATTACHED=$(hdiutil attach -readwrite -noverify -noautoopen "$RW")
MNT=$(awk -F'\t' '/\/Volumes\//{print $NF}' <<<"$ATTACHED")
DEV=$(awk 'NR == 1 {print $1}' <<<"$ATTACHED")
# Finder or Spotlight can hold the new volume for a moment, and ejecting it then fails with "Resource busy".
# The disk is named by its device, because a failed try can still have unmounted the volume.
eject() {
    for _ in 1 2 3 4 5 6 7 8 9 10; do
        hdiutil detach "$DEV" -quiet && return
        sleep 2
    done
    echo "bundle_mac: $DEV is still busy, forcing it to eject" >&2
    hdiutil detach "$DEV" -force
}
[ "$MNT" = "/Volumes/$VOL" ] || { eject || true; die "mounted at '$MNT'"; }
# Positions are icon centers from the window's top left, and the bounds add the title bar to the picture's height
if ! osascript >/dev/null <<EOF
tell application "Finder"
    tell disk "$VOL"
        open
        set current view of container window to icon view
        set toolbar visible of container window to false
        set statusbar visible of container window to false
        set bounds of container window to {200, 120, 200 + $WIN_W, 120 + $WIN_H + 28}
        set opts to icon view options of container window
        set arrangement of opts to not arranged
        set icon size of opts to 128
        set text size of opts to 13
        set background picture of opts to file ".background:background.tiff"
        set extension hidden of item "LTCallisto.app" to true
        set position of item "LTCallisto.app" of container window to {$((WIN_W / 4)), $ICON_Y}
        set position of item "Applications" of container window to {$((WIN_W * 3 / 4)), $ICON_Y}
        close
        open
        update without registering applications
        delay 2
        close
    end tell
end tell
EOF
then
    eject || true
    die "Finder could not lay out the image: allow this terminal to control Finder (System Settings > Privacy & Security > Automation)"
fi
for _ in 1 2 3 4 5 6 7 8 9 10; do [ -f "$MNT/.DS_Store" ] && break; sleep 1; done
[ -f "$MNT/.DS_Store" ] || { eject || true; die "Finder wrote no layout"; }
rm -rf "$MNT/.fseventsd"
sync
eject
hdiutil convert "$RW" -format UDZO -imagekey zlib-level=9 -ov -o "$DMG" >/dev/null
rm -f "$RW"
# The staged app is in the image and the zip now.
# Left here it would be one more app with the installed copy's id, which Spotlight indexes.
APP_SIZE=$(du -sh "$APP" | cut -f1)
rm -rf "$STAGE"
echo "bundle_mac: $DMG ($(du -h "$DMG" | cut -f1); app $APP_SIZE)"
echo "bundle_mac: $ZIP ($(du -h "$ZIP" | cut -f1))"
