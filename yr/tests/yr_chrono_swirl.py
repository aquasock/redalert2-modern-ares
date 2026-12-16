#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ctest yr-native-chrono-swirl (lane P96; built with -DRA2_NATIVE_YR=ON): the chrono screen effect with Map zoom,
Zoom gestures and Game interface size. The user's Duo report (2026-12-03): after the first objective of Allied 1 (its
time machine: the trigger action "set chrono screen effect", TAction_SET_CHRONO_SCREEN_EFFECT 0x006E2F90) "the swirl
appeared in the bottom right". FUN_0053BBA0 swirls the compositing surface (the map column above the command bar)
about its centre; with the zoom or the render scale that surface is larger than the part the host shows, so the
centre lay at the shown part's bottom right. glue/yr_map_zoom.cpp Yr_Chrono_Swirl_Area (yr/fixups.json rows in
ion.cpp) lays it out over the view about the shown part's centre at the zoom; unzoomed it is the original's.

Through the real menus (Single Player, Skirmish, Start Game; the setup of yr-native-combat) the harness's `timewarp
100` (glue/yr_harness.cpp: FUN_0053B460, the trigger action's call) starts the effect at frame 200; the input script
dumps the window each frame from 196. Runs: the defaults (1x, the original's arithmetic); Zoom gestures on (render
scale 2: the iPhone's default); Map zoom 2x; Zoom gestures with Game interface size 1.5x and a pinch to 1.3x (the
shown part off the view's corner). In every run the window's map area is 632x568 at its top left.

The check: the swirl's frames are predicted from the frame before the effect with the original's formula (rotation
by A * (5 (1 - r^2 / R^2))^2, A = 0.002 n (n + 1) / 2 at step n, whitened by n / 100) about a centre in window
points, the step fitted; the mean error about the map area's centre (316,284), radius to its corner, must be small
(under 20 grey levels) and under 0.6 of the error about the bottom right corner (632,568), where the swirl was centred
before the fix. No trap or fault. Skipped (77) without the installed game (gamemd.exe in --data-dir).

  yr_chrono_swirl.py --binary <yr-native> --data-dir <game folder> --work <dir>
"""
import argparse
import math
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tests'))
import game_process  # noqa: E402  (tests: the game's process group, lane C19)

MENUS = """\
s1+1000 click 720 220
s2+1000 click 720 304
s3+2000 click 720 262
"""
SETTINGS = ('[Intro]\nPlay=no\n\n[Skirmish]\nGameMode=1\nScenIndex=0\nGameSpeed=1\nCredits=10000\nUnitCount=10\n'
            'ShortGame=yes\nSuperWeaponsAllowed=yes\nBuildOffAlly=yes\nMCVRepacks=yes\nCratesAppear=yes\n'
            + ''.join('Slot%02d=%d,-2,-2\n' % (i, 6 if i == 1 else 1) for i in range(1, 8)))
BAD = re.compile(r'unrecovered|SIG(SEGV|BUS|ILL|ABRT|FPE)|crash:', re.I)
START, FIRST_DUMP, LAST_DUMP, TOTAL = 200, 196, 212, 100
RUNS = [
    ('defaults', '', ''),
    ('gestures', 'zoomgestures=on', ''),
    ('mapzoom2', 'mapzoom=2', ''),
    ('interface', 'zoomgestures=on,uisize=1.5', '150 zoom 1.3 200 150\n'),
]
MAP = (0, 0, 632, 568)   # the window's map area (points = dump pixels here)
FIXED = (316.0, 284.0)   # its centre: the original's swirl centre at 1x
BUG = (632.0, 568.0)     # the compositing surface's centre with the zoom or render scale 2 before the fix


def gray(path):
    """Rows of grey levels ((b + 2g + r) / 4) of an uncompressed 24/32-bit BMP (SDL_SaveBMP), top row first."""
    d = open(path, 'rb').read()
    off, w, h, bpp = (int.from_bytes(d[10:14], 'little'), int.from_bytes(d[18:22], 'little', signed=True),
                      int.from_bytes(d[22:26], 'little', signed=True), int.from_bytes(d[28:30], 'little'))
    s, flip, h = bpp // 8, h > 0, abs(h)
    st = (w * s + 3) & ~3
    rows = []
    for y in range(h):
        b = off + ((h - 1 - y) if flip else y) * st
        rows.append([(d[b + x * s] + 2 * d[b + x * s + 1] + d[b + x * s + 2]) >> 2 for x in range(w)])
    return rows


def swirl_error(before, during, centre, steps=range(1, 16), every=3):
    """The least mean error (and its step) of `during` against `before` swirled about centre with the radius to the
    map area's far corner from it, as FUN_0053C0A0 swirls (sources outside the map area are not compared)."""
    x0, y0, x1, y1 = MAP
    cx, cy = centre
    r2 = cx * cx + cy * cy
    best = None
    for n in steps:
        A, alpha = 0.002 * n * (n + 1) / 2, n * 255 // TOTAL
        err = count = 0
        for y in range(y0, y1, every):
            vy = y - cy
            for x in range(x0, x1, every):
                vx = x - cx
                f = (1 - (vx * vx + vy * vy) / r2) * 5
                c, s = math.cos(A * f * f), math.sin(A * f * f)
                sx, sy = int(round(c * vx + s * vy + cx)), int(round(c * vy - s * vx + cy))
                if not (x0 <= sx < x1 and y0 <= sy < y1):
                    continue
                p = before[sy][sx]
                err += abs(p + ((255 - p) * alpha >> 8) - during[y][x])
                count += 1
        if count and (best is None or err / count < best[0]):
            best = (err / count, n)
    return best


def start(a, name, enhancements, extra):
    work = os.path.join(a.work, name)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.join(work, 'w'))
    os.makedirs(os.path.join(work, 'shots'))
    with open(os.path.join(work, 'w', 'RA2MD.INI'), 'w') as f:
        f.write(SETTINGS)
    script = os.path.join(work, 'swirl.script')
    with open(script, 'w') as f:
        f.write(MENUS + extra + ''.join('%d dump\n' % n for n in range(FIRST_DUMP, LAST_DUMP + 1)))
    env = dict(os.environ, RA2_NATIVE_MOVIE_SKIP='1', RA2_NATIVE_IGNORE_FOCUS='1', RA2_NATIVE_MSG_LOG='0',
               RA2_NATIVE_SETTINGS=os.path.join(work, 'settings'), RA2_NATIVE_WINDOW_DUMP=os.path.join(work, 'shots', 'w'),
               RA2_NATIVE_WINDOW_DUMP_MS='1000000', RA2_NATIVE_WINDOW_DUMP_LOG='1', RA2_NATIVE_ORDERS='%d timewarp %d' % (START, TOTAL))
    env.pop('RA2_NATIVE_FORCE_END', None)
    env.pop('RA2_NATIVE_ENHANCEMENTS', None)
    if enhancements:
        env['RA2_NATIVE_ENHANCEMENTS'] = enhancements
    cmd = [a.binary, '--data-dir', a.data_dir, '--run-to=never', '--run-seconds=%d' % a.seconds,
           '--write-dir=' + os.path.join(work, 'w'), '--input-script=' + script, '--game-args=-noaudio -CD.']
    log = open(os.path.join(work, 'run.log'), 'w')
    return work, log, subprocess.Popen(cmd, env=game_process.game_env(env), stdout=log, stderr=subprocess.STDOUT,
                                       start_new_session=True)


def check(work, name, failures):
    text = open(os.path.join(work, 'run.log'), errors='replace').read()
    bad = sorted(set(l for l in text.splitlines() if BAD.search(l)))
    if bad:
        failures.append('%s: traps or faults: %s' % (name, '; '.join(bad[:3])))
    if not re.search(r'^harness-timewarp %d' % TOTAL, text, re.M):
        failures.append('%s: the time warp was not started (harness-timewarp)' % name)
        return None
    # The input script's dumps follow the window's first picture (dump 0): frame f is dump f - FIRST_DUMP + 1.
    def dump(frame):
        path = os.path.join(work, 'shots', 'w.%d.bmp' % (frame - FIRST_DUMP + 1))
        return gray(path) if os.path.exists(path) else None
    before = dump(START - 1)
    if before is None:
        failures.append('%s: no window dump before the effect' % name)
        return None
    fixed = bug = None
    for frame in range(START + 5, START + 10):
        during = dump(frame)
        if during is None:
            continue
        f, b = swirl_error(before, during, FIXED), swirl_error(before, during, BUG)
        if f and (fixed is None or f[0] < fixed[0]):
            fixed = f
        if b and (bug is None or b[0] < bug[0]):
            bug = b
    if fixed is None or bug is None:
        failures.append('%s: no window dumps during the effect' % name)
        return None
    if fixed[0] >= 20 or fixed[0] >= 0.6 * bug[0]:
        failures.append('%s: the swirl is not about the map area\'s centre: error %.1f there (step %d), %.1f about the bottom '
                        'right corner (step %d)' % (name, fixed[0], fixed[1], bug[0], bug[1]))
    swirl = re.search(r'^zoom: chrono swirl about (.*)$', text, re.M)
    return '%s %.1f/%.1f%s' % (name, fixed[0], bug[0], ' (%s)' % swirl.group(1).split(' over')[0] if swirl else '')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--binary', required=True)
    ap.add_argument('--data-dir', default='')
    ap.add_argument('--work', required=True)
    ap.add_argument('--seconds', type=int, default=30)
    a = ap.parse_args()
    if not a.data_dir or not os.path.exists(os.path.join(a.data_dir, 'gamemd.exe')):
        print('skipped: no Yuri\'s Revenge install (gamemd.exe) in --data-dir')
        return 77
    shutil.rmtree(a.work, ignore_errors=True)
    os.makedirs(a.work)
    started = [(name,) + start(a, name, enh, extra) for name, enh, extra in RUNS]
    for name, work, log, proc in started:
        try:
            proc.wait(timeout=a.seconds + 120)
        except subprocess.TimeoutExpired:
            pass
        game_process.end_group(proc.pid)   # the game's group (a child holding the log open) ended whatever happened
        proc.wait()
        log.close()
    failures, report = [], []
    for name, work, log, proc in started:
        line = check(work, name, failures)
        if line:
            report.append(line)
    for f in failures:
        print('FAIL: ' + f)
    print('%s: chrono swirl, error about the map centre / the bottom right corner: %s (%s)' % (
        'FAIL' if failures else 'OK', '; '.join(report), a.work))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
