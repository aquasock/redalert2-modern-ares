## 1 COMMIT Unreleased 2026-12-16T10:52:43-07:00

#### Coming From:

Unreleased 9f33889

#### Purpose:

Bootstrap project control for redalert2-modern-ares by recording the Linux Ares extension build, its keymod test results and the first Mental Omega 3.3.6 launch in `.ai/core-log.md` and `.ai/core-reference.md`.

#### Outcome:

This repository began with no prior commit; its source is the `mod-support` branch of `lastowl/redalert2-modern` at `9f33889` with `ra2yr-ares` (forked to `aquasock/ra2yr-ares`) at `2bbe99de`, both cloned under `/run/media/vash/GIT/redalert2-modern-ares`. `./build.sh linux-one -DRA2_WITH_ARES=ON` built `build/linux-one/ra2yr-native`, `ra2-engine.so` and `yr-engine.so` from the `redalert2-modern` clone with `RA2_LLVM_MINGW` set to `/run/media/vash/GIT/redalert2-modern/toolchains/llvm-mingw-20261020-ucrt-ubuntu-22.04-x86_64`, after one uncommitted edit in that nested clone: the eight `app::copy_file` and `app::remove_tree` calls in `platform/sdl/main.cpp` changed to `gamefiles::copy_file` and `gamefiles::remove_tree` (`TOOL-014`). The `ra2yr-ares` test suite `tests/run_keymod.py` ran 61 cases against `/home/vash/Games/.yrcombined` and 60 passed with Ares on; the single failure, `refinery_use_storage`, reached its 3,000 frames but its harness `create GAREFN on E1` failed at the start cell (`harness-create GAREFN failed @69,16`). Repeats showed the failure is cell-dependent and identical with Ares on and off (24 runs each: 3 and 5 failures, all at `@61,20`, `@48,97` or `@69,16`), and the case passed when the refinery was created (`TOOL-015`). Mental Omega 3.3.0 and its 3.3.6 patch were downloaded from ModDB (MD5s match the listings), extracted to `/run/media/vash/GIT/mental-omega`, and given a hand-written `mod.ini` (`Requires=Ares`, `SkipStartup=yes`, the `[Renames]` map, `[Sources] RA2TS_L.BIK=expandmo96.mix` and `[Strings] GUI:MainMenu=Main Menu`; `DATA-003`). With `--mod=/run/media/vash/GIT/mental-omega` Ares reported on, the Ares string tables loaded (`stringtable00.csf` 6,610 labels and `stringtable01.csf` 13,483 labels, 10 of Ares's labels added), 708 client maps were listed, a scripted skirmish on `MapsMO\Standard\actionreaction.map` ran 600 frames without faults, and an interactive launch reached the Mental Omega main menu, where the user was left testing. `LIC-002` records the 4-clause BSD licence of Ares, Antares and `ra2yr-ares` and the reason the upstream repository declined the extension switch. A core-syntax audit was performed: `.ai/core.md` is unchanged, entry 1 follows the canonical template and ordering, the log holds one entry against the 100-entry limit, and `.ai/core-reference.md` was updated with records `DATA-003`, `TOOL-013`, `TOOL-014`, `TOOL-015` and `LIC-002`.

#### Next Steps:

Wait for the user's Mental Omega playtest report and act on any fault it shows; if the playtest passes, send the `gamefiles::` change to `platform/sdl/main.cpp` upstream or commit it to the fork, and fix the harness `create` order to search nearby cells when the unit's cell refuses the building footprint so `refinery_use_storage` stops flaking. The Ares extension remains a local-only build because of the BSD-4-Clause/GPL-3.0 licence boundary and must not be published as a combined binary.

#### Files Modified:

None.

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 2 COMMIT Unreleased 2026-12-16T11:50:35-07:00

#### Coming From:

Unreleased 0910355

#### Purpose:

Record the Skirmish setup typewriter fix committed to this tree and the move of the mod-support source tree into this repository's root.

#### Outcome:

This repository now holds the Yuri's Revenge Ares tree at its root: lastowl's `mod-support` branch at `9f33889` was merged into `main` as `6ac33a8` (357 commits of history, `.ai/` kept), and `ra2yr-ares` at `2bbe99de` was moved beside it at `/run/media/vash/GIT/ra2yr-ares` so `./build.sh linux-one -DRA2_WITH_ARES=ON` resolves `../ra2yr-ares`; a fresh configure and build from the root printed `-- Yuri's Revenge extension: /run/media/vash/GIT/ra2yr-ares` and built `build/linux-one/ra2yr-native`, `ra2-engine.so` and `yr-engine.so` (exit 0). The commit also carries the Linux compile fix in `platform/sdl/main.cpp` and the typewriter fix: the eight `app::copy_file` and `app::remove_tree` calls in `platform/sdl/main.cpp` changed to `gamefiles::copy_file` and `gamefiles::remove_tree` (`TOOL-014`), and one `src/ownrdraw.cpp` fixup row in `yr/fixups.json` and in `ra2/fixups.json` (`GAME-017`). The bug was the Skirmish setup status line (owner-draw static `0x695`, id 1685, typewriter mode) stopping partway until the mouse moved: `OwnerDraw::DefaultHandler` (YR `ownrdraw.cpp:5650`) and `Control_Proc` (RA2 `ownrdraw.cpp:5629`) forced `WM_TIMER` to `forward = FALSE` for windows not under `topwindow`, so while a combo box's drop list was open the static's 15 ms reveal timer was dropped and the text advanced only on mouse moves over the list. Evidence: scripted YR and RA2 skirmish-setup runs with `RA2_NATIVE_MSG_LOG=2` gave the static 150 `WM_TIMER` and 1 `WM_PAINT` after its last text set before the change, and 143/144 in the `-modern` build, 149/150 in this Ares build and 151/152 for RA2 at 1024x768 after it; the owner played the rebuilt Ares build with Mental Omega and reported the description now finishes typing on its own (2026-12-16). A core-syntax audit was performed: `.ai/core.md` is unchanged, entry 2 carries the six canonical sections in order ending with `---`, the log holds 2 entries against the 100-entry limit, and `.ai/core-reference.md` gained `GAME-017` with its routing row and fast-lookup line and revised `TOOL-014`.

#### Next Steps:

No work is pending on this defect; the owner continues testing Mental Omega on the Ares build, the `TOOL-015` `refinery_use_storage` harness cell flake stays open, and the `platform/sdl/main.cpp` compile fix remains uncommitted upstream.

#### Files Modified:

- platform/sdl/main.cpp
- ra2/fixups.json
- yr/fixups.json

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 3 COMMIT Unreleased 2026-12-16T12:36:47-07:00

#### Coming From:

Unreleased 9581a6c

#### Purpose:

Record the owner's Mental Omega 3.3.6 playtest on the rebuilt Linux Ares build with the Skirmish setup typewriter fix.

#### Outcome:

The owner booted the rebuilt tree root build (`build/linux-one/ra2yr-native` with the `../ra2yr-ares` extension, `--data-dir /home/vash/Games/.yrcombined --game=yr --mod=/run/media/vash/GIT/mental-omega`, sound on PipeWire, no `-noaudio`, with the extracted Mental Omega soundtrack and `thememo.ini` in the mod folder), played Mental Omega 3.3.6 for 42:04 (2,524 seconds, `START_ISO 2026-12-16T11:51:49-07:00`, `END_ISO 2026-12-16T12:33:53-07:00`, `EXIT_CODE 0`, session log `~/.local/state/RA2Native/play-sessions/20261216-115149.log`), and reported it worked great, including that the Skirmish setup country description now types out on its own. The session log has no fault, signal or trap lines; the run logged `ares: on (Antares, Ares 3.0p1 reconstruction; bullet area)`, `audio: playing on "Built-in Audio Analog Stereo" (driver pipewire, 44100 Hz stereo)`, and writes in `~/.local/share/RA2Native/Game/YR/Mods/mental-omega` (a 3,123,712-byte `SAVE0029.SAV` written at 11:53:43 and `RA2MO.ini` rewritten at 12:33:52). This is the build from commit `9581a6c` (tree flattened to the repository root, `platform/sdl/main.cpp` `gamefiles::` compile fix, the `yr/fixups.json` and `ra2/fixups.json` `WM_TIMER` rows, `.ai` entry 2). The core-syntax audit was performed: `.ai/core.md` is unchanged and shows no diff, entry 3 follows the canonical template and ordering, the log holds 3 entries against the 100-entry limit, and `.ai/core-reference.md` was revised in place at `DATA-003` with the playtest note.

#### Next Steps:

No work is pending on the Mental Omega launch or the typewriter fix; the owner continues testing, the `TOOL-015` `refinery_use_storage` harness cell flake stays open, and the `platform/sdl/main.cpp` compile fix and `WM_TIMER` rows remain to be offered upstream.

#### Files Modified:

None.

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 4 COMMIT Unreleased 2026-12-16T19:25:41-07:00

#### Coming From:

Unreleased 01cf256

#### Purpose:

Record the Skirmish setup Superweapons checkbox fix and the crash of a second skirmish in one run, both found by the owner while testing Mental Omega.

#### Outcome:

Two defects fixed. (1) Superweapons checkbox: Mental Omega 3.3.6 sets `DisableableFromShell=no` on all 109 of its superweapon types (RULESMO.INI extracted from `expandmo99.mix`), so the game's Skirmish setup Superweapons checkbox (Session.Options.SWAllowed, which only gates types with `DisableableFromShell=yes`) disabled nothing and every player had superweapons. `port/src/mod_game_mode.cpp` now takes the checkbox as `sw_allowed` in `ra2port_scenario_overlay` and, when it is off, sets the mod's own Superweapons drop-down (Mental Omega's `cmbSuperweapons`: All, Minor, None) to its None item before merging, so `INI\Game Options\SWNone.ini` is merged as choosing None in the mod's client does; `yr/glue/yr_game_mode.cpp` passes `Session.Options.SWAllowed`. Verified by scripted skirmishes: box off merged SWNone.ini, `cmbSuperweapons=2`, `spawnmap.ini` TechLevel=11 on GACSPH/GAWEAT/NAIRON, `harness-canbuild GAWEAT 0`, `GACSPH 0`; box on merged SWAll.ini, `cmbSuperweapons=0`, `canbuild GAWEAT 1`, `GACSPH -1`. (2) Second skirmish crash: SIGSEGV in `BuildingTypeClass::Width` from `HouseClass::AI_Build_Defense` via `HouseClass::Where_To_Place_Building` (owner session `20261216-180611.log`, exit 139, two `scenario: starting` lines). Cause: `ra2yr-ares` `src/ares_sideui.cpp` caches each side's `AI.BaseDefenses` list as BuildingTypeClass pointers (`defenses_made`) and only reset it on a save load (`ares_load.cpp after_load`), while every map start runs `RulesClass::Initialize` and deletes and recreates all BuildingTypeClass objects. Fixed in ra2yr-ares commit c774af0: `ares::rules_reset()` in `src/ares_load.cpp` (sideui_reset, countryui_reset, rui_country_reset), declared in `src/ares_hooks.h`, called from a `src/rules.cpp` row at the top of `RulesClass::Initialize` in `fixups.json`. Verified by A/B scripted runs (RA2MO.INI `ShortGame=no`: Collision Course 200 s, Escape -> Abort -> Start Game, 200 s): the old build copy (/tmp/oldbuild) crashed at 335 s, about 2 minutes into the second game; the rebuilt build ran both games to the 440 s limit with no fault. The owner played the rebuilt build and passed both (2026-12-16). The core-syntax audit was performed: `.ai/core.md` is unchanged (no diff), entry 4 carries the six canonical sections in order and ends with `---`, the log holds 4 entries against the 100-entry limit, `.ai/core-reference.md` gained GAME-018 and GAME-019 with routing rows and fast-lookup lines, and Files Modified lists no `.ai/` path.

#### Next Steps:

No work is pending on the Skirmish setup checkbox or the second-skirmish crash; the owner continues testing Mental Omega, the campaign mission crash in `EPEACE.MAP` (saved log `/tmp/mo-crash-172652.log`, exit 139 during loading) and the `TOOL-015` `refinery_use_storage` harness cell flake are still open, and the Superweapons change and the `platform/sdl/main.cpp` compile fix remain unoffered upstream.

#### Files Modified:

- port/src/mod_game_mode.cpp
- yr/glue/yr_game_mode.cpp

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
