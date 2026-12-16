#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ctest ra2-native-resolution (lane P99, user report 2026-12-03 from the Mac): Set Game Resolution in the shell's
Options, the picture after the change and the modes listed.

The report: after picking 1280 x 1024 x 16 the Options screen drew over the old mode's layout (the column art and the
monitor at their old places, the backdrop's art elsewhere), and only 4:3 modes were listed. The cause was the Mac
app's widescreen (host.cpp ra2_host_widescreen_target, lane Y8): during the mode's trial (Test_Display_Mode_Dialog's
"keep this mode?") the shell's idle step widened the 4:3 trial mode to the window's aspect, and the Options dialog's own
steps after the trial then laid the interface out again for the trial's mode on a screen of another size. Now no
widescreen change is made while a trial's dialog is on top (ra2/glue/ownrdraw_native.inc), and a widescreen host lists
the modes at its window's aspect (host.cpp update_widescreen_modes) in place of the port's fixed ones, so a picked mode
is kept; the fixed list (Windows, iOS, the Mac with widescreen off) has the usual 16:9 and 16:10 modes too. The
original shows modes wider than 1024 or taller than 768 only with RA2.INI's AllowHiResModes; the port sets it for the
session on every platform (lane P100, codex1's Windows check of 0.1.1: Options listed only the three 4:3 modes there),
so the fixed run's INI has no AllowHiResModes and its 1280 x 720 row is reached only through that.

Runs (each a fresh write folder; the clicks timed from each dialog's settling, "sN+ms"):
  wide      RA2_NATIVE_WIDESCREEN=1, window 1440x900, RA2.INI 800x600 (widened to 960x600 at the main menu):
            Options, the list (must be the host's modes at 16:10: 960x600, 1152x720, 1440x900, no 1280x1024), its
            1440 x 900 row, Ok to the prompt and to the trial; the picture must match wide-ref and its margins outside
            the centred 800x600 menu be black; one widescreen change only (the main menu's), no second after the pick.
  wide-ref  the same window started at 1440x900: Options.
  fixed     RA2_NATIVE_WIDESCREEN=0 (Windows' fixed modes), RA2.INI 800x600 without AllowHiResModes: Options, the list
            (must hold 1280x720, 1366x768, 1920x1080), 1280 x 720 (small to large), Ok, Ok, the picture against
            fixed-ref-1280x720; then 800 x 600 (large to small), Ok, Ok, the picture against fixed-ref-800x600.
  fixed-ref-1280x720, fixed-ref-800x600: started at those modes: Options.

Pictures compare in 8x8 tiles (a channel more than TOLERANCE apart); the column monitor's movie, the column buttons'
lights, the status line (the hover text) and the cursor are left out; at most SLACK of the rest may differ.
Skipped (77) without the installed game.

  resolution_change.py --binary <ra2-native> --data-dir <game folder> --game-exe <game.exe> --work <dir>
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

TOLERANCE = 40
SLACK = 0.03
# Left out of the comparison, in the 800x600 menu's own pixels (placed in each picture by the menu's centring).
ALLOWED = [
    (650, 30, 150, 115),    # the column's monitor: a looping movie
    (630, 190, 170, 410),   # the column buttons' lights pulse on a wall clock
    (0, 570, 640, 30),      # the status line: the text under the pointer
]
CURSOR = 48                 # around the last click: the game's cursor


def menu_origin(w, h):
    return (w - 800) // 2, (h - 600) // 2


def options_clicks(w, h):
    ox, oy = menu_origin(w, h)
    return ox, oy, 's1+2500 click %d %d\n' % (ox + 720, oy + 388)


def pick_clicks(dialog, w, h, row, new_w, new_h):
    """Open the resolution box in the dialog shown as number `dialog`, take its `row`, Ok to the prompt (the next
    dialog) and to the trial (the one after, at the new mode)."""
    ox, oy = menu_origin(w, h)
    nx, ny = menu_origin(new_w, new_h)
    return ('s%d+2000 click %d %d\n' % (dialog, ox + 513, oy + 145) +
            's%d+3500 click %d %d\n' % (dialog, ox + 420, oy + 170 + 23 * row) +
            's%d+2000 click %d %d\n' % (dialog + 1, ox + 547, oy + 401) +
            's%d+2500 click %d %d\n' % (dialog + 2, nx + 547, ny + 401)), (nx + 547, ny + 401)


def run(a, name, ini, script, env_extra, seconds):
    work = os.path.join(a.work, name)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.join(work, 'write'))
    os.makedirs(os.path.join(work, 'home'))
    with open(os.path.join(work, 'write', 'RA2.INI'), 'w') as f:
        f.write('[Video]\r\n' + ''.join('%s=%s\r\n' % kv for kv in ini))
    with open(os.path.join(work, 'input.script'), 'w') as f:
        f.write(script)
    env = dict(os.environ, RA2_GAME_EXE=a.game_exe, RA2_NATIVE_MOVIE_SKIP='1', RA2_NATIVE_IGNORE_FOCUS='1',
               RA2_NATIVE_DIALOG_LOG='1', RA2_NATIVE_WINDOW_DUMP=os.path.join(work, 'win'),
               RA2_NATIVE_WINDOW_DUMP_MS='100000000', HOME=os.path.join(work, 'home'))
    for k in ('RA2_NATIVE_ENHANCEMENTS', 'RA2_NATIVE_WIDESCREEN', 'RA2_NATIVE_WINDOW_SIZE'):
        env.pop(k, None)
    env.update(env_extra)
    cmd = [a.binary, '--data-dir', a.data_dir, '--run-to=never', '--run-seconds=%d' % seconds,
           '--write-dir=' + os.path.join(work, 'write'), '--game-args=-noaudio',
           '--input-script=' + os.path.join(work, 'input.script')]
    with open(os.path.join(work, 'run.log'), 'w') as log:
        game_process.run(cmd, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=seconds + 90)
    text = open(os.path.join(work, 'run.log'), errors='replace').read()
    dumps = [os.path.join(work, 'win.%s.bmp' % n) for n in re.findall(r'^host: window dump (\d+)$', text, re.M)]
    return text, dumps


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


def menu_box(w, h, game):
    """The centred 800x600 menu in a window picture w x h showing a game screen `game` (default: the same size)."""
    gw, gh = game or (w, h)
    k = w / gw
    ox, oy = menu_origin(gw, gh)
    return ox * k, oy * k, k


def allowed_rects(w, h, cursor, game):
    ox, oy, k = menu_box(w, h, game)
    rects = [(ox + x * k, oy + y * k, ox + (x + rw) * k, oy + (y + rh) * k) for x, y, rw, rh in ALLOWED]
    if cursor:
        rects.append((cursor[0] - CURSOR, cursor[1] - CURSOR, cursor[0] + CURSOR, cursor[1] + CURSOR))
    return rects


def density(path, width):
    """Device pixels per window point in a scripted dump: the dump's width over the window's width in the last layout
    line its run logged before it ("host: layout: ... in <w>x<h>", the window in points); 1 when none is found.
    Lane L12: a window dump is the window's device pixels (host.cpp present_now, SDL_RenderReadPixels), so on a 2x
    Linux desktop a 1440x900 window gives 2880x1800 pictures, and the game screen and the cursor below (in points)
    are scaled by it. A run at one device pixel a point (where this check was written) gives 1 and is unchanged."""
    n = re.match(r'^win\.(\d+)\.bmp$', os.path.basename(path))
    log = os.path.join(os.path.dirname(path), 'run.log')
    if not n or not os.path.exists(log):
        return 1
    points = None
    for line in open(log, errors='replace'):
        m = re.match(r'^host: layout: .* in (\d+)x(\d+)$', line)
        if m:
            points = int(m.group(1))
        elif line.strip() == 'host: window dump %s' % n.group(1):
            break
    return width / points if points else 1


def compare(a_path, b_path, cursor, game=None):
    """(differing tiles, compared tiles, margin pixels lit) of picture a against b; sizes must agree."""
    wa, ha, pa = read_bmp(a_path)
    wb, hb, pb = read_bmp(b_path)
    if (wa, ha) != (wb, hb):
        return None, 'sizes differ (%dx%d against %dx%d)' % (wa, ha, wb, hb)
    d = density(a_path, wa)
    if d != 1:
        game = game or (wa / d, ha / d)
        cursor = cursor and (cursor[0] * d, cursor[1] * d)
    rects = allowed_rects(wa, ha, cursor, game)
    bad = total = 0
    for ty in range(0, ha, 8):
        for tx in range(0, wa, 8):
            if any(x0 <= tx < x1 and y0 <= ty < y1 for x0, y0, x1, y1 in rects):
                continue
            total += 1
            differs = False
            for y in range(ty, min(ha, ty + 8), 2):
                for x in range(tx, min(wa, tx + 8), 2):
                    ca, cb = pa(x, y), pb(x, y)
                    if max(abs(ca[i] - cb[i]) for i in range(3)) > TOLERANCE:
                        differs = True
                        break
                if differs:
                    break
            bad += differs
    # Outside the centred menu the shell draws nothing (Menu fill is off): lit pixels there are a layout's leftovers.
    ox, oy, k = menu_box(wa, ha, game)
    lit = 0
    for y in range(0, ha, 2):
        for x in range(0, wa, 2):
            if ox - 1 <= x < ox + 800 * k + 1 and oy - 1 <= y < oy + 600 * k + 1:
                continue
            if max(pa(x, y)) > 40:
                lit += 1
    return (bad, total, lit), None


def check_picture(failures, name, picture, reference, cursor, game=None):
    if not picture or not os.path.exists(picture):
        failures.append('%s: no picture' % name)
        return
    if not reference or not os.path.exists(reference):
        failures.append('%s: no reference picture' % name)
        return
    result, error = compare(picture, reference, cursor, game)
    if error:
        failures.append('%s: %s' % (name, error))
        return
    bad, total, lit = result
    print('%s: %d of %d tiles differ from the reference, %d margin pixels lit' % (name, bad, total, lit))
    if bad > SLACK * total:
        failures.append('%s: %d of %d tiles differ from a fresh start at the mode (leftovers)' % (name, bad, total))
    if lit > 50:
        failures.append('%s: %d lit pixels outside the centred menu (leftovers)' % (name, lit))


def modes_line(text):
    lines = re.findall(r'^ddraw: display modes.*$', text, re.M)
    return lines[-1] if lines else ''


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--binary', required=True)
    ap.add_argument('--data-dir', default='')
    ap.add_argument('--game-exe', default='')
    ap.add_argument('--work', required=True)
    a = ap.parse_args()
    if not a.data_dir or not a.game_exe or not os.path.exists(a.game_exe):
        print('skipped: no installed game (--data-dir/--game-exe)')
        return 77
    os.makedirs(a.work, exist_ok=True)
    failures = []
    wide_env = {'RA2_NATIVE_WIDESCREEN': '1', 'RA2_NATIVE_WINDOW_SIZE': '1440x900'}
    fixed_env = {'RA2_NATIVE_WIDESCREEN': '0'}

    # wide: 960x600 (the main menu's widescreen change), the list's fifth row 1440x900.
    ox, oy, script = options_clicks(960, 600)
    picks, ok_at = pick_clicks(2, 960, 600, 4, 1440, 900)
    script += picks + 's4+5000 dump\n'
    text, dumps = run(a, 'wide', [('ScreenWidth', 800), ('ScreenHeight', 600)], script, wide_env, 30)
    modes = modes_line(text)
    print('wide: %s' % modes)
    for want in ('960x600', '1152x720', '1440x900'):
        if (' ' + want) not in modes:
            failures.append('wide: %s not listed (%s)' % (want, modes))
    if ' 1280x1024' in modes or '(the host' not in modes:
        failures.append('wide: the fixed 4:3 modes listed in a 16:10 window (%s)' % modes)
    changes = re.findall(r'^host: widescreen: .*$', text, re.M)
    print('wide: widescreen changes: %s' % changes)
    if len(changes) != 1:
        failures.append('wide: %d widescreen changes (the main menu\'s only expected): %s' % (len(changes), changes))
    if 'surfaces created' not in text or '1440x900 16 bpp caps 0x200' not in text:
        failures.append('wide: no 1440x900 primary surface')
    ref_script = options_clicks(1440, 900)[2] + 's2+3000 dump\n'
    _, ref_dumps = run(a, 'wide-ref', [('ScreenWidth', 1440), ('ScreenHeight', 900)], ref_script, wide_env, 16)
    check_picture(failures, 'wide', dumps[-1] if dumps else None, ref_dumps[-1] if ref_dumps else None, ok_at)

    # wide-resize: the same pick, the window made 16:9 (1280x720 points) while the trial asks; no change until the
    # trial is answered, then the Options dialog's idle step widens 900 lines to 1600x900, every dialog laid out again.
    script = options_clicks(960, 600)[2] + picks.replace('s4+2500 click', 's4+1000 window 1280 720\ns4+2500 click')
    script += 's4+6000 dump\n'
    text, dumps = run(a, 'wide-resize', [('ScreenWidth', 800), ('ScreenHeight', 600)], script, wide_env, 30)
    changes = re.findall(r'^host: widescreen: .*$', text, re.M)
    print('wide-resize: widescreen changes: %s' % changes)
    if len(changes) != 2 or not changes[-1].endswith('900 lines: 1600x900'):
        failures.append('wide-resize: expected the main menu\'s change and 1600x900 after the trial: %s' % changes)
    _, ref_dumps = run(a, 'wide-resize-ref', [('ScreenWidth', 1600), ('ScreenHeight', 900)],
                       options_clicks(1600, 900)[2] + 's2+3000 dump\n', dict(wide_env, RA2_NATIVE_WINDOW_SIZE='1280x720'), 16)
    # The cursor where the trial's Ok was, in the window's 1280x720 points (1600x900 shown at 0.8).
    check_picture(failures, 'wide-resize', dumps[-1] if dumps else None, ref_dumps[-1] if ref_dumps else None,
                  (int(ok_at[0] * 0.8), int(ok_at[1] * 0.8)), (1600, 900))

    # fixed: 800x600 -> 1280x720 (row 3: 640x480, 800x600, 1024x768, 1280x720, ...) -> 800x600 (row 1).
    hires = []    # no AllowHiResModes in the INI: the port sets it for the session (lane P100)
    script = options_clicks(800, 600)[2]
    up, up_ok = pick_clicks(2, 800, 600, 3, 1280, 720)
    down, down_ok = pick_clicks(4, 1280, 720, 1, 800, 600)
    script += up + 's4+5000 dump\n' + down.replace('s4+2000', 's4+6000').replace('s4+3500', 's4+7500') + 's6+5000 dump\n'
    text, dumps = run(a, 'fixed', [('ScreenWidth', 800), ('ScreenHeight', 600)] + hires, script, fixed_env, 45)
    modes = modes_line(text)
    print('fixed: %s' % modes)
    for want in ('1280x720', '1366x768', '1920x1080', '1280x1024'):
        if (' ' + want) not in modes:
            failures.append('fixed: %s not listed (%s)' % (want, modes))
    if re.search(r'^host: widescreen: ', text, re.M):
        failures.append('fixed: a widescreen change with widescreen off')
    refs = {}
    for w, h in ((1280, 720), (800, 600)):
        _, rd = run(a, 'fixed-ref-%dx%d' % (w, h), [('ScreenWidth', w), ('ScreenHeight', h)] + hires,
                    options_clicks(w, h)[2] + 's2+3000 dump\n', fixed_env, 16)
        refs[(w, h)] = rd[-1] if rd else None
    scripted = dumps     # the scripted pictures only (the first, unscripted one is not logged)
    check_picture(failures, 'fixed 800x600 -> 1280x720', scripted[0] if len(scripted) > 0 else None, refs[(1280, 720)], up_ok)
    check_picture(failures, 'fixed 1280x720 -> 800x600', scripted[1] if len(scripted) > 1 else None, refs[(800, 600)], down_ok)

    for f in failures:
        print('FAIL: ' + f)
    print('%s (%s)' % ('FAIL' if failures else 'OK', a.work))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
