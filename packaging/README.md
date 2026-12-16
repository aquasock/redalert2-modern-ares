# RA2.app (Mac app bundle)

`make_app.sh` turns the native game build into `RA2.app`, a normal Mac app you
start from Finder. The bundle holds only the game program, the SDL3 library it
uses (with its zlib licence), the icon (`icon/`), `Info.plist` and the licence and
source notices (`notices.sh`, in `Contents/Resources/licenses`). It never contains
game data or a game.exe. It is signed ad hoc, not notarised. `build.sh mac` and
`mac-one` build SDL from source with the deployment target `RA2_MAC_MIN` (default
13.0), so the app runs on macOS 13 and later.

The binary release (lane P98) is `make_release.sh`: the Mac app as `RA2.app` in
`dist/RA2-mac.zip`, the Windows folder in `dist/RA2-windows-x64.zip` and the iOS
app as an unsigned `dist/RA2-ios-unsigned.ipa`, each with the notices, plus the
release notes and SHA-256 sums. It refuses a signed or provisioned iOS bundle and
any game data, and runs the asset audits (header of the script). The player guide
is `docs/PLAYING.md`.

```
cmake -S native -B build/native -G Ninja -DRA2_NATIVE_SUBSYSTEM=all -DRA2_NATIVE_LINK_CLOSURE=ON
cmake --build build/native
native/packaging/make_app.sh build/native/ra2-native build/native   # writes build/native/RA2.app
```

The Mac one-game app (Red Alert 2 and Yuri's Revenge, the toggle at the bottom left of the main
menu) is `make_app.sh --one-game <build>/ra2yr-native`, from a build configured with
`-DRA2_NATIVE_YR=ON -DRA2_NATIVE_COMBINED=ON`: `RA2YR.app` with the thin host and its two engines
(`ra2-engine.so`, `yr-engine.so`) in `Contents/MacOS`. `native/build.sh mac` and
`native/build.sh mac-one` run the whole sequence (native/README.md "Building the apps").

## How to launch

1. Double-click **RA2.app** (or drag it to Applications first). Because it is
   signed for this Mac only, the first launch of a copy from somewhere else may
   need right-click, **Open**.
2. The first time, the app asks for your Red Alert 2 folder: click
   **Choose Folder…** and pick the folder where the game is installed (the one
   with `ra2.mix` and `game.exe`). The app reads the game's files from there
   and never changes them.
3. The app needs the base Red Alert 2 `game.exe` of 4,485,392 bytes, or a copy
   of that build whose data is unchanged (for example the signed 4,489,184-byte
   `game.exe` with no-CD patches; `port/include/ra2port/game_builds.hpp`). If the
   folder has any other build, it says so (with the reason, e.g. "different data
   in .data") and lets you pick a supported `game.exe` from somewhere else (for
   example a backup); otherwise the game cannot start.
4. The game starts at its main menu. Your choice is remembered. The combined
   app (RA2YR.app, shipped as RA2.app) opens with a launcher first (lane P106:
   Red Alert 2 or Yuri's Revenge, Change Folder..., "Start directly next time");
   choose another folder there (docs/PLAYING.md section 3). RA2.app of
   `build.sh mac` (Red Alert 2 alone) has no launcher: to choose again, delete
   `~/Library/Application Support/RA2Native/settings`.

While playing:

| Keys | |
| --- | --- |
| Cmd+Return or Cmd+F (also Alt+Return) | fullscreen on and off (remembered) |
| Cmd+Q | quit (asks first once a game has started) |
| Two-finger trackpad swipe over the map | scroll the map |
| Mouse wheel, or two-finger swipe over the sidebar | scroll the sidebar |
| Two-finger click (trackpad) | right click |
| Ctrl+click | force fire |
| Ctrl+Shift+click | attack-move |
| Ctrl+Alt (Option)+click | guard (defend) |
| Alt (Option)+click | force move |
| Shift+click | add to the selection |

Map scrolling by trackpad and saving RA2.INI on Cmd+Q use two small hooks on
the game side (`ra2_native_scroll_map`, `ra2_native_save_settings`, declared
weak in `platform/sdl/host.cpp`); in a build without them the swipe scrolls
the sidebar and Cmd+Q quits without writing RA2.INI.

In fullscreen the picture keeps its shape (black bars at the sides on a wide
display) and the mouse stays inside the game, so pushing it against any screen
edge scrolls the map.

Where things are kept:

- settings: `~/Library/Application Support/RA2Native/settings`
- the game's own files it writes (RA2.INI, saved games):
  `~/Library/Application Support/RA2Native/Game`
- the log: `~/Library/Logs/RA2Native/ra2-native.log` (the session before it:
  `ra2-native.previous.log`)

If the game stops with an error, a window names the part of the game that
failed and points at the log. Parts of the game that are not rebuilt yet stop
it this way.

When another app is in front, the game pauses where it is: in a mission, a
menu or a movie, its clocks stand still (timers, the movie and its sound do not
run on) and it goes on from the same moment when you come back. A network (LAN)
game is not paused: the other players' games set its pace, as on Windows.

## LAN games

Network (LAN) play between Macs (and iPhones/iPads) on the same local network is on: the
main menu's Network button opens the LAN lobby. It works in tests (two and three games on one
Mac, thousands of frames in step); games between separate machines are still being checked.
To turn it off, quit the game and add this line to
`~/Library/Application Support/RA2Native/settings`:

    lan=0

(A test run can set `RA2_NATIVE_LAN=0` in the environment instead.) The game uses UDP ports
26300-26307 and broadcasts on the local network; up to eight games fit on one Mac or network.

What to try, two Macs on the same Wi-Fi or Ethernet network:

1. Both: Network. Each lobby lists both players by their names
   (RA2.INI [MultiPlayer] Handle, or the name typed in the lobby).
2. Mac A: New (host). Mac B: select A's game in the Games list, Join, Accept.
3. Mac A: Start Game. Both load (a progress bar per player) and play.
4. Play a few minutes with orders on both sides. An "out of sync" message or a
   player dropped at the start ("failed to make it into the game") is a bug:
   please send both Macs' logs.

The macOS firewall: when it is on (System Settings, Network, Firewall), the
first LAN game asks "Do you want the application RA2 to accept
incoming network connections?". Choose Allow; with Deny the other Mac's packets
are blocked and the lobby stays empty. Because this build is signed for local
use only, macOS may ask again after each new build of the app. With the
firewall off there is no question. (That question takes the focus from the
game; the name field keeps it when the game comes back, as on Windows. Before
Scout1223 the field took no more keys after any trip to the background.)

Not supported: Internet (Westwood Online) games (the Internet button says so), the packet
router and NAT. Games with Windows PCs running this port's Windows build are untested.

## For testing

`ra2-native --app` runs the same app mode from a terminal. Environment:
`RA2_NATIVE_SETTINGS=<file>` (another settings file), `RA2_NATIVE_SETUP=1` or
`--setup` (ask for the folder again), `RA2_NATIVE_SETUP_ANSWERS="0|<folder>|0|<game.exe>"`
(answers for the setup dialogs, in order: a button number per message, a path
per file dialog), `RA2_NATIVE_LOG_STDERR=1` (keep the terminal instead of the
log file), `RA2_NATIVE_WINDOW_DUMP=<file>` (every 2 s the rendered window as
`<file>.<n>.bmp`). Input scripts (`--input-script`) also take `quit`,
`key cmd+F` / `key alt+Return`, and `wheel DX DY [X Y]` (a trackpad swipe).
`open -n RA2.app --env NAME=value` passes them to the bundle.
`RA2_NATIVE_NSEVENT_KEYS="<ms>:<text>[;<ms>:<text>]"` posts real AppKit key
events (`<` is Backspace; `@X,Y` a left click at game pixel X, Y, moving the
pointer there) into the app's own queue at that many milliseconds after start:
the keyboard's own path (SDL key and text input) without the Accessibility
permission that system-wide keystrokes need. Example: the lobby's name field,
`RA2_NATIVE_NSEVENT_KEYS="26000:@400,170;36000:<<zq"` after Network.

Focus changes reach the game (WM_ACTIVATEAPP) once they have held for 150 ms.
A loss then also starts the host pause (Scout1247; `ra2port::request_pause`,
port/include/ra2port/win32_port.hpp): the game's next read of an empty message
queue holds it until the focus is back, its clocks stopped; the log shows
`port: pause: game held` and `game resumed after N ms`. On in the app, off in test
runs; `RA2_NATIVE_FOCUS_PAUSE=1` or `0` overrides either.
While the game is in the background with a menu shown, the window keeps the last
picture it showed in front (an inactive Windows game keeps its last frame); after
it comes back the window keeps that picture until the menu has redrawn its
buttons (at least 800 ms, at most 1.5 s). Before, the paused menu showed its
background and empty rails, without buttons or video, whenever another app was
in front (Scout1223). In a game (no menu) the picture goes on.
`RA2_NATIVE_WINDOW_DUMP_MS=<ms>` sets the window dump's period.
