#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Re-vendor libarchive (vendor/libarchive) from an official release tarball:
#
#   tools/update_libarchive_vendor.sh <version> [<libarchive-<version>.tar.xz>]
#
# Without a tarball, downloads https://github.com/libarchive/libarchive/releases/download/v<version>/libarchive-<version>.tar.xz
# (HTTPS only); LIBARCHIVE_SHA256=<hex> refuses a tarball of another digest. Writes vendor/libarchive: the tarball's
# COPYING and libarchive/*.c, *.h, copied unchanged (no tests, tools or docs), with a PIN naming the release, the
# tarball's SHA-256 and every vendored file's SHA-256 (tools/check_tree.py checks it). The tarball is only read; on
# the release the PIN names, the files and the PIN come out as they are. Which of the files are built is
# CMakeLists.txt's choice (ra2_libarchive_sources), its configuration platform/sdl/libarchive/config.h.
set -euo pipefail
[[ $# -ge 1 && $# -le 2 ]] || { sed -n '3,6p' "$0" | sed 's/^# \{0,1\}//' >&2; exit 64; }
version=$1
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "update_libarchive_vendor: $version is not a release (3.8.11, say)" >&2; exit 64; }
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/.." && pwd)
vendor="$root/vendor/libarchive"
name="libarchive-$version.tar.xz"
work=$(mktemp -d "${TMPDIR:-/tmp}/libarchive-revendor.XXXXXX")
trap '/bin/rm -rf "$work"' EXIT
if [[ $# -ge 2 ]]; then
  tarball=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
  [[ -f "$tarball" ]] || { echo "update_libarchive_vendor: no $2" >&2; exit 1; }
else
  url="https://github.com/libarchive/libarchive/releases/download/v$version/$name"
  echo "update_libarchive_vendor: downloading $url"
  curl -fL --proto '=https' --proto-redir '=https' -o "$work/$name" "$url"
  tarball="$work/$name"
fi
digest=$(shasum -a 256 "$tarball" | cut -c1-64)
if [[ -n "${LIBARCHIVE_SHA256:-}" && "$digest" != "$LIBARCHIVE_SHA256" ]]; then
  echo "update_libarchive_vendor: $tarball has SHA-256 $digest, not $LIBARCHIVE_SHA256" >&2
  exit 1
fi
top="libarchive-$version"
mkdir "$work/x"
tar -xJf "$tarball" -C "$work/x" "$top/COPYING" "$top/libarchive"
[[ -f "$work/x/$top/COPYING" ]] || { echo "update_libarchive_vendor: no $top/COPYING in $tarball" >&2; exit 1; }
mkdir -p "$work/vendor/libarchive"
/bin/cp "$work/x/$top/COPYING" "$work/vendor/COPYING"
find "$work/x/$top/libarchive" -maxdepth 1 -type f \( -name '*.c' -o -name '*.h' \) -exec /bin/cp {} "$work/vendor/libarchive/" \;
{
  echo "# vendor/libarchive: libarchive $version (libarchive/libarchive), the library sources from the release"
  echo "# $name (sha256 $digest): COPYING and libarchive/*.c,*.h,"
  echo "# copied unchanged by tools/update_libarchive_vendor.sh; no tests, tools or docs. Never edit: the port's"
  echo "# configuration is platform/sdl/libarchive/config.h, the files built are CMakeLists.txt's ra2_libarchive_sources."
  echo "# Licence: BSD-2-Clause (COPYING; a few files also UC Regents 3-clause, public domain, or CC0/OpenSSL/Apache-2.0,"
  echo "# as COPYING lists). tools/check_tree.py checks this list."
  echo "upstream v$version"
  (cd "$work/vendor" && find . -type f | sed 's#^\./##' | LC_ALL=C sort | while read -r f; do
     echo "sha256 $(shasum -a 256 "$f" | cut -c1-64) $f"
   done)
} > "$work/PIN"
/bin/mv "$work/PIN" "$work/vendor/PIN"
/bin/rm -rf "$vendor"
/bin/mv "$work/vendor" "$vendor"
echo "update_libarchive_vendor: vendor/libarchive at $version ($(grep -c '^sha256 ' "$vendor/PIN") files; tarball SHA-256 $digest)"
