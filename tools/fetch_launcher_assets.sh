#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Re-pins or verifies vendor/launcher-assets (lane P106: the combined app's launcher fonts, SIL OFL 1.1, their licences
# and stb_truetype.h), as tools/update_yr_vendor.sh does for the Yuri's Revenge trees:
#
#   tools/fetch_launcher_assets.sh            download every file from its "url" line in vendor/launcher-assets/PIN
#                                             (change a URL there to move to another upstream commit) into the folder
#                                             and rewrite the PIN's sha256 lines
#   tools/fetch_launcher_assets.sh --verify   download them to a temporary folder and compare with the vendored files
#
# The files are copied unchanged (the OFL's Reserved Font Names forbid modified fonts under the same names). The build
# never downloads: a clone builds from the vendored files.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
dir="$root/vendor/launcher-assets"
pin="$dir/PIN"
verify=0
[[ "${1:-}" == --verify ]] && verify=1
work=$(mktemp -d "${TMPDIR:-/tmp}/launcher-assets.XXXXXX")
trap '/bin/rm -rf "$work"' EXIT
sha() { { if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$1"; else sha256sum "$1"; fi; } | awk '{print $1}'; }
status=0
names=()
while read -r kind name url; do
  [[ "$kind" == url ]] || continue
  curl -sfL -o "$work/$name" "$url" || { echo "fetch: $url failed" >&2; exit 1; }
  names+=("$name")
  if [[ $verify == 1 ]]; then
    if cmp -s "$work/$name" "$dir/$name"; then echo "same: $name"; else echo "DIFFERS: $name" >&2; status=1; fi
  fi
done < "$pin"
[[ $verify == 1 ]] && exit $status
for name in "${names[@]}"; do /bin/cp -f "$work/$name" "$dir/$name"; done
{
  grep -v '^sha256 ' "$pin"
  for name in "${names[@]}"; do echo "sha256 $(sha "$dir/$name") $name"; done
} > "$work/PIN"
/bin/cp -f "$work/PIN" "$pin"
echo "vendor/launcher-assets re-pinned (${#names[@]} files); run tools/check_tree.py, build and commit"
