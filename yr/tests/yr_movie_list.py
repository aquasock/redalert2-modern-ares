#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ctest yr-native-movie-list (lane P103; built with -DRA2_NATIVE_YR=ON): Options > Movies' list, and the movie a
row plays, in Yuri's Revenge through the real menus: Movies & Credits (0x1670), Play Movies (0x1678), the list's
first row, Play Movie (0x1861).

The owner's report (2026-12-09): the Movies list was empty in Yuri's Revenge while Red Alert 2's showed
"Intro Movie". Two faults, both fixed in yr/fixups.json:

  - lane P103: OwnerDraw::ListBoxHandler (0x00618D40) draws its rows only inside if (GetUpdateRect(...)), which
    begins its WM_PAINT. The port keeps no update regions, so GetUpdateRect answers 0 and no row was ever drawn:
    Fill_Movie_List added the rows and the paint showed the bevel over nothing. The client rectangle is the region
    when none is reported (as RA2's List_Proc has done since lane P12);
  - lane P104: FUN_0060D380 (0x0060D380) returned the dialog's result as int. The movie list's slot holds a
    MovieUnlockableInfo *, so Play Movie on a row read the pointer's truncated low half and the game died with
    SIGSEGV (Select_Game's case 14). The slot and its readers are pointer width, as RA2's Dialog_Box is since lane P8.

The shell draws at 800x600 (GAME-008), so the list box (control 0x744) is at 120,128 size 400x306 with 13-pixel
rows. The window is dumped as drawn every 700 ms (RA2_NATIVE_WINDOW_DUMP). Checks:

  - the text of the list's rows 1 and 2 (never the clicked row, whose selection fill is bright either way) is drawn:
    about 500 pixels of white or yellow on the frame where the list is up, none at all with the P103 fault;
  - after Play Movie something other than the shell is on the screen (the movie), and the run reaches its time
    limit with no signal: with the P104 fault the game died on the press. The run sets RA2_NATIVE_MOVIE_SKIP=1, so
    the movie is decoded and paced but not waited out; the fault was at the press, before any frame.

Skipped (77) without the installed game (gamemd.exe in --data-dir) and for the Windows build.

  yr_movie_list.py --binary <yr-native> --data-dir <game folder> --work <dir>
"""
import argparse
import glob
import os
import re
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tests'))
import game_process  # noqa: E402

# The movie list's first row, then Play Movie. Movies & Credits and Play Movies are clicked by control id
# (@ctl=; the shell's controls as the dialog log reports them), the row by game pixels: the list box has no
# control of its own per row and the shell always draws at 800x600.
SCRIPT = """\
s1+1500 click @ctl=1670
s2+1500 click @ctl=1678
s3+2000 click 200 134
s3+2500 click @ctl=1861
s4+9000 key Escape
"""

# Rows 1 and 2 of the list box on an 800x600 shell (control 0x744 at 120,128 size 400x306, LB_SETITEMHEIGHT 13;
# row 1 starts at y 141). Not row 0: the row the run clicks is drawn with the selection fill, and a filled row is
# bright whether or not any text was drawn. These two rows are only ever text.
LIST_TEXT = (122, 141, 518, 167)
# The shell's text is white or yellow (200 and up); its dimmed backdrop is dark red (below 120).
TEXT_LEVEL = 200
# The columns of the shell's right-hand button strip; the full-screen movie covers them.
SIDEBAR = (644, 199, 800, 241)


def read_bmp(path):
    """(width, height, rows of brightness) of a .bmp the host dumped: 24-bit, or 32-bit with bit fields.
    Brightness is the brightest of the pixel's channels, so the shell's yellow text (255,255,0) counts as bright
    as its white text."""
    with open(path, 'rb') as f:
        data = f.read()
    if data[:2] != b'BM':
        return None
    off = struct.unpack_from('<I', data, 10)[0]
    width, height = struct.unpack_from('<ii', data, 18)
    bits = struct.unpack_from('<H', data, 28)[0]
    if bits not in (24, 32) or width <= 0 or height == 0:
        return None
    flip = height > 0
    height = abs(height)
    step = bits // 8
    stride = ((width * step) + 3) & ~3
    rows = []
    for y in range(height):
        base = off + (height - 1 - y if flip else y) * stride
        line = data[base:base + width * step]
        rows.append([max(line[i], line[i + 1], line[i + 2]) for i in range(0, len(line) - step + 1, step)])
    return width, height, rows


def count_bright(rows, box, level=90):
    x0, y0, x1, y1 = box
    return sum(1 for y in range(y0, min(y1, len(rows))) for v in rows[y][x0:min(x1, len(rows[y]))] if v > level) \
        if rows else 0


def mean(rows, box):
    x0, y0, x1, y1 = box
    vals = [v for y in range(y0, min(y1, len(rows))) for v in rows[y][x0:min(x1, len(rows[y]))]]
    return sum(vals) / len(vals) if vals else 0.0


def frames(work):
    """The window dumps in the order they were written (win.<n>.bmp, or win-e<k>.<n>.bmp for the combined app)."""
    found = glob.glob(os.path.join(work, 'shots', 'win*.bmp'))
    def number(p):
        m = re.search(r'win(?:-e\d+)?\.(\d+)\.bmp$', os.path.basename(p))
        return int(m.group(1)) if m else 0
    return sorted(found, key=number)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--binary', required=True)
    ap.add_argument('--data-dir', default='')
    ap.add_argument('--work', required=True)
    ap.add_argument('--seconds', type=int, default=60)
    a = ap.parse_args()
    if not a.data_dir or not os.path.exists(os.path.join(a.data_dir, 'gamemd.exe')):
        print('skipped: no Yuri\'s Revenge install (gamemd.exe) in --data-dir')
        return 77
    if a.binary.lower().endswith('.exe'):
        print('skipped: run on the Mac build (the Windows build has the same game code)')
        return 77
    shutil.rmtree(a.work, ignore_errors=True)
    writes = os.path.join(a.work, 'w')
    shots = os.path.join(a.work, 'shots')
    os.makedirs(writes)
    os.makedirs(shots)
    script = os.path.join(a.work, 'movies.script')
    with open(script, 'w') as f:
        f.write(SCRIPT)
    # A fresh settings file, and the start-up movies on: the list's own movie is what this run plays.
    env = dict(os.environ, RA2_NATIVE_MOVIE_SKIP='1', RA2_NATIVE_IGNORE_FOCUS='1', RA2_NATIVE_MSG_LOG='0',
               RA2_NATIVE_DIALOG_LOG='1', RA2_NATIVE_SCRIPT_AS_USER='1',
               RA2_NATIVE_SETTINGS=os.path.join(a.work, 'settings'),
               RA2_NATIVE_WINDOW_DUMP=os.path.join(shots, 'win'), RA2_NATIVE_WINDOW_DUMP_MS='700')
    env.pop('RA2_NATIVE_ENHANCEMENTS', None)
    env.pop('RA2_NATIVE_FORCE_END', None)
    cmd = [a.binary, '--data-dir', a.data_dir, '--run-to=never', '--run-seconds=%d' % a.seconds,
           '--write-dir=' + writes, '--input-script=' + script, '--game-args=-noaudio -CD.']
    with open(os.path.join(a.work, 'run.log'), 'w') as log:
        game_process.run(cmd, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=a.seconds + 120)
    text = open(os.path.join(a.work, 'run.log'), errors='replace').read()

    failures = []
    stop = [l for l in text.splitlines() if 'stopped:' in l]
    if not stop or 'time limit' not in stop[-1]:
        failures.append('the run stopped early: %s' % (stop[-1] if stop else 'no stop line'))

    listed, row_text, after = [], 0, None
    for path in frames(a.work):
        picture = read_bmp(path)
        if not picture:
            continue
        rows = picture[2]
        bright = count_bright(rows, LIST_TEXT, TEXT_LEVEL)
        listed.append((os.path.basename(path), bright))
        if bright > 150 and after is None:
            row_text = bright
            row_frame = rows
    if not listed:
        failures.append('the host dumped no window picture (RA2_NATIVE_WINDOW_DUMP)')
    else:
        print('frames: %d; the list rows drew %d bright pixels (best frame)' % (
            len(listed), max(b for _, b in listed)))
        if max(b for _, b in listed) <= 150:
            failures.append('the movie list drew no row (lane P103: the owner-draw list paints its rows inside '
                            'GetUpdateRect, which this port answers none for)')
    # The movie: a frame after the list's own differs from it across the shell's button strip, which only a
    # picture drawn over the whole screen (the movie) can do.
    if row_text:
        index = [b for _, b in listed].index(max(b for _, b in listed))
        base = mean(row_frame, SIDEBAR)
        changed = []
        for path in frames(a.work)[index + 1:]:
            picture = read_bmp(path)
            if picture:
                changed.append(abs(mean(picture[2], SIDEBAR) - base))
        print('after Play Movie: the strip moved by up to %.0f (frames %d)' % (
            max(changed) if changed else 0, len(changed)))
        if not changed or max(changed) < 12:
            failures.append('Play Movie left the shell on the screen: the movie did not play')
    for f in failures:
        print('FAIL: ' + f)
    print('%s (%s)' % ('FAIL' if failures else 'OK', a.work))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
