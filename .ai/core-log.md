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
