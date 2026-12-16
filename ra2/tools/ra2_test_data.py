#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Lane L9: the played checks' view of the installed game on Linux, at the resolution their clicks assume.

The routes' menu clicks (ra2/tests/ra2_routes.py START, tools/ra2_skirmish_wrap.py, main's tests through
it) are game pixels at 1024x768, the resolution in the RA2.INI of the install they were written against.
The game runs at whatever its RA2.INI's [Video] says, and the write folder each check starts empty, so the
data folder's own RA2.INI decides. The Steam copy ships ScreenWidth=640 / ScreenHeight=480: on a CachyOS desktop every
route reached the main menu, its first click (834,304, off a 640x480 screen) opened the wrong dialog and
no skirmish ever started (13 of 20 ra2-quick checks failed the same way). The user's game folder is read
only to the checks and is never changed, so this makes a folder beside the build: a symbolic link to each
entry of the install, and RA2.INI and RA2MD.INI (the Yuri's Revenge settings) copied with [Video]
ScreenWidth and ScreenHeight set to --screen, every other line kept. ra2/ra2.cmake points the Linux checks
at it; the Mac, iOS and Windows checks read the install as before.

    python3 ra2/tools/ra2_test_data.py --data-dir <installed game> --out <build>/test-data [--screen 1024x768]

The folder is made again on each run (configure time), so a changed install or --screen is picked up.
"""
import argparse
import os
import shutil
import sys

INI_NAMES = ('ra2.ini', 'ra2md.ini')     # matched without case: the Steam copy spells them RA2.INI, RA2MD.INI


def set_video(text, width, height):
    """The INI text with [Video] ScreenWidth/ScreenHeight set (the section added if missing), CRLF line ends."""
    lines = text.splitlines()
    out, in_video, have_video, wrote_w, wrote_h = [], False, False, False, False

    def finish_video():
        nonlocal wrote_w, wrote_h
        if not wrote_w:
            out.append('ScreenWidth=%d' % width)
        if not wrote_h:
            out.append('ScreenHeight=%d' % height)
        wrote_w = wrote_h = True

    for line in lines:
        if line.startswith('['):
            if in_video:
                # Before the blank lines that end the section, as the game writes it.
                tail = []
                while out and not out[-1].strip():
                    tail.append(out.pop())
                finish_video()
                out.extend(tail)
            in_video = line.strip().lower() == '[video]'
            have_video = have_video or in_video
        elif in_video and line.lower().startswith('screenwidth='):
            out.append('ScreenWidth=%d' % width)
            wrote_w = True
            continue
        elif in_video and line.lower().startswith('screenheight='):
            out.append('ScreenHeight=%d' % height)
            wrote_h = True
            continue
        out.append(line)
    if in_video:
        finish_video()
    if not have_video:
        out += ['', '[Video]']
        finish_video()
    return '\r\n'.join(out) + '\r\n'


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--data-dir', required=True, help='the installed game (read only)')
    ap.add_argument('--out', required=True, help='the folder to make (replaced on each run)')
    ap.add_argument('--screen', default='1024x768', help='the [Video] resolution written into the INIs (WxH)')
    a = ap.parse_args()
    try:
        width, height = (int(v) for v in a.screen.lower().split('x'))
    except ValueError:
        ap.error('--screen must be WxH, e.g. 1024x768')
    src = os.path.abspath(a.data_dir)
    out = os.path.abspath(a.out)
    if not os.path.isdir(src):
        print('ra2_test_data: no folder %s' % src, file=sys.stderr)
        return 1
    if os.path.commonpath([src, out]) == src:
        print('ra2_test_data: --out must be outside the installed game', file=sys.stderr)
        return 1
    if os.path.lexists(out):
        if os.path.islink(out) or not os.path.isdir(out):
            os.remove(out)
        else:
            shutil.rmtree(out)
    os.makedirs(out)
    inis = []
    for name in sorted(os.listdir(src)):
        if name.lower() in INI_NAMES:
            with open(os.path.join(src, name), encoding='latin-1', newline='') as f:
                text = f.read()
            with open(os.path.join(out, name), 'w', encoding='latin-1', newline='') as f:
                f.write(set_video(text, width, height))
            inis.append(name)
        else:
            os.symlink(os.path.join(src, name), os.path.join(out, name))
    for name in ('RA2.INI', 'RA2MD.INI'):    # none in the install: the game's defaults, at --screen
        if name.lower() not in (n.lower() for n in inis):
            with open(os.path.join(out, name), 'w', encoding='latin-1', newline='') as f:
                f.write(set_video('', width, height))
            inis.append(name)
    print('ra2_test_data: %s -> %s (%s at %dx%d)' % (src, out, ', '.join(inis) or 'no INI', width, height))
    return 0


if __name__ == '__main__':
    sys.exit(main())
