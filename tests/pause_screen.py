#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ctest ra2-native-pause-screen and yr-native-pause-screen (lane P100, user report 2026-12-03 from the Mac): the
in-game menu (the pause screen) and the loading screen at screens their art was not drawn for.

The report: at a widescreen mode the in-game menu drew its backdrop (BKGDLG.SHP, 856x736) at the screen's top left at
its own size and the sidebar column at the right edge, a large black gap between them and below, the command bar's
left piece stopping under the backdrop and its right end alone by the column; and the loading screen (the 800x600
LoadProgressManager picture) stayed small in the middle while the menus were scaled ("the scale setting": Menu fill's
Scale to fit). Now the in-play dialogs are laid out at the largest of 1024x768, 800x600 and 640x480 the screen holds,
at its top left (ra2/glue/zoom_native.inc RB_Dialog_Screen, yr/glue/yr_map_zoom.cpp Yr_Dialog_Screen), and the host
shows that box centred as the menus' panel (platform/sdl/host.cpp update_layout: at the picture's scale, or as large as
the window holds with Scale to fit); the loading screen is shown as the menus are (host.cpp menu_like).

Runs (each a fresh write folder; RA2_NATIVE_WIDESCREEN=0, the mode from the INI, which has no AllowHiResModes):
  wide   1366x768: a skirmish, Escape. The log has the box ("in-play dialogs in a box 1024x768 of 1366x768"); in the
         window picture the box is centred, its backdrop lit (no black tiles where the art is), its column and its
         command bar lit across the box, and everything outside the box black.
  fit    1920x1080 with Menu fill's Scale to fit and Game interface size 2x (Red Alert 2 only): the loading screen is
         laid out at the scale of 800x600 and its picture fills the window's height; the in-game menu's box fills the
         window's height too.
  4x3    1024x768: no box (the original's own layout), the menu's backdrop fills the picture's left part.
Yuri's Revenge (--game yr) runs wide and 4x3 (its loading screen is drawn in its 800x600 shell mode, which fills).
Skipped (77) without the installed game.

  pause_screen.py --game ra2|yr --binary <ra2-native|yr-native> --data-dir <game folder> [--game-exe <game.exe>] --work <dir>
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game_process  # noqa: E402

DARK = 24          # a pixel darker than this (each channel) is black (the loading screen's rows)
# A tile is lit when a pixel of it is above BLACK: a gap where no art is drawn is the cleared surface, 0,0,0. Lane P104:
# the backdrops' darkest navy is RGB565 blue step 2 or 3 (16 or 24 in the window picture), so the earlier test against
# DARK called Yuri's Revenge's whole lower rays black (89.3% lit at 1024x768 as at 1366x768, at lane P100's own build
# as at 0.1.4); Red Alert 2's backdrop was 93.6% for the same reason. Above one RGB565 step both are 99.9% lit.
BLACK = 8
TILE = 16          # tiles of the window picture, in device pixels
# The least share of lit tiles of each part (the backdrop at the original's own 1024x768: 99.9% in both games).
WANT = {'backdrop': 0.98, 'column frame': 0.97, 'command bar': 0.97}


def read_bmp(path):
    b = open(path, 'rb').read()
    off = struct.unpack_from('<I', b, 10)[0]
    w, h = struct.unpack_from('<ii', b, 18)
    bpp = struct.unpack_from('<H', b, 28)[0] // 8
    rows = abs(h)
    stride = ((w * bpp + 3) // 4) * 4

    def px(x, y):
        line = (rows - 1 - y) if h > 0 else y
        i = off + line * stride + x * bpp
        return b[i], b[i + 1], b[i + 2]
    return w, rows, px


def lit(px, x0, y0, x1, y1):
    """Whether any sampled pixel of the rectangle is lighter than black."""
    for y in range(int(y0), int(y1), 3):
        for x in range(int(x0), int(x1), 3):
            if max(px(x, y)) > BLACK:
                return True
    return False


def lit_share(px, x0, y0, x1, y1):
    """The share of TILE tiles of the rectangle that have a lit pixel (and their count)."""
    n = good = 0
    for ty in range(int(y0), int(y1) - TILE + 1, TILE):
        for tx in range(int(x0), int(x1) - TILE + 1, TILE):
            n += 1
            good += lit(px, tx, ty, tx + TILE, ty + TILE)
    return (good / n if n else 0.0), n


def lit_rows(path):
    """The first and last row (device pixels) with a lit pixel, and the picture's height."""
    w, h, px = read_bmp(path)
    rows = [y for y in range(0, h, 2) if any(max(px(x, y)) > DARK for x in range(0, w, 6))]
    return (rows[0], rows[-1], h) if rows else (0, 0, h)


def skirmish_script(game, w, h):
    # Red Alert 2's menus are centred on its screen; Yuri's Revenge's run in their own 800x600 mode.
    ox, oy = ((w - 800) // 2, (h - 600) // 2) if game == 'ra2' else (0, 0)
    s = 's1+2500 click %d %d\ns2+1500 click %d %d\ns3+2500 click %d %d\n' % (ox + 720, oy + 220, ox + 720, oy + 304,
                                                                           ox + 720, oy + 262)
    # Escape at the game's 120th frame (both games count their loop frames for the script), whatever the loading took.
    s += '120 key Escape\ns4+2500 dump\n'
    return s


def run(a, name, w, h, enh, period, seconds=90):
    work = os.path.join(a.work, name)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.join(work, 'write'))
    os.makedirs(os.path.join(work, 'home'))
    ini = 'RA2MD.INI' if a.game == 'yr' else 'RA2.INI'
    with open(os.path.join(work, 'write', ini), 'w') as f:
        f.write('[Video]\r\nScreenWidth=%d\r\nScreenHeight=%d\r\n' % (w, h))
    with open(os.path.join(work, 'input.script'), 'w') as f:
        f.write(skirmish_script(a.game, w, h))
    env = dict(os.environ, RA2_NATIVE_MOVIE_SKIP='1', RA2_NATIVE_IGNORE_FOCUS='1', RA2_NATIVE_DIALOG_LOG='1',
               RA2_NATIVE_WINDOW_DUMP=os.path.join(work, 'win'), RA2_NATIVE_WINDOW_DUMP_MS=str(period),
               RA2_NATIVE_WINDOW_DUMP_LOG='1', RA2_NATIVE_WIDESCREEN='0', HOME=os.path.join(work, 'home'))
    for k in ('RA2_NATIVE_ENHANCEMENTS', 'RA2_NATIVE_WINDOW_SIZE', 'RA2_GAME_EXE'):
        env.pop(k, None)
    if a.game_exe:
        env['RA2_GAME_EXE'] = a.game_exe
    if enh:
        env['RA2_NATIVE_ENHANCEMENTS'] = enh
    cmd = [a.binary, '--data-dir', a.data_dir, '--run-to=never', '--run-seconds=%d' % seconds,
           '--write-dir=' + os.path.join(work, 'write'), '--game-args=-noaudio',
           '--input-script=' + os.path.join(work, 'input.script')]
    with open(os.path.join(work, 'run.log'), 'w') as log:
        game_process.run(cmd, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=seconds + 90)
    return work, open(os.path.join(work, 'run.log'), errors='replace').read()


def dumps_between(work, text, start, end):
    """The window dumps written after the first log line matching start and before the first matching end."""
    m = re.search(start, text, re.M)
    if not m:
        return []
    e = re.search(end, text[m.end():], re.M)
    part = text[m.end():m.end() + e.start()] if e else text[m.end():]
    return [os.path.join(work, 'win.%s.bmp' % n) for n in re.findall(r'^host: window dump (\d+)$', part, re.M)]


def last_dump(work, text):
    n = re.findall(r'^host: window dump (\d+)$', text, re.M)
    return os.path.join(work, 'win.%s.bmp' % n[-1]) if n else None


BOX = re.compile(r'^host: layout: in-play dialogs in a box (\d+)x(\d+) of (\d+)x(\d+): ([\d.-]+),([\d.-]+) ([\d.]+)x([\d.]+) '
                 r'in ([\d.]+)x([\d.]+)$', re.M)


def check_box(name, work, text, want_box, failures, fill_height=False):
    m = BOX.findall(text)
    if not m:
        failures.append('%s: no in-play dialog box laid out (want %s)' % (name, want_box))
        return
    bw, bh, sw, sh, bx, by, bww, bwh, uw, uh = [float(v) for v in m[-1]]
    print('%s: box %dx%d of %dx%d at %.0f,%.0f %.0fx%.0f in %.0fx%.0f' % (name, bw, bh, sw, sh, bx, by, bww, bwh, uw, uh))
    if '%dx%d' % (bw, bh) != want_box:
        failures.append('%s: box %dx%d, want %s' % (name, bw, bh, want_box))
    if abs((uw - bww) / 2 - bx) > 1.5 or abs((uh - bwh) / 2 - by) > 1.5:
        failures.append('%s: the box is not centred in the window' % name)
    if fill_height and abs(bwh - uh) > 1.5:
        failures.append('%s: the box (%.0f high) does not fill the window (%.0f) with Scale to fit' % (name, bwh, uh))
    path = last_dump(work, text)
    if not path or not os.path.exists(path):
        failures.append('%s: no window picture of the in-game menu' % name)
        return
    w, h, px = read_bmp(path)
    d = w / uw                                   # device pixels per window point
    k = bww * d / bw                             # device pixels per game pixel in the box
    X0, Y0 = bx * d, by * d

    def box_rect(x, y, rw, rh):
        return X0 + x * k, Y0 + y * k, X0 + (x + rw) * k, Y0 + (y + rh) * k
    # The art's parts at their places in the box (game pixels: the 1024x768 layout; scaled for a smaller box).
    # The backdrop (left of the 168-pixel column, above the 32-row command bar), the column's right frame (its
    # middle is the empty button list, black in the original too) and the command bar's left piece.
    parts = {'backdrop': box_rect(8, 8, bw - 168 - 16, bh - 32 - 16),
             'column frame': box_rect(bw - 20, 8, 18, bh - 16),
             'command bar': box_rect(8, bh - 26, bw - 168 - 64, 20)}
    for part, r in parts.items():
        share, n = lit_share(px, *r)
        print('%s: %s lit in %.1f%% of %d tiles' % (name, part, share * 100, n))
        if share < WANT[part]:
            failures.append('%s: the %s is black in %.1f%% of its tiles (a gap where the art should be)' % (name, part, (1 - share) * 100))
    # Outside the box: black (no frame pieces, no game frame).
    outside = []
    if X0 > TILE:
        outside.append((0, 0, X0 - 2, h))
        outside.append((X0 + bw * k + 2, 0, w, h))
    if Y0 > TILE:
        outside.append((0, 0, w, Y0 - 2))
        outside.append((0, Y0 + bh * k + 2, w, h))
    for r in outside:
        share, n = lit_share(px, *r)
        if n and share > 0.0:
            failures.append('%s: art outside the box (%.1f%% of %d tiles of %s lit)' % (name, share * 100, n, r))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--game', choices=['ra2', 'yr'], default='ra2')
    ap.add_argument('--binary', required=True)
    ap.add_argument('--data-dir', default='')
    ap.add_argument('--game-exe', default='')
    ap.add_argument('--work', required=True)
    a = ap.parse_args()
    need = os.path.join(a.data_dir, 'gamemd.exe') if a.game == 'yr' else a.game_exe
    if not a.data_dir or not need or not os.path.exists(need):
        print('skipped: no installed game')
        return 77
    os.makedirs(a.work, exist_ok=True)
    failures = []

    # wide: 1366x768, Menu fill off.
    work, text = run(a, 'wide', 1366, 768, '', 100000000)
    check_box('wide', work, text, '1024x768', failures)

    # 4x3: the original's own screen: no box.
    work, text = run(a, '4x3', 1024, 768, '', 100000000)
    if BOX.search(text) or 'in a box' in text:
        failures.append('4x3: a box at 1024x768')
    path = last_dump(work, text)
    if path and os.path.exists(path):
        w, h, px = read_bmp(path)
        share, n = lit_share(px, 8 * w / 1024, 8 * h / 768, 848 * w / 1024, 728 * h / 768)
        print('4x3: backdrop lit in %.1f%% of %d tiles' % (share * 100, n))
        if share < WANT['backdrop']:
            failures.append('4x3: the backdrop is black in %.1f%% of its tiles' % ((1 - share) * 100))
    else:
        failures.append('4x3: no window picture of the in-game menu')

    if a.game == 'ra2':
        # fit: 1920x1080, Scale to fit, interface 2x: the loading screen and the menu's box fill the window's height.
        work, text = run(a, 'fit', 1920, 1080, 'menufill=fit,uisize=2', 1000)
        if not re.search(r'^host: layout: loading screen 1920x1080 at the scale of 800x600', text, re.M):
            failures.append('fit: the loading screen was not laid out at the scale of 800x600')
        loading = dumps_between(work, text, r'^host: layout: loading screen ', r'^run-to: reached frame ')
        best = None
        for p in loading:
            if os.path.exists(p):
                top, bottom, h = lit_rows(p)
                share = (bottom - top) / float(h)
                best = share if best is None or share > best else best
        print('fit: %d loading screen pictures, the tallest lit %.1f%% of the window' % (len(loading), (best or 0) * 100))
        if best is None:
            failures.append('fit: no window picture of the loading screen')
        elif best < 0.9:
            failures.append('fit: the loading screen fills %.1f%% of the window\'s height (want it scaled to fit)' % (best * 100))
        check_box('fit', work, text, '1024x768', failures, fill_height=True)
        # The periodic pictures are large: keep only those checked.
        keep = set(loading) | {last_dump(work, text)}
        for f in os.listdir(work):
            p = os.path.join(work, f)
            if f.startswith('win.') and p not in keep:
                os.remove(p)

    for f in failures:
        print('FAIL: ' + f)
    print('pause-screen (%s): %s' % (a.game, 'failed' if failures else 'passed'))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
