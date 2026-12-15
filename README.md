# redalert2-modern

Red Alert 2 and Yuri's Revenge as native apps for the Mac (Apple silicon), iPhone/iPad and Windows (x86_64). Red Alert 2
is built from the **rebuild tree** of
redalert2-decomp: C++ reconstructed from the base Red Alert 2 executable (1.006) and checked there against it
function by function, here compiled by modern clang for arm64 on an SDL3 platform layer. No emulation, Wine,
Rosetta or original code runs.

**You need your own copy of the game.** Nothing of the game is in this repository or in the apps it builds: no
executables, mix files, movies, maps, tables or saves. The apps ask for your installed Red Alert 2 folder the
first time they start (the Mac: a folder; iPhone/iPad: the Files picker, copied once into the app) and read the
game's files and the data the original executables store from your own `game.exe` (and `gamemd.exe` for Yuri's Revenge)
at run time. Supported
`game.exe` builds are listed in `port/include/ra2port/game_builds.hpp` (the base 1.006 executable of 4,485,392
bytes, and copies whose data is unchanged, such as the signed 4,489,184-byte no-CD build). The CD check is skipped.

**Playing it:** see [docs/PLAYING.md](docs/PLAYING.md). **Installing on iPhone/iPad:** see [docs/INSTALL-iOS.md](docs/INSTALL-iOS.md).

## What is here

| Path | What |
| --- | --- |
| `vendor/ra2-rebuild/` | the rebuild's `src/` and `include/` at a pinned commit of redalert2-decomp, unchanged, with its `LICENSE.md`, `adopted.csv` (per-file origin), `symbols.tsv` (names and addresses) and `PIN` (commit and SHA-256 of every file) |
| `ra2/` | the Red Alert 2 build on that tree: the generator (`tools/ra2_units.py`), the clang fixups (`fixups.json`, each with its VC6 meaning), native glue for what the rebuild carries neither exact nor as a draft (`glue/`), data binding, the checks (`tests/`) and `ra2.cmake` |
| `port/` | the platform seams: Win32, DirectDraw, DirectSound, Winsock, OLE and the VC6 C runtime the game imports, on POSIX and SDL3 |
| `platform/` | the SDL host (window, input, touch, the first-run setup, the Enhancements page); `platform/win` is the Windows host (built by `./build.sh windows`, `yr-windows` and `windows-one`; played on Windows 10/11) |
| `vendor/ra2-decomp/`, `vendor/tibsun/` | the Yuri's Revenge tree (gibbo101/ra2-decomp) and the TibSun headers it falls back on, at pinned commits, unchanged, each with its `PIN` (`tools/update_yr_vendor.sh`) |
| `yr/` | the Yuri's Revenge port on that tree (`yr.cmake`: generated units, `fixups.json`, `glue/`, data binding, `tests/`), which uses none of Red Alert 2's game code, and the combined app (`combined.cmake`, `combined/`: both games behind one thin host, a toggle in each main menu); also the SDK headers and tools the Red Alert 2 build shares. Notes: `docs/yr-port-notes.md` |
| `cmake/` | the Windows cross-build (llvm-mingw toolchain file, `windows.cmake`) |
| `tools/` | link closure, data binding and layout tools, `update_rebuild.sh` (re-vendor), `check_tree.py` (hygiene) |
| `tests/` | the feature tests the played checks run (scripted input through the real menus) |
| `packaging/` | the Mac app bundle, the iOS bundle audit and device signing, the placeholder icon |
| `docs/ra2-port-notes.md` | the lane-by-lane record of the move onto the rebuild (from the decompilation repository; its paths name that layout; see History) |

Where everything came from, and the licences: `THIRD_PARTY.md`.

Internal names in the Red Alert 2 build keep an `rb`/`RB_` prefix (CMake variables and options such as `RB_DATA_DIR`
and `RB_IDENTITY_SRC`, environment variables such as `RB_IOS_UDID`, the glue files `ra2/glue/rb_*.cpp`, generated
files and the `__rb_init_func` section): it means "built from the rebuild tree". Targets, test names and labels use
`ra2-` (`ra2-native`, `ra2-quick`), as Yuri's Revenge uses `yr-`.

## Building

On a Mac with Apple silicon:

| Command | Result |
| --- | --- |
| `./build.sh mac` | `build/mac/RA2.app`: Red Alert 2 for the Mac |
| `./build.sh ios simulator` | `build/ios-simulator/RA2YR.app`: the iPhone/iPad app, both games in one executable, for the Simulator (home-screen name "RA2"; bundle id `io.github.ra2native.RA2`, the old app's, so its saves, settings and imported files carry over; `-DRA2_ONE_BUNDLE_ID=` names another). `./build.sh ios simulator --ra2`: Red Alert 2 alone, `RA2.app` (bundle id `io.github.ra2native.RA2Single`) |
| `RA2_IOS_TEAM=<team id> ./build.sh ios device` | `build/ios-device/RA2YR.app`, signed for your devices |
| `./build.sh mac-one` | `build/mac/RA2YR.app`: Red Alert 2 and Yuri's Revenge in one Mac app |
| `./build.sh windows` / `yr-windows` | `build/windows/RA2Native.exe` / `YRNative.exe` (each self-contained) |
| `./build.sh windows-one` | `build/windows-one/RA2/`: both games for Windows, `RA2.exe` (the folder is the app) |
| `./build.sh all` | mac, mac-one, ios simulator, windows, yr-windows and windows-one in turn |
| `packaging/make_release.sh` | `dist/`: the binary release (Mac zip, Windows zip, unsigned iOS .ipa, notes, SHA-256 sums; players: `docs/PLAYING.md`) |

Prerequisites (the script downloads and installs nothing):

- Xcode (for iOS; the command line tools are enough for the Mac), CMake 3.24 or later, Ninja and Python 3
  (`brew install cmake ninja`).
- All builds: the llvm-mingw 20261020 macOS release (`llvm-mingw-20261020-ucrt-macos-universal`,
  github.com/mstorsjo/llvm-mingw) extracted, at `RA2_LLVM_MINGW` or under `toolchains/`. The game's Win32 and
  DirectX headers come from it at build time; nothing of it is copied or linked.
- All builds: the SDL 3.4.2 source, `RA2_SDL_SOURCE` or `toolchains/SDL3-3.4.2.tar.gz` (SHA-256 checked). iOS builds
  it statically into the app; windows-one as the one `SDL3.dll` beside the thin host and the two engine DLLs; the Mac
  as `libSDL3.0.dylib` in the app's Frameworks, with the deployment target `RA2_MAC_MIN` (default 13.0), so the Mac
  app runs on macOS 13 and later (lane P98). `RA2_MAC_SDL=system` uses Homebrew's SDL3 instead (`brew install sdl3`;
  the app then needs the build Mac's macOS).
- Windows: llvm-mingw (above) is also the cross compiler (`cmake/llvm-mingw-x86_64.cmake`); the executables link libc++
  statically and need only Windows 10 or later. The Windows build's checks (`ctest --test-dir build/windows`, label
  `ra2-wine`, and the YR and one-game rows) run the .exe under Wine when `RA2_NATIVE_WINE` names one, else skip.
- iOS device: your Apple team id in `RA2_IOS_TEAM` (never stored in Git) and a development profile Xcode has made
  that covers the app's bundle id (`io.github.ra2native.RA2` for the combined app,
  `io.github.ra2native.RA2Single` for `--ra2`'s RA2.app; a wildcard profile covers both);
  `packaging/ios_sign.py` signs. Install with `xcrun devicectl device install app --device <udid> build/ios-device/RA2YR.app`.

The Mac and Simulator apps are signed ad hoc; nothing is notarised or signed with a developer identity. The release
(`packaging/make_release.sh`) ships the Mac app ad-hoc signed and the iOS app unsigned, for players to sign with
their own Apple ID (`docs/PLAYING.md`).

### Building on a Windows PC

The Windows targets (`windows`, `yr-windows`, `windows-one`) also build on a Windows 10/11 PC (x86_64). The Mac cross
build above is the one the checks run; a Windows host build makes the same programs. You need:

- llvm-mingw 20261020's Windows release, `llvm-mingw-20261020-ucrt-x86_64` (github.com/mstorsjo/llvm-mingw), extracted;
- the SDL 3.4.2 source, extracted;
- CMake 3.24 or later, Ninja and Python 3 on PATH;
- Git Bash (from Git for Windows) or MSYS2 for `build.sh`; or a plain shell and the CMake commands below.
- Developer Mode on (Settings, System, For developers), or an administrator shell: one build step (the save-layout
  dumps, `ra2/tools/ra2_original_layouts.py`) makes symbolic links in the build folder.

No macOS SDK is needed: where the Mac build asks it which C library headers to leave out of the rewritten Win32 headers,
a Windows host reads the same list from `yr/data/host_c_headers.txt` (`tests/host_paths.py` checks it against the Mac's
SDK). The build's tools find `llvm-nm`, `llvm-cxxfilt` and `clang++` in llvm-mingw's `bin` (`tools/host_tools.py`;
`RA2_NM` and `RA2_CXXFILT` name others).

In Git Bash or MSYS2, from the checkout:

```
export RA2_LLVM_MINGW=C:/ra2/llvm-mingw-20261020-ucrt-x86_64
export RA2_SDL_SOURCE=C:/ra2/SDL3-3.4.2
./build.sh windows-one        # build/windows-one/RA2/
```

Without bash (PowerShell; the same steps `build.sh windows-one` takes):

```
$env:RA2_LLVM_MINGW = "C:/ra2/llvm-mingw-20261020-ucrt-x86_64"
$env:PATH = "$env:RA2_LLVM_MINGW/bin;$env:PATH"
cmake -S . -B build/windows-one -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/llvm-mingw-x86_64.cmake `
      -DRA2_LLVM_MINGW="$env:RA2_LLVM_MINGW" -DRA2_SDL_SOURCE=C:/ra2/SDL3-3.4.2 -DRA2_NATIVE_YR=ON -DRA2_NATIVE_COMBINED=ON
cmake --build build/windows-one --target RA2YRNative ra2yr-native ra2-engine yr-engine
```

The game is `RA2.exe` (target `RA2YRNative`) with `ra2-engine.dll`, `yr-engine.dll` and `SDL3.dll` beside it in `build/windows-one`
(`build.sh` also copies the four, and the licence and source notices, into `build/windows-one/RA2/`). For Red Alert 2 alone:
the same configure without the two `RA2_NATIVE_` options and `--target RA2Native ra2-native` (`build/windows`).
Use forward slashes in the paths given to CMake. The Wine checks do not apply on Windows.

## Running from a build folder

```
RA2_DATA_DIR=<your game folder> ra2/tools/ra2_run.sh --bin build/mac/ra2-native menu 60    # to the main menu
RA2_DATA_DIR=<your game folder> ra2/tools/ra2_ios.sh run <simulator udid> 90                # the Simulator app
RA2_DATA_DIR=<your game folder> ra2/tools/ra2_ios.sh run-imported <simulator udid>          # the device's import path
```

The game never writes to your installation: a test run writes to `--write-dir`; the app keeps its own files in
`~/Library/Application Support/RA2Native` (Mac) or its container (iOS).

## Mods

A mod is a folder of game files (rules and art INI, MIX files, maps) read ahead of your installation; the
installation is never changed. Each game has its own choice (a Yuri's Revenge mod is never read by Red Alert 2).

- **The Mods screen**: the puzzle-piece button on the main menu (the Mac: the window's top left; iPhone/iPad: under
  Keys). It lists the mods (one, or none, is chosen), the chosen mod's game mode and options, and the map packs (each
  on or off). Add copies a mod or map pack in (a folder, `.zip` or `.rar`; the Files picker on iOS, an open panel on
  the Mac); Apply starts the game again with the choice.
- **Where they live**: `Mods/` and `MapPacks/` in `~/Library/Application Support/RA2Native` (Mac), in the app's
  Documents (iOS, also shown in the Files app), or in the game folder. A `.zip` or `.rar` put there is unpacked into
  a folder of its name at the next start (libarchive, `vendor/libarchive`). A map pack is loose map files; archives
  and subfolders inside it are flattened.
- **mod.ini** (optional, in the mod's folder): `[Mod]` `Name=`, `Description=`, `SkipStartup=yes` (no start-up
  movies, as a mod launcher does), `Splash=<png>`, `Requires=Ares`; `[Renames]` file names the mod uses instead of the
  game's (`RULESMD.INI=RULESMO.INI`, `EXPANDMD##.MIX=EXPANDMO##.MIX`); `[Sources]` the archive a file is taken from;
  `[Strings]` string table labels set over the game's. Comments in `platform/sdl/mod_import.cpp` list them all.
- **Game modes**: a mod that ships a CnCNet client's game modes (`Resources/ClientDefinitions.ini`, `INI/Map Code/`,
  `INI/Game Options/`) or lists its own in mod.ini `[Game Modes]` gets a Game mode picker and its skirmish options on
  the Mods screen. The mode's map code is merged into each skirmish or network map as the mod's launcher would
  (`port/src/mod_game_mode.cpp`). A network game needs every player on the same mode and options.
- **Mods that need Ares**: the Mods screen marks a mod made for Ares (`Requires=Ares`, or `Ares.dll`/`Syringe.exe` in
  its folder) as "Needs Ares". Such a mod can't be chosen in the standard builds; see the next section.

Tests: `--mod=<folder>` (or a name under `Mods/`), `RA2_NATIVE_MAP_PACKS=<folder>[:<folder>...]`,
`RA2_NATIVE_GAME_MODE=`, `RA2_NATIVE_GAME_OPTIONS=`; `RA2_NATIVE_TEST_OPEN_MODS=1` opens the Mods screen at the first
main menu.

### Engine extensions (Ares)

Some Yuri's Revenge mods need an engine extension, most often [Ares](https://github.com/lastowl/ra2yr-ares) (its port
to this engine). An extension lives in its own repository and is built in by whoever builds the app:
`./build.sh mac-one -DRA2_YR_EXTENSION=<its folder>`, or `-DRA2_WITH_ARES=ON` with it cloned at `../ra2yr-ares`.
Such a build shows a per-mod Ares switch on the Mods screen. How an extension plugs in: [docs/extensions.md](docs/extensions.md).

Ares is under a 4-clause BSD licence. Its advertising clause is generally held incompatible with this project's
GPL-3.0, so a build with Ares in it can't be distributed: it isn't part of this repository or its releases, and you
build it for your own use. Without an extension the game builds exactly as before.

## Checks

```
ctest --test-dir build/mac -L static                       # hygiene (no game needed)
ctest --test-dir build/mac -R ra2-native-original-layouts  # save-format field maps (no game needed)
cmake -S . -B build/mac -DRB_DATA_DIR=<your game folder> && ctest --test-dir build/mac -L ra2-quick
```

The played checks (labels `ra2-quick`, `ra2-main`, `ra2-campaign`, `ra2-campaign-won`, `ra2-resaves`, `ra2-chain`; `ra2-ios` with
`-DRB_IOS_UDID=<simulator>`) run the game through its real menus with scripted input and skip (77) without your
game. Frame identity against the decompilation's src-based port (`ra2-identity`, and the differential gate `ra2-gate`:
campaign missions, skirmish set-ups, order scripts, saves both ways; `ra2/tests/ra2_gate.py`) is added only with
`-DRB_IDENTITY_SRC=<its ra2-native>`. What is not the same code as that port, by game area: `docs/differences.md`;
the user's own bug reports checked here: `docs/regressions.md`. `ra2-campaign-won` replays campaign missions won through the step server (the game paused and advanced by ticks for a
scripted or agent player, `ra2/tools/ra2_step.py`, `ra2/glue/stepserver_native.inc`): the recorded inputs and ticks in
`ra2/tests/campaign/`, the win and score screen as the pass. An AddressSanitizer build (`-DRA2_NATIVE_ASAN=ON`, in its own build folder) adds `ra2-asan`: two of those replays,
which must also run with no AddressSanitizer report. A float-cast-overflow build (`-DRA2_NATIVE_UBSAN_FLOAT=ON`, its own folder) adds `ra2-ubsan` (every won replay) and `yr-ubsan` (the YR mission soaks and won replays), which must run with no out-of-range floating-to-integer conversion reported. Yuri's Revenge and the combined app (configure with `-DRA2_NATIVE_YR=ON -DRA2_NATIVE_COMBINED=ON`, as `./build.sh mac-one`
does) add `yr-native-*` (YR alone, all automated runs rather than played: skirmishes, saves in gamemd.exe's format, the start of both campaigns, the enhancements, LAN) and
`one-game-*` (the toggle both ways, saves after a swap, the menus' backdrop); `-DRA2_ONE_IOS_SIM=ON` adds `one-game-ios-*`
(label `one-ios`: the iOS app in the "RA2 Duo Validation" Simulator; any Simulator name works). They read the same installation, which needs
Yuri's Revenge installed. `python3 tools/check_tree.py --game-exe <your game.exe>` also proves that no
piece of the executable's code or resources is in the tree.

## History

The port began on 2026-11-23 as a trial on redalert2-decomp's `ports-on-rebuild` branch (lanes P1 to
P11): the native ports moved from the decompilation's `src/` tree onto its rebuild tree, checked frame for frame
against the src-based port that had been played until then. It moved to this repository at lane P11 and is now the
port; the src-based port (the old port) matters here only for history and for the optional identity checks
(`RB_IDENTITY_SRC`). `docs/ra2-port-notes.md` is that branch's record, kept as written under a short preface.

## Updating the rebuild

`tools/update_rebuild.sh <redalert2-decomp checkout> <commit>` re-vendors `vendor/ra2-rebuild` and rewrites its
`PIN`. Fixups that no longer match stop the configure; fix them, build, and run the played checks before
committing the new pin.

## Licence

GPL-3.0-or-later (`LICENSE`). The vendored rebuild keeps its own notices and `LICENSE.md` (the GPL plus Electronic
Arts' section 7 terms, which grant no right to EA's trademarks). Red Alert 2 is Electronic Arts' game; this
project is not affiliated with or endorsed by Electronic Arts.
