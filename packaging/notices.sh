#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Writes the licence and source notices every release artifact carries (lane P98; THIRD_PARTY.md "Release
# artifacts") into one folder:
#   packaging/notices.sh <folder> [<SDL3 licence file>] [--windows-runtime <llvm-mingw LICENSE.TXT>]
# The folder gets this repository's LICENSE (GPL-3.0), the vendored trees' licences, the launcher fonts' OFL texts
# (vendor/launcher-assets), SDL3's licence (when given),
# THIRD_PARTY.md, SOURCE.txt (the exact commits: this repository's and the vendored trees' from their PIN files) and
# README.txt (the disclaimer and the player guide: packaging/release/README.txt and docs/PLAYING.md). With
# --windows-runtime, also llvm-mingw's licence (its runtime is linked statically into the Windows build).
set -eu
[ $# -ge 1 ] || { echo "usage: $0 <folder> [<SDL3 licence>] [--windows-runtime <LICENSE.TXT>]" >&2; exit 64; }
out=$1
shift
sdl=""
runtime=""
while [ $# -gt 0 ]; do
    case "$1" in
    --windows-runtime) runtime=$2; shift 2 ;;
    *) sdl=$1; shift ;;
    esac
done
root=$(cd "$(dirname "$0")/.." && pwd)

mkdir -p "$out"
/bin/cp -f "$root/LICENSE" "$out/LICENSE"
/bin/cp -f "$root/vendor/ra2-rebuild/LICENSE.md" "$out/ra2-rebuild-LICENSE.md"
/bin/cp -f "$root/vendor/ra2-decomp/COPYING.md" "$out/ra2-decomp-COPYING.md"
/bin/cp -f "$root/vendor/ra2-decomp/LICENSE" "$out/ra2-decomp-LICENSE"
/bin/cp -f "$root/vendor/tibsun/LICENSE.md" "$out/tibsun-LICENSE.md"
/bin/cp -f "$root/THIRD_PARTY.md" "$out/THIRD_PARTY.md"
# The fonts built into the combined app's launcher (lane P106): their SIL Open Font License texts.
/bin/cp -f "$root/vendor/launcher-assets/Oxanium-OFL.txt" "$out/Oxanium-OFL.txt"
/bin/cp -f "$root/vendor/launcher-assets/IBMPlex-OFL.txt" "$out/IBMPlex-OFL.txt"
/bin/cp -f "$root/vendor/libarchive/COPYING" "$out/libarchive-COPYING.txt"   # mod import's .rar reader (Mac, iOS)
if [ -n "$sdl" ]; then
    [ -f "$sdl" ] || { echo "notices: no SDL3 licence at $sdl" >&2; exit 1; }
    /bin/cp -f "$sdl" "$out/SDL3-LICENSE.txt"
fi
if [ -n "$runtime" ]; then
    [ -f "$runtime" ] || { echo "notices: no llvm-mingw licence at $runtime" >&2; exit 1; }
    /bin/cp -f "$runtime" "$out/llvm-mingw-LICENSE.txt"
fi

pin() {   # <PIN file> <key>
    awk -v k="$2" '$1 == k {print $2; exit}' "$1"
}
commit=$(git -C "$root" rev-parse HEAD 2>/dev/null || echo unknown)
dirty=""
if [ "$commit" != unknown ] && [ -n "$(git -C "$root" status --porcelain --untracked-files=no 2>/dev/null)" ]; then
    dirty=" (with uncommitted changes: not a release build)"
fi
cat > "$out/SOURCE.txt" <<EOF
RA2: the complete corresponding source

RA2 is free software under the GNU General Public License, version 3 or later (LICENSE in this folder).
This build was made from:

  redalert2-modern  $commit$dirty
                    https://github.com/meastes/redalert2-modern/tree/$commit

That one commit holds every source file and build script of this build (git clone, then ./build.sh; see its
README.md). It vendors, unchanged:

  vendor/ra2-rebuild  redalert2-decomp $(pin "$root/vendor/ra2-rebuild/PIN" commit) (the Red Alert 2 rebuild tree)
  vendor/ra2-decomp   gibbo101/ra2-decomp $(pin "$root/vendor/ra2-decomp/PIN" upstream), carried by
                      redalert2-decomp $(pin "$root/vendor/ra2-decomp/PIN" redalert2-decomp) (the Yuri's Revenge tree)
  vendor/tibsun       OpenTS-Developers/TibSun $(pin "$root/vendor/tibsun/PIN" upstream), carried by
                      redalert2-decomp $(pin "$root/vendor/tibsun/PIN" redalert2-decomp) (headers)

Toolchain and libraries: SDL 3.4.2 (source tarball SHA-256 checked by build.sh), llvm-mingw 20261020 (Windows),
Xcode's clang (Mac and iOS). Licences of the vendored trees and libraries are in this folder; THIRD_PARTY.md
lists every source and its terms.
EOF

{
    cat "$root/packaging/release/README.txt"
    echo
    cat "$root/docs/PLAYING.md"
} > "$out/README.txt"
