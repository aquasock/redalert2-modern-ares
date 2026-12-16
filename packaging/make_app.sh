#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Packages a built ra2-native as RA2.app (README.md in this folder).
#   packaging/make_app.sh <path/to/ra2-native> [<output folder>]
#   packaging/make_app.sh --one-game <path/to/ra2yr-native> [<output folder>]
# --one-game (lane N1): the Mac one-game app, RA2YR.app: the thin host ra2yr-native as
# Contents/MacOS/RA2 with its two engine bundles (ra2-engine.so, yr-engine.so, built beside it
# with -DRA2_NATIVE_YR=ON -DRA2_NATIVE_COMBINED=ON) next to it, where the host loads them
# (yr/combined/one_game.cpp executable_dir); every Mach-O's SDL path rewritten to the bundled
# copy; engines signed before the app. Bundle id RA2_APP_ID, default local.ra2native.ra2yr (the
# owner's first hand-made RA2YR.app, so folder permissions already granted carry over).
# The bundle holds the executable, the SDL3 library it links (zlib licence,
# with its LICENSE), the icon (packaging/icon), Info.plist and the licence and
# source notices (packaging/notices.sh: Contents/Resources/licenses); it is
# signed ad hoc (no Developer ID, not notarised; the release's players open it
# with Privacy & Security, Open Anyway: docs/PLAYING.md). It never holds game
# data or a game.exe: the app asks for the installed game on first run.
# SDL3 is Homebrew's dylib or, in the release build (build.sh mac / mac-one,
# lane P98), the one built from RA2_SDL_SOURCE, linked as @rpath/libSDL3.0.dylib:
# found through the binary's run paths, which are then removed (no build path
# stays in the bundle).
set -eu

one_game=0
if [ "${1:-}" = --one-game ]; then
    one_game=1
    shift
fi
if [ $# -lt 1 ] || [ $# -gt 2 ]; then
    echo "usage: $0 [--one-game] <path/to/ra2-native or ra2yr-native> [<output folder>]" >&2
    exit 64
fi
binary=$1
out=${2:-$(dirname "$binary")}
here=$(cd "$(dirname "$0")" && pwd)
[ -x "$binary" ] || { echo "make_app: $binary is not an executable" >&2; exit 1; }
engines=""
if [ $one_game = 1 ]; then
    # The thin host and its two engines (yr/combined.cmake).
    for engine in ra2-engine.so yr-engine.so; do
        [ -f "$(dirname "$binary")/$engine" ] || { echo "make_app: no $engine beside $binary: build ra2yr-native with -DRA2_NATIVE_YR=ON -DRA2_NATIVE_COMBINED=ON" >&2; exit 1; }
        nm -gU "$(dirname "$binary")/$engine" 2>/dev/null | grep -q ' T _ra2_engine_main$' || { echo "make_app: $engine exports no ra2_engine_main" >&2; exit 1; }
        engines="$engines $engine"
    done
    app_name=RA2YR
    app_id=${RA2_APP_ID:-local.ra2native.ra2yr}
# Only the game build (RA2_NATIVE_SUBSYSTEM=all) is an app.
elif ! nm "$binary" 2>/dev/null | grep -q ' T _WinMain$'; then
    echo "make_app: $binary has no WinMain: configure with -DRA2_NATIVE_SUBSYSTEM=all" >&2
    exit 1
else
    app_name=RA2
    app_id=${RA2_APP_ID:-io.github.ra2native.RA2}
fi

app=$out/$app_name.app
contents=$app/Contents
work=$(mktemp -d "${TMPDIR:-/tmp}/ra2-app.XXXXXX")
trap 'rm -rf "$work"' EXIT

rm -rf "$app"
mkdir -p "$contents/MacOS" "$contents/Resources" "$contents/Frameworks"
/bin/cp -f "$binary" "$contents/MacOS/RA2"
chmod 755 "$contents/MacOS/RA2"
for engine in $engines; do
    /bin/cp -f "$(dirname "$binary")/$engine" "$contents/MacOS/$engine"
    chmod 755 "$contents/MacOS/$engine"
done

# Info.plist: the version from git when the source is a checkout.
version=0.1
build=$(git -C "$here" rev-parse --short HEAD 2>/dev/null || echo local)
minos=$(otool -l "$binary" | awk '/LC_BUILD_VERSION/{f=1} f&&/minos/{print $2; exit}')
[ -n "$minos" ] || minos=13.0
sed -e "s/@VERSION@/$version/" -e "s/@BUILD@/$build/" -e "s/@MINOS@/$minos/" \
    -e "s/io\.github\.ra2native\.RA2</$app_id</" \
    "$here/Info.plist.in" > "$contents/Info.plist"
plutil -lint "$contents/Info.plist" >/dev/null
printf 'APPL????' > "$contents/PkgInfo"

# The icon (make_icon.py: plain shapes) at every size the iconset takes.
python3 -I "$here/make_icon.py" "$work/icon.png"
iconset=$work/RA2.iconset
mkdir -p "$iconset"
for size in 16 32 128 256 512; do
    sips -z $size $size "$work/icon.png" --out "$iconset/icon_${size}x${size}.png" >/dev/null
    double=$((size * 2))
    sips -z $double $double "$work/icon.png" --out "$iconset/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns "$iconset" -o "$contents/Resources/RA2.icns"

# Non-system libraries (SDL3 from Homebrew) into Frameworks, rewired to the bundle,
# with the non-system libraries they link in turn (Scout1247). A build that links
# SDL3 statically (as the iOS build does) has none: Frameworks is then left out.
non_system() {
    own_id=$(otool -D "$1" | tail -n +2)   # a library lists its own install name first
    otool -L "$1" | tail -n +2 | awk '{print $1}' | while read -r dep; do
        [ "$dep" = "$own_id" ] && continue
        case "$dep" in
        /usr/lib/*|/System/*|@executable_path/*|@loader_path/*) ;;
        *) echo "$dep" ;;
        esac
    done
}
# The file an @rpath/ dependency of a binary names, through the binary's run paths.
rpaths() {
    otool -l "$1" | awk '/cmd LC_RPATH/{f=1} f&&/ path /{print $2; f=0}'
}
resolve() {   # <binary> <dependency>
    case "$2" in
    @rpath/*)
        for rp in $(rpaths "$1"); do
            if [ -f "$rp/${2#@rpath/}" ]; then echo "$rp/${2#@rpath/}"; return 0; fi
        done
        echo "make_app: $2 of $1 is not in its run paths" >&2
        return 1 ;;
    *) echo "$2" ;;
    esac
}
# SDL3's licence for a library built from source (the build folder's RA2_SDL_SOURCE).
sdl_source=$(sed -n 's/^RA2_SDL_SOURCE:PATH=//p' "$(dirname "$binary")/CMakeCache.txt" 2>/dev/null || true)
bundle_lib() {
    lib=$1
    name=$(basename "$lib")
    [ -f "$contents/Frameworks/$name" ] && return 0
    /bin/cp -f "$lib" "$contents/Frameworks/$name"
    chmod 644 "$contents/Frameworks/$name"
    install_name_tool -id "@rpath/$name" "$contents/Frameworks/$name"
    # The library's licence beside it (SDL3: zlib).
    prefix=$(cd "$(dirname "$lib")/.." && pwd)
    for licence in LICENSE.txt LICENSE COPYING.txt; do
        if [ -n "$sdl_source" ] && [ "${name#libSDL3}" != "$name" ] && [ -f "$sdl_source/$licence" ]; then
            /bin/cp -f "$sdl_source/$licence" "$contents/Resources/${name%%.*}-$licence"
            break
        fi
        if [ -f "$prefix/$licence" ]; then
            /bin/cp -f "$prefix/$licence" "$contents/Resources/${name%%.*}-$licence"
            break
        fi
    done
    for dep in $(non_system "$lib"); do
        bundled=$contents/Frameworks/$name
        bundle_lib "$(resolve "$lib" "$dep")"
        install_name_tool -change "$dep" "@loader_path/$(basename "$dep")" "$bundled"
    done
}
# The engines load into the host's process, so @executable_path is the host's folder for them too.
for exe in RA2 $engines; do
    for linked in $(non_system "$contents/MacOS/$exe"); do
        bundle_lib "$(resolve "$contents/MacOS/$exe" "$linked")"
        install_name_tool -change "$linked" "@executable_path/../Frameworks/$(basename "$linked")" "$contents/MacOS/$exe"
    done
    # The build folder's run paths go (they name this Mac's folders).
    for rp in $(rpaths "$contents/MacOS/$exe"); do
        install_name_tool -delete_rpath "$rp" "$contents/MacOS/$exe"
    done
done
for file in "$contents/MacOS"/* "$contents/Frameworks"/*; do
    [ -f "$file" ] || continue
    if [ -n "$(non_system "$file")" ]; then
        echo "make_app: unbundled library left in $file:" >&2
        otool -L "$file" >&2
        exit 1
    fi
done
rmdir "$contents/Frameworks" 2>/dev/null || true

# The licence and source notices (packaging/notices.sh), with SDL3's licence when SDL is bundled.
sdl_licence=""
for f in "$contents/Resources"/libSDL3-*; do
    if [ -f "$f" ]; then sdl_licence=$f; fi
done
sh "$here/notices.sh" "$contents/Resources/licenses" ${sdl_licence:+"$sdl_licence"}
if [ -n "$sdl_licence" ]; then rm -f "$sdl_licence"; fi   # now licenses/SDL3-LICENSE.txt

# Never game data or a game executable in the bundle.
if find "$app" -type f \( -iname '*.mix' -o -iname '*.exe' -o -iname '*.mmx' -o -iname '*.tlb' -o -iname '*.dll' -o -iname '*.ini' \) | grep -q .; then
    echo "make_app: game files found in the bundle" >&2
    exit 1
fi

# Ad-hoc signature (this Mac only): the libraries and engines first, then the app.
for lib in "$contents/Frameworks"/*; do
    if [ -f "$lib" ]; then codesign --force --sign - "$lib"; fi
done
for engine in $engines; do
    codesign --force --sign - "$contents/MacOS/$engine"
done
codesign --force --sign - --identifier "$app_id" "$app"
codesign --verify --strict --deep "$app"
echo "make_app: $app"
