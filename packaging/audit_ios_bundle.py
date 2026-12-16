#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Audit the iOS app bundle (build-ios.command; Scout1247): it holds only the
rebuilt game, its Info.plist, the SDL3 licence, the icon (packaging/icon), the
signature, the launcher fonts' licences (the combined app: the fonts are built into
its executable) and, in a release, the licence and source notices; never game data,
a game executable or original code.

    python3 packaging/audit_ios_bundle.py build/ios-simulator/RA2.app [--game-exe <game.exe>]
    python3 packaging/audit_ios_bundle.py build/ios-simulator/YR.app --executable YR \
        --bundle-id io.github.ra2native.YR [--game-exe <gamemd.exe>]       (lane Y7)

Checks: an allowlist of the bundle's files; no symbolic links; no file with a
game-data or Windows-program extension; the executable is an arm64 Mach-O that
links no library outside the system (SDL3 is static). With --game-exe (the
user's own game.exe, read only, never stored), it also samples the original's
code (.text) and resources (.rsrc) in 64-byte pieces (those with at least 24
different byte values, every 1 KB) and requires that none of them appears in
the executable: the native game reads game.exe's data at run time and carries
none of its code. (.data/.rdata are not sampled: tables the native tree
generates at compile time, such as the CRC-32 and fast-math tables, are equal
to the original's by construction.)
"""
import argparse
import pathlib
import plistlib
import struct
import subprocess
import sys

REQUIRED = {"Info.plist", "licenses/SDL3-LICENSE.txt", "licenses/libarchive-COPYING.txt",
            "AppIcon60x60@2x.png", "AppIcon60x60@3x.png", "AppIcon76x76@2x~ipad.png", "AppIcon83.5x83.5@2x~ipad.png"}
OPTIONAL = {"PkgInfo", "_CodeSignature/CodeResources", "embedded.mobileprovision"}
# The release's licence and source notices (packaging/notices.sh, added by packaging/make_release.sh; lane P98).
NOTICES = {"licenses/" + n for n in ("LICENSE", "ra2-rebuild-LICENSE.md", "ra2-decomp-COPYING.md", "ra2-decomp-LICENSE",
                                     "tibsun-LICENSE.md", "THIRD_PARTY.md", "SOURCE.txt", "README.txt")}
# The combined app's launcher fonts are built into its executable (lane P106): their licences, in every bundle that
# carries them (the build adds them; notices.sh too). Font files themselves never sit in the bundle.
FONT_LICENCES = {"licenses/Oxanium-OFL.txt", "licenses/IBMPlex-OFL.txt"}
NOTICES |= FONT_LICENCES
GAME_EXTENSIONS = {".mix", ".mmx", ".exe", ".dll", ".tlb", ".ini", ".map", ".mpr", ".csf", ".pkt", ".bik",
                   ".vqa", ".shp", ".pal", ".aud", ".wav", ".sav", ".str", ".yrm", ".vxl", ".hva", ".tem", ".sno",
                   ".urb", ".des", ".lun", ".ubn", ".dsk"}


def pe_sections(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    count, opt = struct.unpack_from("<HH", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    table = pe + 24 + opt
    for i in range(count):
        name = data[table + 40 * i: table + 40 * i + 8].rstrip(b"\0").decode("latin-1")
        raw_size, raw_ptr = struct.unpack_from("<II", data, table + 40 * i + 16)
        yield name, data[raw_ptr: raw_ptr + raw_size]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("bundle", type=pathlib.Path)
    ap.add_argument("--game-exe", type=pathlib.Path, help="the user's game.exe: sample its code and resources")
    ap.add_argument("--executable", default="RA2", help="the bundle's executable (YR for Yuri's Revenge)")
    ap.add_argument("--bundle-id", default="io.github.ra2native.RA2")
    ap.add_argument("--release", action="store_true",
                    help="a release bundle (make_release.sh): the notices present, no signature or profile")
    args = ap.parse_args()
    required = REQUIRED | {args.executable}
    bundle = args.bundle
    failures = []
    if any(p.is_symlink() for p in bundle.rglob("*")):
        failures.append("the bundle has symbolic links")
    files = {p.relative_to(bundle).as_posix() for p in bundle.rglob("*") if p.is_file()}
    if args.executable == "RA2YR":
        required |= FONT_LICENCES
    if required - files:
        failures.append("missing: %s" % sorted(required - files))
    if files - required - OPTIONAL - NOTICES:
        failures.append("not on the allowlist: %s" % sorted(files - required - OPTIONAL - NOTICES))
    if args.release:
        # A release bundle: every notice, and neither a signature nor a provisioning profile (the player signs it).
        if NOTICES - files:
            failures.append("release notices missing: %s" % sorted(NOTICES - files))
        signed = sorted(files & {"_CodeSignature/CodeResources", "embedded.mobileprovision"})
        if signed:
            failures.append("a release bundle must be unsigned and carry no provisioning profile: %s" % signed)
        exe_path = bundle / args.executable
        if exe_path.is_file():
            sig = subprocess.run(["codesign", "-dv", str(exe_path)], capture_output=True, text=True)
            if "not signed at all" not in sig.stderr:
                failures.append("the release executable is signed: %s" % sig.stderr.strip().splitlines()[:2])
    games = sorted(f for f in files if pathlib.PurePosixPath(f).suffix.lower() in GAME_EXTENSIONS)
    if games:
        failures.append("game files in the bundle: %s" % games)
    info = plistlib.loads((bundle / "Info.plist").read_bytes()) if "Info.plist" in files else {}
    if info.get("CFBundleExecutable") != args.executable or info.get("CFBundleIdentifier") != args.bundle_id:
        failures.append("Info.plist names another executable or bundle id")
    exe = bundle / args.executable
    if exe.is_file():
        kind = subprocess.run(["file", "-b", str(exe)], capture_output=True, text=True).stdout
        if "Mach-O 64-bit executable arm64" not in kind:
            failures.append("the executable is not an arm64 Mach-O: %s" % kind.strip())
        libs = subprocess.run(["otool", "-L", str(exe)], capture_output=True, text=True).stdout.splitlines()[1:]
        foreign = [l.split()[0] for l in libs if l.strip() and not l.split()[0].startswith(("/usr/lib/", "/System/"))]
        if foreign:
            failures.append("links libraries outside the system: %s" % foreign)
    sampled = found = 0
    if args.game_exe and exe.is_file():
        binary = exe.read_bytes()
        original = args.game_exe.read_bytes()
        for name, section in pe_sections(original):
            if name not in (".text", ".rsrc"):
                continue
            for at in range(0, len(section) - 64, 1024):
                piece = section[at: at + 64]
                if len(set(piece)) < 24:
                    continue
                sampled += 1
                if binary.find(piece) >= 0:
                    found += 1
        if not sampled:
            failures.append("no pieces of game.exe's code or resources could be sampled")
        elif found:
            failures.append("%d of %d sampled pieces of %s's code and resources are in the executable" % (found, sampled, args.game_exe.name))
    if failures:
        sys.exit("iOS bundle audit FAILED:\n  " + "\n  ".join(failures))
    print("PASS iOS bundle audit: %d files (%s), SDK %s, no game files, no libraries outside the system%s" % (
        len(files), ", ".join(sorted(files)), info.get("DTSDKName", "?"),
        "; none of %d sampled pieces of %s's code and resources in the executable" % (sampled, args.game_exe.name) if sampled else ""))


if __name__ == "__main__":
    main()
