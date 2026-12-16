#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ctest one-game-launcher (lane P106, issue #9): the combined app's launcher (platform/sdl/launcher.cpp), driven
through its own input path (RA2_NATIVE_LAUNCHER_INPUT: clicks at the buttons' centres, answers for the folder
dialog). The cases (each its own settings file; RA2_NATIVE_LAUNCHER_DRY=1 ends the run when a game would start):

  shown        started as the app (RA2_NATIVE_LAUNCHER=1) with a folder that has Red Alert 2's MIX files only:
               the launcher shows, Red Alert 2 available, Yuri's Revenge greyed with the missing ra2md.mix named,
               a click on it refused; "Start directly next time" ticked and Red Alert 2 chosen: launcher=0 and
               game=ra2 saved, Red Alert 2 is the game started
  always       the same settings, started again: no launcher, Red Alert 2 at once
  always-gone  launcher=0 and game=yr, but the folder has no Yuri's Revenge: the launcher shows anyway
  game-flag    --game=yr: no launcher (Yuri's Revenge, as before)
  test-run     --run-to: no launcher (every harness's run)
  folder       no folder saved: Choose Folder answered with a folder that is not the game's (refused, named), then
               with the game's (saved as data_dir, both games' states checked again), then Quit: nothing started
  backdrop     (with the installed game) the game's shell backdrop read from its ra2.mix (MNSCRNL.SHP, SHELL.PAL)
               and drawn; with RA2_NATIVE_LAUNCHER_BACKDROP=0 the fallback instead: the two screens differ behind
               the panel, and the panel's title is drawn (bright text pixels) in both
  play         (with the installed game) --launcher, Red Alert 2 clicked: the engine starts and reaches its
               first frames on the launcher's window
  return       (with the installed game; round 3, the Duo's report: no tap worked on the launcher after Exit
               Game) RA2_NATIVE_LAUNCHER_RETURN=1 (iOS's path on the Mac): Red Alert 2 tapped (a finger, the touch
               screen's path), its main menu, Exit Game (the input script's exitgame: the menu's Exit Game and its
               question's OK), back to the launcher on the same window, where finger taps work: the box ticked,
               Yuri's Revenge started; its engine reaches its first frames

The launcher's screens are kept as BMPs in --work (shown-*.bmp, folder-*.bmp: the documentation's pictures).
The play case is skipped without --data-dir (the other cases need no game: the folders are made of empty files).

  launcher.py --binary <ra2yr-native> --work <dir> [--data-dir <game folder> --game-exe <game.exe>]
"""
import argparse
import os
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tests'))
import game_process  # noqa: E402

RA2_MIX = ['ra2.mix', 'language.mix', 'multi.mix', 'theme.mix']
YR_MIX = ['ra2md.mix', 'langmd.mix', 'multimd.mix', 'thememd.mix']


class Bmp:
    """An uncompressed 24/32-bit BMP (SDL_SaveBMP)."""

    def __init__(self, path):
        d = self.data = open(path, 'rb').read()
        self.offset = int.from_bytes(d[10:14], 'little')
        self.width = int.from_bytes(d[18:22], 'little', signed=True)
        h = int.from_bytes(d[22:26], 'little', signed=True)
        self.bottom_up, self.height = h > 0, abs(h)
        self.step = int.from_bytes(d[28:30], 'little') // 8
        self.stride = (self.width * self.step + 3) & ~3

    def pixel(self, x, y):
        row = self.height - 1 - y if self.bottom_up else y
        i = self.offset + row * self.stride + x * self.step
        return self.data[i + 2], self.data[i + 1], self.data[i]

    def samples(self, x, y, w, h):
        for j in range(int(y), int(y + h), 3):
            for i in range(int(x), int(x + w), 3):
                if 0 <= i < self.width and 0 <= j < self.height:
                    yield self.pixel(i, j)

    def mean(self, x, y, w, h):
        px = list(self.samples(x, y, w, h))
        return tuple(round(sum(p[c] for p in px) / max(1, len(px)), 1) for c in range(3))

    def bright_share(self, x, y, w, h):
        px = list(self.samples(x, y, w, h))
        return sum(1 for p in px if min(p) > 200) / max(1, len(px))


def folder(path, names):
    os.makedirs(path, exist_ok=True)
    for n in names:
        open(os.path.join(path, n), 'wb').close()
    return path


def settings_of(path):
    values = {}
    if os.path.exists(path):
        for line in open(path):
            line = line.strip()
            if line and not line.startswith('#') and '=' in line:
                k, v = line.split('=', 1)
                values[k.strip()] = v.strip()
    return values


def run(a, name, args, settings, env_extra, seconds=30, dry=True):
    work = os.path.join(a.work, name)
    os.makedirs(work, exist_ok=True)
    env = game_process.game_env()
    for k in ('RA2_NATIVE_LAUNCHER', 'RA2_NATIVE_LAUNCHER_INPUT', 'RA2_DATA_DIR'):
        env.pop(k, None)
    env.update(RA2_NATIVE_SETTINGS=settings, RA2_NATIVE_LAUNCHER_DUMP=os.path.join(a.work, name),
               SDL_AUDIO_DRIVER='dummy')
    if dry:
        env['RA2_NATIVE_LAUNCHER_DRY'] = '1'
    env.update(env_extra)
    p = game_process.run([a.binary] + args, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         timeout=seconds)
    text = p.stdout.decode(errors='replace')
    with open(os.path.join(work, 'run.log'), 'w') as f:
        f.write(text)
    return p.returncode, text


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--binary', required=True)
    ap.add_argument('--work', required=True)
    ap.add_argument('--data-dir', default='')
    ap.add_argument('--game-exe', default='')
    a = ap.parse_args()
    shutil.rmtree(a.work, ignore_errors=True)
    os.makedirs(a.work)
    failures = []

    def check(case, ok, what):
        print('%-12s %s: %s' % (case, 'ok' if ok else 'FAILED', what))
        if not ok:
            failures.append('%s: %s' % (case, what))

    ra2_only = folder(os.path.join(a.work, 'ra2-only'), RA2_MIX)
    both = folder(os.path.join(a.work, 'both'), RA2_MIX + YR_MIX)
    not_game = folder(os.path.join(a.work, 'not-a-game'), ['readme.txt'])

    # shown, then always: one settings file.
    s1 = os.path.join(a.work, 'settings-1')
    code, text = run(a, 'shown', ['--data-dir', ra2_only], s1, {
        'RA2_NATIVE_LAUNCHER': '1',
        'RA2_NATIVE_LAUNCHER_INPUT': 'wait;click:yr;click:always;click:ra2'})
    check('shown', 'launcher: shown' in text, 'the launcher shows when started as the app')
    check('shown', "launcher: Red Alert 2: available" in text, 'Red Alert 2 available')
    check('shown', "launcher: Yuri's Revenge: unavailable: Not in this folder. Missing: ra2md.mix" in text,
          "Yuri's Revenge greyed, its missing files named")
    check('shown', 'launcher: backdrop: the fallback (' in text, 'no backdrop from a folder of empty files: the fallback drawn')
    check('shown', 'launcher: yr is unavailable' in text, "a click on Yuri's Revenge does nothing")
    check('shown', 'one-game: dry run: Red Alert 2 not started' in text and code == 0, 'Red Alert 2 chosen')
    s = settings_of(s1)
    check('shown', s.get('launcher') == '0' and s.get('game') == 'ra2', 'launcher=0 and game=ra2 saved (%s)' % s)

    code, text = run(a, 'always', ['--data-dir', ra2_only], s1, {'RA2_NATIVE_LAUNCHER': '1'})
    check('always', 'launcher: shown' not in text and 'launcher skipped (launcher=0' in text,
          'no launcher with launcher=0')
    check('always', 'one-game: dry run: Red Alert 2 not started' in text, 'Red Alert 2 started directly')

    s2 = os.path.join(a.work, 'settings-2')
    with open(s2, 'w') as f:
        f.write('# a comment the app keeps\nlauncher=0\ngame=yr\n')
    code, text = run(a, 'always-gone', ['--data-dir', ra2_only], s2, {
        'RA2_NATIVE_LAUNCHER': '1', 'RA2_NATIVE_LAUNCHER_INPUT': 'click:ra2'})
    check('always-gone', "launcher=0, but Yuri's Revenge's files are not there" in text and 'launcher: shown' in text,
          'the launcher shows when the saved game cannot start')
    check('always-gone', '# a comment the app keeps' in open(s2).read(), "the file's comment kept")
    check('always-gone', settings_of(s2).get('launcher') == '0' and settings_of(s2).get('game') == 'ra2',
          'the box shown ticked (launcher=0 kept), game=ra2 saved')

    code, text = run(a, 'game-flag', ['--game=yr', '--data-dir', both], os.path.join(a.work, 'settings-3'),
                     {'RA2_NATIVE_LAUNCHER': '1'})
    check('game-flag', 'launcher: shown' not in text and "dry run: Yuri's Revenge not started" in text,
          '--game=yr skips the launcher')

    code, text = run(a, 'test-run', ['--data-dir', both, '--run-to=never', '--run-seconds=1'],
                     os.path.join(a.work, 'settings-4'), {'RA2_NATIVE_LAUNCHER': '1'})
    check('test-run', 'launcher: shown' not in text and 'dry run:' in text, 'a test run skips the launcher')

    s5 = os.path.join(a.work, 'settings-5')
    code, text = run(a, 'folder', [], s5, {
        'RA2_NATIVE_LAUNCHER': '1',
        'RA2_NATIVE_LAUNCHER_INPUT': 'wait;folder:%s;click:change;wait;folder:%s;click:change;wait;click:quit'
                                     % (not_game, both)})
    check('folder', 'launcher: shown (no game folder)' in text, 'shown with no folder')
    check('folder', 'launcher: folder refused: missing ra2.mix, language.mix, multi.mix, theme.mix' in text,
          'a folder without the game refused, the files named')
    check('folder', settings_of(s5).get('data_dir') == both, 'the game folder saved as data_dir')
    check('folder', "launcher: Yuri's Revenge: available" in text, 'both games checked again')
    check('folder', 'launcher: quit' in text and 'dry run' not in text and code == 0, 'Quit starts nothing')

    if a.data_dir and os.path.isdir(a.data_dir):
        shots = {}
        for name, extra in (('backdrop', {}), ('fallback', {'RA2_NATIVE_LAUNCHER_BACKDROP': '0'})):
            env = dict(extra, RA2_NATIVE_LAUNCHER='1', RA2_NATIVE_LAUNCHER_INPUT='wait;wait;quit')
            code, text = run(a, name, ['--data-dir', a.data_dir], os.path.join(a.work, 'settings-' + name), env)
            shots[name] = os.path.join(a.work, name + '-1.bmp')
            if name == 'backdrop':
                check('backdrop', 'launcher: backdrop: MNSCRNL.SHP' in text, "the game's shell backdrop read from ra2.mix")
            else:
                check('backdrop', 'launcher: backdrop: the fallback (RA2_NATIVE_LAUNCHER_BACKDROP=0)' in text, 'the fallback asked for')
            check('backdrop', os.path.exists(shots[name]), '%s: the screen saved' % name)
        if all(os.path.exists(p) for p in shots.values()):
            b, f = Bmp(shots['backdrop']), Bmp(shots['fallback'])
            left_b, left_f = b.mean(0, 0, b.width * 0.5, b.height), f.mean(0, 0, f.width * 0.5, f.height)
            check('backdrop', abs(left_b[0] - left_f[0]) + abs(left_b[1] - left_f[1]) > 4,
                  'the backdrop differs from the fallback (left half mean %s / %s)' % (left_b, left_f))
            for name, img in (('backdrop', b), ('fallback', f)):
                bright = img.bright_share(img.width * 0.6, 0, img.width * 0.4, img.height * 0.12)
                check('backdrop', bright > 0.01, '%s: the panel title drawn (%.3f of the corner bright)' % (name, bright))
        env = {'RA2_NATIVE_LAUNCHER_INPUT': 'wait;click:ra2'}
        if a.game_exe:
            env['RA2_GAME_EXE'] = a.game_exe
        code, text = run(a, 'play', ['--launcher', '--data-dir', a.data_dir, '--run-to=never', '--run-seconds=12'],
                         os.path.join(a.work, 'settings-6'), env, seconds=120, dry=False)
        check('play', 'one-game: starting Red Alert 2 (the launcher)' in text, 'Red Alert 2 chosen in the launcher')
        check('play', 'one-game: engine 0: Red Alert 2' in text and 'run-to: reached present' in text,
              'its engine started and drew on the window')
        check('play', 'crash: signal' not in text and 'unrecovered ' not in text, 'no fault')
        script = os.path.join(a.work, 'exit.script')
        with open(script, 'w') as f:
            f.write('s1+2500 exitgame\n')
        env = {'RA2_NATIVE_LAUNCHER_RETURN': '1', 'RA2_NATIVE_MOVIE_SKIP': '1', 'RA2_NATIVE_IGNORE_FOCUS': '1', 'RA2_NATIVE_DIALOG_LOG': '1',
               'RA2_NATIVE_LAUNCHER_INPUT': 'wait;tap:ra2|wait;wait;tap:always;tap:yr'}
        if a.game_exe:
            env['RA2_GAME_EXE'] = a.game_exe
        s7 = os.path.join(a.work, 'settings-7')
        code, text = run(a, 'return', ['--launcher', '--data-dir', a.data_dir, '--run-to=never', '--run-seconds=60',
                                       '--engine-scripts=' + script], s7, env, seconds=180, dry=False)
        check('return', 'launcher: tap at' in text and 'one-game: starting Red Alert 2 (the launcher)' in text,
              'Red Alert 2 started by a finger tap')
        check('return', 'input-script: frame' in text and 'exit game' in text, 'Exit Game asked for in its main menu')
        check('return', 'one-game: Red Alert 2 ended (0): back to the launcher' in text, 'back to the launcher')
        after = text.split('back to the launcher', 1)[-1]
        check('return', after.count('launcher: shown (') == 1, 'the launcher shown again')
        check('return', 'launcher: tap at' in after and 'launcher: pressed always' in after,
              'a finger tap works on the launcher after the game (the box ticked)')
        check('return', "one-game: starting Yuri's Revenge (the launcher)" in after and 'one-game: engine 1' in after,
              "Yuri's Revenge started from it")
        check('return', settings_of(s7).get('launcher') == '0' and settings_of(s7).get('game') == 'yr',
              'launcher=0 and game=yr saved (%s)' % settings_of(s7))
        check('return', 'crash: signal' not in text and 'unrecovered ' not in text, 'no fault')
    else:
        print('play         skipped (no --data-dir)')

    if failures:
        print('FAILED:\n  ' + '\n  '.join(failures))
        return 1
    print('launcher: all cases passed')
    return 0


if __name__ == '__main__':
    sys.exit(main())
