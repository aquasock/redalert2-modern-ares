#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ctest ra2-native-menu-zoom (lane P103, GitHub issue #5): the shell's menus with Trackpad and wheel zoom on.

The report (Linux, window and mode 1280x720, zoomgestures=on): the Options page came out at the wrong size and place.
With the zoom row on, Red Alert 2's screen is made twice the mode in its map column and in its height above the command
bar (the render scale, ra2/glue/zoom_native.inc RB_Render_Size; 2392x1408 for 1280x720), the shell centres its 800x600
menu on that screen, and the host shows the screen's centre at the window's scale (platform/sdl/host.cpp
update_layout_scaled; with Menu fill's Scale to fit, the 800x600 menu as large as the window holds). So each page must
look as it does with the row off. Yuri's Revenge runs its menus in their own 800x600 shell mode without a render scale,
so only Red Alert 2 is run here.

Runs, each with the row on and off (RA2_NATIVE_ENHANCEMENTS), the window set with RA2_NATIVE_WINDOW_SIZE:
  16x9   mode 1280x720, window 1280x720 (the report's)
  4x3    mode 1024x768, window 1280x720 (a 4:3 mode in a wide window)
  wide   mode 1280x720, window 1280x720, the Mac's widescreen on (RA2_NATIVE_WIDESCREEN=1)
  fit    mode 1280x720, window 1280x720, Menu fill's Scale to fit
Main menu -> Options (the column's fifth button, at the scaled screen's centre with the row on), a window dump.
Checks: the run reaches its time limit with no trap or fault; with the row on the log names the render scale; the Options
page's lit bounds in the window are those of the run with the row off (within 2 pixels) and fill the rectangle the menu
must take (the 800x600 menu centred at the picture's scale, or scaled to fit); at most 3% of 8x8 tiles differ (the
column's monitor movie and button lights left out). Skipped (77) without the installed game.

  menu_zoom.py --binary <ra2-native> --data-dir <game folder> --game-exe <game.exe> --work <dir>
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game_process  # noqa: E402
from resolution_change import read_bmp  # noqa: E402

TOLERANCE = 40
SLACK = 0.03
EDGE = 2
# Left out of the tile comparison, in the 800x600 menu's own pixels: the column's monitor (a looping movie), the
# column buttons' lights (a wall clock), the status line under the pointer.
ALLOWED = [(650, 30, 150, 115), (630, 190, 170, 410), (0, 570, 640, 30)]
RUNS = [
    # name, mode, window, extra enhancements, extra environment
    ('16x9', (1280, 720), (1280, 720), '', {}),
    ('4x3', (1024, 768), (1280, 720), '', {}),
    ('wide', (1280, 720), (1280, 720), '', {'RA2_NATIVE_WIDESCREEN': '1'}),
    ('fit', (1280, 720), (1280, 720), ',menufill=fit', {}),
]


def scaled(mode, zoom):
    w, h = mode
    return ((w - 168) * 2 + 168, (h - 32) * 2 + 32) if zoom else (w, h)


def run(a, name, mode, window, enh, extra, zoom):
    work = os.path.join(a.work, name + ('-zoom' if zoom else '-off'))
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.join(work, 'write'))
    os.makedirs(os.path.join(work, 'home'))
    with open(os.path.join(work, 'write', 'RA2.INI'), 'w') as f:
        f.write('[Video]\r\nScreenWidth=%d\r\nScreenHeight=%d\r\n' % mode)
    sw, sh = scaled(mode, zoom)
    ox, oy = (sw - 800) // 2, (sh - 600) // 2
    with open(os.path.join(work, 'input.script'), 'w') as f:
        f.write('s1+2500 click %d %d\ns2+3000 dump\n' % (ox + 720, oy + 388))
    env = dict(os.environ, RA2_GAME_EXE=a.game_exe, RA2_NATIVE_MOVIE_SKIP='1', RA2_NATIVE_IGNORE_FOCUS='1',
               RA2_NATIVE_DIALOG_LOG='1', RA2_NATIVE_WINDOW_DUMP=os.path.join(work, 'win'),
               RA2_NATIVE_WINDOW_DUMP_MS='100000000', HOME=os.path.join(work, 'home'),
               RA2_NATIVE_WINDOW_SIZE='%dx%d' % window,
               RA2_NATIVE_ENHANCEMENTS='zoomgestures=%s%s' % ('on' if zoom else 'off', enh))
    env.pop('RA2_NATIVE_WIDESCREEN', None)
    env.update(extra)
    cmd = [a.binary, '--data-dir', a.data_dir, '--run-to=never', '--run-seconds=%d' % a.seconds,
           '--write-dir=' + os.path.join(work, 'write'), '--game-args=-noaudio',
           '--input-script=' + os.path.join(work, 'input.script')]
    with open(os.path.join(work, 'run.log'), 'w') as log:
        game_process.run(cmd, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=a.seconds + 90)
    text = open(os.path.join(work, 'run.log'), errors='replace').read()
    dumps = [os.path.join(work, 'win.%s.bmp' % n) for n in re.findall(r'^host: window dump (\d+)$', text, re.M)]
    return text, dumps[-1] if dumps else None


def lit_bounds(path):
    w, h, px = read_bmp(path)
    xs, ys = [], []
    for y in range(h):
        for x in range(w):
            if max(px(x, y)) > TOLERANCE:
                xs.append(x)
                ys.append(y)
    return (min(xs), min(ys), max(xs), max(ys)) if xs else None


def tiles_differ(a_path, b_path, box):
    wa, ha, pa = read_bmp(a_path)
    wb, hb, pb = read_bmp(b_path)
    if (wa, ha) != (wb, hb):
        return 1.0
    x0, y0, x1, y1 = box
    k = (x1 - x0 + 1) / 800.0
    skip = [(x0 + x * k, y0 + y * k, x0 + (x + w) * k, y0 + (y + h) * k) for x, y, w, h in ALLOWED]
    differ = total = 0
    for ty in range(0, ha - 7, 8):
        for tx in range(0, wa - 7, 8):
            if any(sx0 <= tx + 4 <= sx1 and sy0 <= ty + 4 <= sy1 for sx0, sy0, sx1, sy1 in skip):
                continue
            total += 1
            bad = False
            for y in range(ty, ty + 8, 2):
                for x in range(tx, tx + 8, 2):
                    if max(abs(c - d) for c, d in zip(pa(x, y), pb(x, y))) > TOLERANCE:
                        bad = True
                        break
                if bad:
                    break
            differ += bad
    return differ / max(1, total)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--binary', required=True)
    ap.add_argument('--data-dir', default='')
    ap.add_argument('--game-exe', default='')
    ap.add_argument('--work', required=True)
    ap.add_argument('--seconds', type=int, default=20)
    a = ap.parse_args()
    if not a.data_dir or not a.game_exe or not os.path.exists(a.game_exe):
        print('skipped: no installed game (--data-dir/--game-exe)')
        return 77
    failures = []
    for name, mode, window, enh, extra in RUNS:
        results = {}
        for zoom in (False, True):
            text, dump = run(a, name, mode, window, enh, extra, zoom)
            label = '%s %s' % (name, 'zoom' if zoom else 'off')
            stop = [l for l in text.splitlines() if 'stopped:' in l]
            if not stop or 'time limit' not in stop[-1]:
                failures.append('%s: the run stopped early: %s' % (label, stop[-1] if stop else 'no stop line'))
            if re.search(r'unrecovered|trap|signal \d+|crash:', text, re.I):
                failures.append('%s: a trap or fault in the log' % label)
            if zoom and 'zoom: render scale 2' not in text:
                failures.append('%s: no render scale 2 in the log' % label)
            if not dump:
                failures.append('%s: no window dump' % label)
                continue
            results[zoom] = (dump, lit_bounds(dump))
        if len(results) < 2:
            continue
        (off_dump, off_box), (zoom_dump, zoom_box) = results[False], results[True]
        print('%s: Options lit at %s with the row off, %s with it on' % (name, off_box, zoom_box))
        if not off_box or not zoom_box:
            failures.append('%s: the Options page is black' % name)
            continue
        if any(abs(p - q) > EDGE for p, q in zip(off_box, zoom_box)):
            failures.append('%s: the Options page at %s with the zoom row on, %s with it off' % (name, zoom_box, off_box))
        ww, wh = window
        if enh.endswith('fit'):
            k = min(ww / 800.0, wh / 600.0)
        else:
            # The picture's scale: the window over the mode's (the nominal screen fits the window).
            k = min(ww / float(mode[0]), wh / float(mode[1]))
        # A window dump is the window's device pixels, the window size is in points: on a 2x desktop (a Retina Mac,
        # a Linux desktop at 200%) a 1280x720 window dumps 2560x1440. Take the rectangle into the dump's pixels.
        dw, dh, _ = read_bmp(zoom_dump)
        d = dw / float(ww)
        ww, wh, k = dw, dh, k * d
        want = ((ww - 800 * k) / 2, (wh - 600 * k) / 2, (ww + 800 * k) / 2 - 1, (wh + 600 * k) / 2 - 1)
        if any(abs(p - q) > EDGE + 1 for p, q in zip(zoom_box, want)):
            failures.append('%s: the Options page at %s, the menu\'s rectangle is %s' % (name, zoom_box,
                            tuple(int(round(v)) for v in want)))
        frac = tiles_differ(zoom_dump, off_dump, zoom_box)
        if frac > SLACK:
            failures.append('%s: %.1f%% of tiles differ between the row on and off' % (name, 100 * frac))
    if failures:
        for f in failures:
            print('FAIL: ' + f)
        return 1
    print('menu-zoom: OK: %d layouts, the Options page the same with the zoom row on and off' % len(RUNS))
    return 0


if __name__ == '__main__':
    sys.exit(main())
