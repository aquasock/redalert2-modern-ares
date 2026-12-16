#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ctest ra2-native-campaign-hover / yr-native-campaign-hover (lane P102, a player's report after 0.1.2: hovering a
side in the campaign menu did not light it up or play its voice line).

The campaign menu's sides (0x6EA Allied, 0x6EC Soviet; 0x6EB boot camp in Red Alert 2) are statics without SS_NOTIFY,
which Windows' hit test passes through to the dialog: its procedure lights the side under the point and queues the
side's voice on WM_NCHITTEST (RA2 Campaign_Choice_Dialog_Proc 0x005147A0, YR's twin in init.cpp), and the default
dialog procedure writes the hint line (0x695) from it. The port's window layer sent no WM_NCHITTEST, so neither
happened; it now sends it to a dialog under the cursor where no control takes the point (port/src/user32.cpp
DispatchMessageA).

The run: the main menu -> Single Player -> New Campaign (the menus' own clicks), then in the campaign menu the window
written (RA2_NATIVE_WINDOW_DUMP) at rest, with the mouse over the Allied side, over the Soviet side and away again.
Checks: each hovered picture differs from the one at rest in the menu's left part (the side lit) and in the hint line
along the bottom; the picture with the mouse away is the one at rest there again (only the sidebar's little animated
screen, top right, moves by itself). The voice line is not checked here (the runs are silent, -noaudio): by hand,
RA2_NATIVE_AUDIO_LOG=1 shows one more buffer playing half a second after the mouse rests on a side.

  campaign_hover.py --game ra2|yr --binary <ra2-native|yr-native> --data-dir <game folder> [--game-exe <game.exe>]
                    --work <dir>

Exit 0 when every check passes, 1 when one fails, 77 without the installed game (or on the Windows build).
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

SKIP = 77
BAD = re.compile(r'unrecovered|\btrap\b|signal \d+|SIG(SEGV|BUS|ILL|ABRT|FPE)|crash:', re.I)
# Game pixels: Single Player and New Campaign in the menus' column, the two sides' emblems (as tests/mission_soak.py
# clicks them), a point on the menu with no control under it. Red Alert 2's menus at the installation's 1024x768, Yuri's
# Revenge's at its 800x600 shell mode.
GAMES = {
    'ra2': dict(single=(829, 302), new=(831, 305), sides={'allied': (433, 179), 'soviet': (429, 448)}, away=(900, 700),
                screen=(1024, 768), settings='RA2.INI', exe='game.exe'),
    'yr': dict(single=(720, 220), new=(720, 220), sides={'allied': (315, 125), 'soviet': (315, 430)}, away=(790, 590),
               screen=(800, 600), settings='RA2MD.INI', exe='gamemd.exe'),
}
LIT = 200       # differing samples (every second pixel, both ways) in the left part for a lit side
QUIET = 20      # at most this many there once the mouse has left


def load(path):
    b = open(path, 'rb').read()
    off = struct.unpack_from('<I', b, 10)[0]
    w, h = struct.unpack_from('<ii', b, 18)
    bpp = struct.unpack_from('<H', b, 28)[0] // 8
    return b, off, w, abs(h), bpp, (w * bpp + 3) & ~3, h > 0


def differ(a, b, box):
    """Samples (every second pixel) in box (fractions x0, y0, x1, y1 of the picture) whose colour differs by more
    than 24 in a channel."""
    _, _, w, h, _, _, _ = a
    if (b[2], b[3]) != (w, h):
        return -1
    n = 0
    for y in range(int(box[1] * h), int(box[3] * h), 2):
        for x in range(int(box[0] * w), int(box[2] * w), 2):
            p, q = (pix(a, x, y), pix(b, x, y))
            if max(abs(p[0] - q[0]), abs(p[1] - q[1]), abs(p[2] - q[2])) > 24:
                n += 1
    return n


def pix(img, x, y):
    b, off, w, h, bpp, stride, up = img
    o = off + ((h - 1 - y) if up else y) * stride + x * bpp
    return b[o + 2], b[o + 1], b[o]


# Fractions of the menus' 800x600 panel (centred on the screen; the picture is the screen at the window's size).
LEFT = (0.0, 0.05, 0.70, 0.88)      # the menu's left part: the sides, the difficulty slider (not the sidebar column)
HINT = (0.0, 0.90, 0.60, 1.0)       # the hint line along the bottom


def on_screen(box, screen):
    """A box in fractions of the panel as fractions of the screen."""
    w, h = screen
    x0, y0 = (w - 800) / 2.0, (h - 600) / 2.0
    return ((x0 + box[0] * 800) / w, (y0 + box[1] * 600) / h, (x0 + box[2] * 800) / w, (y0 + box[3] * 600) / h)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--game', choices=sorted(GAMES), required=True)
    ap.add_argument('--binary', required=True)
    ap.add_argument('--data-dir', default='')
    ap.add_argument('--game-exe', default='')
    ap.add_argument('--work', required=True)
    a = ap.parse_args()
    g = GAMES[a.game]
    name = '%s-native-campaign-hover' % a.game
    if not a.data_dir or not os.path.isfile(os.path.join(a.data_dir, g['exe'])):
        print('%s: skipped (no installed game: --data-dir)' % name)
        return SKIP
    if a.binary.lower().endswith('.exe'):
        print('%s: skipped (the Windows build: no window pictures under Wine here)' % name)
        return SKIP
    work = os.path.abspath(a.work)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.join(work, 'w'))
    if a.game == 'ra2':
        src = os.path.join(a.data_dir, 'RA2.INI')     # the installation's 1024x768, which the points assume
        text = open(src, errors='replace').read() if os.path.exists(src) else '[Video]\nScreenWidth=1024\nScreenHeight=768\n'
    else:
        text = '[Intro]\nPlay=no\n'
    with open(os.path.join(work, 'w', g['settings']), 'w') as f:
        f.write(text)
    sx, sy = g['sides']['allied']
    vx, vy = g['sides']['soviet']
    ax, ay = g['away']
    lines = ['s1+1500 click %d %d' % g['single'], 's2+1500 click %d %d' % g['new'],
             's3+3000 dump',
             's3+3100 move %d %d' % (sx, sy), 's3+3200 move %d %d' % (sx + 2, sy + 2), 's3+4200 dump',
             's3+4300 move %d %d' % (vx, vy), 's3+4400 move %d %d' % (vx + 2, vy + 2), 's3+5400 dump',
             's3+5500 move %d %d' % (ax, ay), 's3+5600 move %d %d' % (ax + 2, ay + 2), 's3+6600 dump',
             's3+7000 quit']
    script = os.path.join(work, 'hover.script')
    with open(script, 'w') as f:
        f.write('\n'.join(lines) + '\n')
    env = game_process.game_env()
    for k in ('RA2_NATIVE_ENHANCEMENTS', 'RA2_NATIVE_TRAP_CONTINUE', 'RA2_NATIVE_WIDESCREEN', 'RA2_NATIVE_TOUCH_UI'):
        env.pop(k, None)
    env.update(RA2_NATIVE_MOVIE_SKIP='1', RA2_NATIVE_IGNORE_FOCUS='1', RA2_NATIVE_CRASH_TRACE='1',
               RA2_NATIVE_WINDOW_DUMP=os.path.join(work, 'pic'), RA2_NATIVE_WINDOW_DUMP_MS='100000000',
               RA2_NATIVE_WINDOW_DUMP_LOG='1')
    if a.game == 'ra2':
        env['RA2_GAME_EXE'] = a.game_exe or os.path.join(a.data_dir, 'game.exe')
    cmd = [a.binary, '--data-dir', a.data_dir, '--run-to=never', '--run-seconds=120',
           '--write-dir=' + os.path.join(work, 'w'), '--input-script=' + script, '--game-args=-noaudio -CD.']
    try:
        p = game_process.run(cmd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace',
                             timeout=200)
        out, code = p.stdout, p.returncode
    except subprocess.TimeoutExpired as x:
        out = x.stdout.decode('utf-8', 'replace') if isinstance(x.stdout, bytes) else (x.stdout or '')
        code = -1
    with open(os.path.join(work, 'run.log'), 'w') as f:
        f.write(out)
    problems = []
    bad = [l for l in out.splitlines() if BAD.search(l) and not l.startswith('input-script')]
    if bad:
        problems.append('%d fault lines (first: %s)' % (len(bad), bad[0][:160]))
    numbers = [int(n) for n in re.findall(r'^host: window dump (\d+)$', out, re.M) if int(n) > 0]
    pics = [os.path.join(work, 'pic.%d.bmp' % n) for n in numbers]
    pics = [q for q in pics if os.path.isfile(q)]
    if len(pics) < 4:
        problems.append('%d pictures of the campaign menu written, wanted 4 (exit %s)' % (len(pics), code))
    else:
        rest, allied, soviet, away = [load(q) for q in pics[-4:]]
        left, hint_line = on_screen(LEFT, g['screen']), on_screen(HINT, g['screen'])
        for side, img in (('Allied', allied), ('Soviet', soviet)):
            lit, hint = differ(rest, img, left), differ(rest, img, hint_line)
            print('%s side hovered: %d samples differ in the menu, %d in the hint line' % (side, lit, hint))
            if lit < LIT:
                problems.append('the %s side did not light up under the mouse (%d samples differ)' % (side, lit))
            if hint < 5:
                problems.append('no hint text for the %s side (%d samples differ in the hint line)' % (side, hint))
        quiet = differ(rest, away, left)
        print('mouse away: %d samples differ in the menu' % quiet)
        if quiet < 0 or quiet > QUIET:
            problems.append('the side stayed lit after the mouse left (%d samples differ)' % quiet)
    for problem in problems:
        print('FAIL: ' + problem)
    print('%s: %s (%s)' % (name, 'FAIL' if problems else 'OK', work))
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
