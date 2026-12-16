#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Builds the binary release (lane P98; user decision 2026-12-03: a GitHub Release of "RA2", labelled a preview, with
# Mac, Windows and a sideloadable unsigned iOS .ipa) into dist/:
#
#   RA2-mac.zip              RA2.app (Red Alert 2 + Yuri's Revenge; arm64, macOS 13+; ad-hoc signed, not notarised)
#   RA2-windows-x64.zip      RA2/ (RA2.exe, ra2-engine.dll, yr-engine.dll, SDL3.dll; Windows 10+), README.txt
#   RA2-ios-unsigned.ipa     Payload/RA2YR.app (iOS 17+), no signature and no provisioning profile: players sign it
#   RELEASE_NOTES.md         the release page's text (packaging/release/README.txt and docs/PLAYING.md)
#   SHA256SUMS.txt           the SHA-256 of each file above
#
#   packaging/make_release.sh [--no-build] [--allow-dirty] [--game-exe <game.exe>] [--yr-exe <gamemd.exe>]
#
# Each artifact carries the licence and source notices (packaging/notices.sh) in a licenses folder. The script builds
# with build.sh (mac-one, windows-one, ios device; RA2_RELEASE_BUILD, default build/release, holds their folders;
# --no-build packages what is there), then refuses to package:
#   * a signed or provisioned iOS bundle (it strips the build's signature and profile, then audit_ios_bundle.py
#     --release checks that none is left and that codesign finds no signature);
#   * any game data: a file with a game extension or name in any artifact (tools/check_tree.py's lists; the Windows
#     program files are named one by one), and, with --game-exe/--yr-exe (the player's own executables, read only),
#     any sampled 64-byte piece of their code or resources in a shipped binary (tools/check_tree.py --scan, and the iOS
#     bundle audit);
#   * a Mac app that links a library outside the bundle and the system, or whose minimum macOS is not RA2_MAC_MIN;
#   * a working tree with uncommitted changes (SOURCE.txt must name the exact source), unless --allow-dirty.
# Nothing is signed with a developer identity, tagged, pushed or published: the owner cuts a draft release from
# dist/ and the user publishes it. Needs what build.sh needs (RA2_LLVM_MINGW, RA2_SDL_SOURCE).
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"

build=1 allow_dirty=0 game_exe="" yr_exe=""
while [[ $# -gt 0 ]]; do
  case "$1" in
    --no-build) build=0; shift ;;
    --allow-dirty) allow_dirty=1; shift ;;
    --game-exe) game_exe=$2; shift 2 ;;
    --yr-exe) yr_exe=$2; shift 2 ;;
    *) sed -n '3,13p' "$0" | sed 's/^# \{0,1\}//' >&2; exit 64 ;;
  esac
done
die() { echo "make_release: $*" >&2; exit 1; }
say() { echo "make_release: $*"; }

if [[ -n "$(git status --porcelain --untracked-files=no)" ]]; then
  [[ $allow_dirty == 1 ]] || die "the working tree has uncommitted changes: commit them first (or --allow-dirty for a trial)"
  say "WARNING: uncommitted changes; SOURCE.txt says so and this is not a release build"
fi
for exe in "$game_exe" "$yr_exe"; do
  [[ -z "$exe" || -f "$exe" ]] || die "no file at $exe"
done

rb="${RA2_RELEASE_BUILD:-build/release}"
mac_min="${RA2_MAC_MIN:-13.0}"
unset RA2_IOS_TEAM RA2_IOS_PROFILE   # the release .ipa is never signed with a team
if [[ $build == 1 ]]; then
  RA2_MAC_MIN="$mac_min" RA2_BUILD_DIR="$rb/mac" ./build.sh mac-one
  RA2_BUILD_DIR="$rb/windows-one" ./build.sh windows-one
  RA2_BUILD_DIR="$rb/ios-device" ./build.sh ios device
fi
mac_app="$rb/mac/RA2YR.app"
win_dir="$rb/windows-one/RA2"
ios_app="$rb/ios-device/RA2YR.app"
for p in "$mac_app" "$win_dir" "$ios_app"; do [[ -d "$p" ]] || die "$p is missing: build it (without --no-build)"; done

dist="$root/dist"
stage=$(mktemp -d "${TMPDIR:-/tmp}/ra2-release.XXXXXX")
trap 'rm -rf "$stage"' EXIT
rm -rf "$dist"
mkdir -p "$dist"

# ---- game data: refused in every artifact ----------------------------------------------------------------------
# tools/check_tree.py's extension and name lists, read from it so the two stay one list.
read -r -a game_ext < <(python3 -I -c "
import ast, sys
src = open(sys.argv[1]).read()
for n in ast.parse(src).body:
    if isinstance(n, ast.Assign) and n.targets[0].id in ('GAME_EXTENSIONS', 'GAME_NAMES'):
        print(' '.join(sorted(ast.literal_eval(n.value))), end=' ')
print()
" tools/check_tree.py)
[[ ${#game_ext[@]} -gt 20 ]] || die "could not read the game file lists from tools/check_tree.py"
no_game_data() {   # <folder> [<allowed relative path>...]: no file with a game extension or name
  local dir="$1"; shift
  local bad
  bad=$(cd "$dir" && find . -type f | sed 's|^\./||' | while read -r f; do
    allowed=0
    for a in "$@"; do [[ "$f" == "$a" ]] && allowed=1; done
    [[ $allowed == 1 ]] && continue
    lower=$(printf '%s' "$(basename "$f")" | tr '[:upper:]' '[:lower:]')
    for g in "${game_ext[@]}"; do
      if [[ "$g" == .* && "$lower" == *"$g" ]] || [[ "$lower" == "$g" ]]; then echo "$f"; break; fi
    done
  done)
  [[ -z "$bad" ]] || die "game data or signing material in $dir: $bad"
  # Nothing large but the program files (the games' data files run to hundreds of MB; ours stay under 32 MB each).
  bad=$(find "$dir" -type f -size +32M)
  [[ -z "$bad" ]] || die "a file over 32 MB in $dir: $bad"
}
scan_binaries() {   # <binary>...: no sampled piece of the player's game.exe / gamemd.exe code or resources
  local exe
  for exe in "$game_exe" "$yr_exe"; do
    [[ -n "$exe" ]] || continue
    python3 -I tools/check_tree.py --game-exe "$exe" --scan "$@" >/dev/null ||
      { python3 -I tools/check_tree.py --game-exe "$exe" --scan "$@" | grep -v '^ok' >&2; die "the scan against $(basename "$exe") failed"; }
    say "scan: none of $(basename "$exe")'s sampled code/resource pieces in $(printf '%s ' "${@##*/}")"
  done
}
need_notices() {   # <licenses folder> [windows]
  local f
  for f in LICENSE ra2-rebuild-LICENSE.md ra2-decomp-COPYING.md ra2-decomp-LICENSE tibsun-LICENSE.md THIRD_PARTY.md \
           SOURCE.txt README.txt Oxanium-OFL.txt IBMPlex-OFL.txt SDL3-LICENSE.txt libarchive-COPYING.txt ${2:+llvm-mingw-LICENSE.txt}; do
    [[ -s "$1/$f" ]] || die "$1/$f is missing"
  done
}

# ---- Mac --------------------------------------------------------------------------------------------------------
say "Mac: $mac_app"
ditto "$mac_app" "$stage/mac/RA2.app"
app="$stage/mac/RA2.app"
need_notices "$app/Contents/Resources/licenses"
no_game_data "$app"
minos=$(/usr/libexec/PlistBuddy -c 'Print :LSMinimumSystemVersion' "$app/Contents/Info.plist")
[[ "$minos" == "$mac_min" ]] || die "RA2.app's LSMinimumSystemVersion is $minos, not $mac_min (build with the SDL source: build.sh mac-one)"
for f in "$app/Contents/MacOS/"* "$app/Contents/Frameworks/"*; do
  [[ -f "$f" ]] || continue
  m=$(otool -l "$f" | awk '/LC_BUILD_VERSION/{b=1} b&&/minos/{print $2; exit}')
  [[ "$m" == "$mac_min" ]] || die "$(basename "$f") targets macOS $m, not $mac_min"
  if otool -L "$f" | tail -n +2 | awk '{print $1}' | grep -v -e '^/usr/lib/' -e '^/System/' -e '^@executable_path/../Frameworks/' \
       -e "^$(otool -D "$f" | tail -n +2)\$" | grep -q .; then
    die "$(basename "$f") links a library outside the bundle and the system: $(otool -L "$f")"
  fi
  if otool -l "$f" | grep -q LC_RPATH; then die "$(basename "$f") keeps a run path (a build folder)"; fi
done
codesign --verify --deep --strict "$app" || die "RA2.app's signature does not verify"
scan_binaries "$app/Contents/MacOS/"* "$app/Contents/Frameworks/"*
(cd "$stage/mac" && ditto -c -k --keepParent RA2.app "$dist/RA2-mac.zip")

# ---- Windows ----------------------------------------------------------------------------------------------------
say "Windows: $win_dir"
ditto "$win_dir" "$stage/win/RA2"
need_notices "$stage/win/RA2/licenses" windows
no_game_data "$stage/win/RA2" RA2.exe ra2-engine.dll yr-engine.dll SDL3.dll
[[ "$(ls "$stage/win/RA2" | sort | tr '\n' ' ')" == "licenses ra2-engine.dll RA2.exe SDL3.dll yr-engine.dll " ]] ||
  die "unexpected files in the Windows folder: $(ls "$stage/win/RA2")"
cp "$stage/win/RA2/licenses/README.txt" "$stage/win/RA2/README.txt"
scan_binaries "$stage/win/RA2/"*.exe "$stage/win/RA2/"*.dll
(cd "$stage/win" && ditto -c -k --norsrc --noextattr --noacl --keepParent RA2 "$dist/RA2-windows-x64.zip")

# ---- iOS: the unsigned .ipa -------------------------------------------------------------------------------------
say "iOS: $ios_app"
payload="$stage/ios/Payload"
mkdir -p "$payload"
ditto "$ios_app" "$payload/RA2YR.app"
ipa_app="$payload/RA2YR.app"
# P93's method: the signature and profile out (a build with RA2_IOS_TEAM had both; an unsigned one has the linker's
# ad-hoc signature only), then the notices in.
rm -rf "$ipa_app/_CodeSignature" "$ipa_app/embedded.mobileprovision"
codesign --remove-signature "$ipa_app/RA2YR" 2>/dev/null || true
sdl_licence="$ipa_app/licenses/SDL3-LICENSE.txt"
[[ -f "$sdl_licence" ]] || die "the iOS bundle has no licenses/SDL3-LICENSE.txt (rebuild: ./build.sh ios device)"
sh packaging/notices.sh "$ipa_app/licenses"
need_notices "$ipa_app/licenses"
no_game_data "$ipa_app"
bundle_id=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$ipa_app/Info.plist")
[[ "$bundle_id" == io.github.ra2native.RA2 ]] || die "the iOS bundle id is $bundle_id, not io.github.ra2native.RA2 (the players' saves live there)"
python3 -I packaging/audit_ios_bundle.py "$ipa_app" --executable RA2YR --bundle-id "$bundle_id" --release \
  ${game_exe:+--game-exe "$game_exe"}
if [[ -n "$yr_exe" ]]; then
  python3 -I packaging/audit_ios_bundle.py "$ipa_app" --executable RA2YR --bundle-id "$bundle_id" --release --game-exe "$yr_exe"
fi
scan_binaries "$ipa_app/RA2YR"
(cd "$stage/ios" && ditto -c -k --norsrc --noextattr --noacl --keepParent Payload "$dist/RA2-ios-unsigned.ipa")

# ---- notes and sums ---------------------------------------------------------------------------------------------
{ cat packaging/release/README.txt; echo; cat docs/PLAYING.md; } > "$dist/RELEASE_NOTES.md"
(cd "$dist" && shasum -a 256 RA2-mac.zip RA2-windows-x64.zip RA2-ios-unsigned.ipa RELEASE_NOTES.md > SHA256SUMS.txt)
say "dist/:"
(cd "$dist" && ls -l && cat SHA256SUMS.txt)
