# Playing RA2

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

RA2 runs Red Alert 2 and Yuri's Revenge natively on the Mac, on Windows and on iPhone/iPad, and (built from source)
on Linux. On Linux, the Windows build also runs under Wine (section 7). RA2 includes no game data. It reads the
files of a copy of the game you own. This guide covers getting a supported copy, pointing RA2 at it on each platform,
and opening the downloads, which are not signed by Apple or Microsoft. The release is a **preview**: read the known
issues at the end.

RA2 is an unofficial, fan-made port. It is not affiliated with, endorsed by, or sponsored by Electronic Arts Inc.
"Command & Conquer" and "Red Alert" are trademarks of Electronic Arts Inc.

## 1. Get a supported copy of the game

RA2 needs the files of the **Windows** version of Red Alert 2. Yuri's Revenge, the expansion, is optional. RA2 checks
the game's `game.exe`, and `gamemd.exe` for Yuri's Revenge, and accepts only the builds below. It reads their tables
and dialogs at fixed places, and any other build would give wrong data.

| Your copy | Status |
| --- | --- |
| **Steam**: *Command & Conquer: The Ultimate Collection* (Red Alert 2 and Yuri's Revenge) | supported |
| **EA app** (formerly Origin): *The Ultimate Collection* | works: checked on a real install (Red Alert 2 1.006 signed game.exe and Yuri's Revenge 1.001 gamemd.exe, both read like the retail builds; the Windows build played both games there). |
| **Retail CD**, English, patched to **1.006** (Yuri's Revenge: patched to **1.001**) | supported |
| Retail CD, English, **not patched** (1.000 or 1.001) | refused until you install the official 1.006 patch (next section) |
| *The First Decade* collection | not checked; probably refused |
| Retail CDs in other languages (German, French, Korean, Chinese, ...) | refused: their translated dialogs make a different build |
| The 2001 Mac version of Red Alert 2 | not usable: RA2 reads the Windows game's files |

Steam and the EA app install the game only on Windows. On a Mac or an iPhone you copy the installed folder from a
Windows PC (see sections 3 and 4). On Linux, Valve's `steamcmd` can download the Steam copy's Windows files
directly (section 7). The usual install folders are:

- Steam: `C:\Program Files (x86)\Steam\steamapps\common\Command & Conquer Red Alert II`
- EA app: `C:\Program Files\EA Games\Command and Conquer Red Alert II` (older Origin installs: `C:\Program Files (x86)\Origin Games\Command and Conquer Red Alert II`)
- Retail CD: `C:\Westwood\RA2`, or the folder you chose at install

The folder you give RA2 is the one that holds `ra2.mix` and `game.exe`. If you have Yuri's Revenge, it also holds
`ra2md.mix` and `gamemd.exe`. Copy the **whole folder**: RA2 picks out the files it needs. `BINKW32.DLL` from that
folder is needed for the movies, and on iPhone/iPad the import does not go ahead without it.

## 2. Disc copies: apply the 1.006 patch

A Red Alert 2 CD installs version 1.000 or 1.001. RA2 refuses those builds, and its message asks you to install the
official 1.006 patch. To do that:

1. Install the game from the CD on a Windows PC as usual.
2. Run Westwood's official **Red Alert 2 1.006 patch** (English) on that installation. If you have Yuri's Revenge,
   also run its official **1.001 patch**. These patches were published by Westwood and EA and are still widely
   mirrored. RA2 does not include or download them.
3. Use the patched folder, as in sections 3 and 4.

Patches or "no-CD" executables made by third parties may change the data RA2 reads. RA2 then refuses the file, and
the message gives the reason. Use the official patch.

## 3. Mac and Windows: choose the game folder

RA2 opens with a short **launcher** screen before either game starts. Its background is the game's own menu
backdrop, read from your game folder (a plain dark pattern until you choose one). On the right:

- **Red Alert 2** and **Yuri's Revenge**: click one to start it. Under each, RA2 says whether that game is ready. A
  game whose files are missing from the folder is greyed out, and the missing files are named (for example,
  Yuri's Revenge without `ra2md.mix`). The game you played last is selected, so **Return** starts it.
- **Game folder**, with **Choose Folder…** (the first time) or **Change…**, and **Check Again** (for example after you
  connect the drive the folder is on).
- **Start directly next time (skip this screen)**: tick it, and from the next start RA2 opens the game you played
  last straight away, as long as its files are there (otherwise the launcher shows again, with the reason).
- **Settings Folder** opens the folder with RA2's settings file and saved games. **Quit** closes RA2.

The first time:

1. Start RA2 and click **Choose Folder…**.
2. Pick the folder that holds `ra2.mix` and `game.exe`, as in section 1.
   - Mac: copy that folder from a Windows PC to anywhere on the Mac (for example `~/Games/Red Alert 2`) or to an
     external drive, then pick it. A network share also works, but loading is slower.
   - Windows: pick the install folder itself.
3. RA2 checks the folder. If it is not a Red Alert 2 folder, it names the missing files; choose again. If
   `game.exe` (or `gamemd.exe`) is not a supported build, the launcher says so, and the game asks for a supported
   one when you start it.
4. Click **Red Alert 2** or **Yuri's Revenge**. The game starts at its main menu. To switch games later, use the
   **Play Yuri's Revenge** / **Play Red Alert 2** button at the bottom left of the main menu.

To get the launcher back after ticking **Start directly next time**: start RA2 with `--launcher`, or set
`launcher=1` in the settings file (section 3.1). Shortcuts can also pick the game and skip the launcher:
`RA2.exe --game=ra2` or `RA2.exe --game=yr` on Windows; on the Mac,
`open -a RA2 --args --game=yr` in Terminal.

RA2 never changes the game folder. Its own files are kept here:

| | Settings and saved games | Log |
| --- | --- | --- |
| Mac | `~/Library/Application Support/RA2Native` | `~/Library/Logs/RA2Native` |
| Windows | `%APPDATA%\RA2Native` | `%LOCALAPPDATA%\RA2Native\Logs` |
| Linux | `~/.config/RA2Native` (settings), `~/.local/share/RA2Native` (saved games) | `~/.local/state/RA2Native/Logs` |

### 3.1 The settings file

The file named `settings` in that folder is plain text, one `key=value` per line. You can edit it with any text
editor while RA2 is closed. Lines starting with `#` are comments and are kept. RA2 writes the file again when it
closes, keeping your comments and the order of the lines. Keys you leave out take their defaults.

| Key | Values | What it does |
| --- | --- | --- |
| `data_dir` | a folder | The game folder (Mac and Windows). The launcher's **Change…** sets it. |
| `game` | `ra2`, `yr` | The game played last: selected in the launcher, or started directly with `launcher=0`. |
| `launcher` | `1` (default), `0` | `0`: skip the launcher and start `game` directly (the launcher's tick box). |
| `game_exe`, `yr_game_exe` | a file | A supported `game.exe` / `gamemd.exe` kept elsewhere, when the one in the folder is not supported. Set when the game asks for one. |
| `fullscreen` | `0`, `1` | Fullscreen at start (also Options › Enhancements, or Cmd+Return / Alt+Return). |
| `mod` | a folder name | The mod in use (Options › Enhancements › Mod). Empty: none. |
| `lan` | `1` (default), `0` | `0` turns off the Network (LAN) button's lobby. |
| `enh_vsync`, `enh_scaling`, `enh_uisize`, `enh_mapzoom`, `enh_menufill`, `enh_queuefive`, `enh_controls`, `enh_zoomgestures`, `enh_hdvehicles` | as on the page | The rows of Options › Enhancements. Change them there; the page checks the values. |
| `install_id` | 8 hex digits | This installation's random id, made once. Leave it alone. |

Command-line options (Windows shortcuts, `open -a RA2 --args ...` on the Mac): `--game=ra2` or `--game=yr` starts
that game without the launcher; `--launcher` shows the launcher even when it is turned off; `--data-dir <folder>`
uses that game folder for this start.

## 4. iPhone and iPad: copy the game files

On iPhone and iPad, RA2 imports the game files once into its own storage. That is about 1 GB for Red Alert 2 and
about 1 GB more for Yuri's Revenge, so leave about 3 GB free. First put the game folder (section 1) somewhere the
Files app can see:

- **From a Mac, with Finder:** connect the iPhone with a cable, select it in Finder's sidebar and open the **Files**
  tab. Drag the game folder onto **RA2**. The folder then appears in the Files app under *On My iPhone › RA2*.
- **iCloud Drive:** copy the folder into iCloud Drive from a Mac or PC and wait until it has uploaded.
- **A shared folder:** in the Files app, use *Browse › ⋯ › Connect to Server* to reach a Mac or PC that shares the
  folder (SMB).
- **A USB drive** connected to the iPhone/iPad also works.

Then start RA2. Its launcher shows **Red Alert 2** and **Yuri's Revenge** greyed out until their files are there.
Tap **Import Game Files...**, go to the game folder and tap **Open**. RA2 copies what it needs and checks it. If
something is missing, it names the missing files. You can add Yuri's Revenge later in the same way (tap **Import
Game Files...** again and choose its folder). Once the import is done, you may delete the copy you made in *On My
iPhone › RA2* to free the space. RA2 keeps its own copy. Then tap the game to play.

**Start directly next time** on the launcher opens the game you played last straight away from then on. **Exit Game**
in the game's main menu brings the launcher back (on iPhone/iPad RA2 does not close itself).

Saved games and `RA2.INI` are in *On My iPhone › RA2 › Game*, so you can move saves between the Mac and the iPhone.

### Installing the unsigned .ipa (sideloading)

A step-by-step guide (Sideloadly or AltStore, first launch, renewals every 7 days, troubleshooting) is in
[INSTALL-iOS.md](INSTALL-iOS.md). In short:

The iOS download, `RA2-ios-unsigned.ipa`, is not signed. Apple allows such apps only once you sign them with your own
Apple ID. A free Apple ID is enough. You need **iOS 17 or later**.

1. On a Mac or PC, install a sideloading tool that signs with your Apple ID, such as Sideloadly or AltStore.
2. Connect the iPhone/iPad, open `RA2-ios-unsigned.ipa` in the tool, and sign in with your Apple ID when it asks.
   The tool signs the app for your device and installs it.
3. On the device, turn on **Settings › Privacy & Security › Developer Mode** if it asks (the device restarts). Then
   trust your Apple ID under **Settings › General › VPN & Device Management**.
4. With a **free** Apple ID the signature lasts **7 days**. After that RA2 will not open until you sign and install
   it again with the same tool and Apple ID. A free Apple ID can have at most three such apps at a time. Re-install
   over the existing app; do not delete it first. Deleting the app deletes its imported files and saved games.

## 5. Opening RA2 on the Mac

RA2 needs a Mac with Apple silicon (M1 or later) and **macOS 13 Ventura or later**. It is not notarised by Apple. To
open it the first time:

1. Unzip `RA2-mac.zip` and move **RA2.app** to Applications. Double-click it.
2. macOS says it cannot verify the app. Click **Done**.
3. Open **System Settings › Privacy & Security**. Scroll down to the message about RA2 being blocked, click
   **Open Anyway**, and confirm with your password.

You only need to do this once. On macOS 15 and later, Control-click › Open no longer skips this check. (Advanced:
`xattr -dr com.apple.quarantine /Applications/RA2.app` in Terminal does the same.) The first time you open a LAN
game with the firewall on, macOS asks whether RA2 may accept incoming connections. Choose **Allow**.

## 6. Opening RA2 on Windows

RA2 needs 64-bit **Windows 10 or later**.

1. Extract all of `RA2-windows-x64.zip`. Do not run it from inside the zip. Keep `RA2.exe`, the two
   `*-engine.dll` files and `SDL3.dll` together in the `RA2` folder.
2. Double-click `RA2.exe`. Windows SmartScreen may say "Windows protected your PC", because the program is not
   signed. Click **More info**, then **Run anyway**.
3. If Windows Firewall asks about network access the first time you open a LAN game, allow it on private networks.

## 7. Opening RA2 on Linux

There are two ways to play on Linux: the native build, from source, and the Windows download under Wine.

### The native Linux build

RA2 built for 64-bit **Linux on x86_64**, with no Wine and no emulation. It is built from source; the packages and
steps are in `docs/linux-port-notes.md` (Building). **The Linux build is built and tested by contributors. The
maintainer has not tested it.** In the automated checks it reaches the main menu, plays skirmishes and a two-player
LAN game, and saves and loads games. Red Alert 2 saves have gone both ways between Linux and the Mac and Windows
versions, and Yuri's Revenge saves between Linux and the Mac. Some Yuri's Revenge checks still fail on Linux
(`docs/linux-port-notes.md`, Known issues).

```
./build.sh linux
./build/linux/ra2-native --data-dir "<your game folder>"
```

- The game folder is the one section 1 describes. Its `BINKW32.DLL` is needed for the movies; without it the movies
  stay black.
- The game runs at the resolution picked in its options, as on Windows. In a window or screen of another shape, it
  shows that resolution with black bars. `RA2_NATIVE_WIDESCREEN=1` makes the resolution follow the window instead.
- Started from a terminal, RA2 needs `--data-dir` each time, and it writes its INI files and saved games into the
  game folder. Add `--app` to run it as the app does on the Mac, the same as starting it from the desktop (not from a
  terminal): its own files then go in the folders the table in section 3 lists, and it never writes into your game
  folder. Without `--data-dir`, the app asks for the game folder the first time, as in section 3. That first-run
  prompt has not been tried on Linux yet.

### The Windows build under Wine

**Get the game files.** If you own the Steam copy, Valve's `steamcmd` downloads its Windows files on Linux, with no
Windows PC. Some distributions package it, and Valve also offers it as a download. Replace `YOUR_NAME`
with your Steam user name:

```
steamcmd +@sSteamCmdForcePlatformType windows +force_install_dir ~/Games/RA2-Steam +login YOUR_NAME +app_update 2229850 validate +quit
```

`2229850` is *Command & Conquer Red Alert 2 and Yuri's Revenge*, and `@sSteamCmdForcePlatformType windows` asks for
the Windows files. It asks for your password, and Steam Guard asks you to confirm the login. The download is about
2 GB. Copying the folder from a Windows PC (section 1) works too.

**Start RA2.**

1. Install Wine from your distribution.
2. Extract all of `RA2-windows-x64.zip`, as in section 6.
3. In a terminal, go to the `RA2` folder and start RA2 with the game folder. Wine shows your Linux files as drive
   `Z:`, so write the folder as a Windows path:

```
wine RA2.exe --data-dir 'Z:\home\YOUR_LINUX_NAME\Games\RA2-Steam'
```

RA2 keeps its settings, saved games and log inside the Wine prefix (`~/.wine` unless you set `WINEPREFIX`), under
`drive_c/users/<your Linux name>/AppData`: `Roaming/RA2Native` and `Local/RA2Native/Logs`.

This was checked with Wine 11.23 and the Steam copy: RA2 started and reached the main menu. Playing a whole game
under Wine on Linux, and Steam's Proton, have not been checked yet.

## 8. Known issues in this preview

- **No internet play.** Westwood Online is gone, and its button is disabled. The packet router and NAT are not
  supported either.
- **LAN play** works between several copies on one Mac in tests. Games between separate machines, and between the
  Mac, Windows and iPhone/iPad versions, have not been checked yet. On iPhone/iPad, finding LAN games may not work
  with a free sideloading signature, because Apple's multicast permission cannot be granted that way.
- **Some parts of the game still run reconstructed code** that is not yet the original's exact logic, so behaviour
  can differ in small ways. Areas include reinforcements, the drop-ship screen, the score screen, AI base placement,
  some weapon and explosion damage, and infantry steps. Yuri's Revenge has more of these than Red Alert 2.
- **Campaigns:** all 24 Red Alert 2 missions have been won in automated replays. For Yuri's Revenge, 9 of 14 have:
  Allied 1, 3, 4 and 5, and Soviet 1, 2, 3, 6 and 7. The other five have not been proven yet. They are not known to
  be broken.
- **Yuri's Revenge is more of a preview than Red Alert 2,** for the reasons above.
- **Movies** need `BINKW32.DLL` in the game folder. Without it they play black on Mac, Windows and Linux.
- **Windows** was tested under Wine and once on a real PC. High-DPI screens and fullscreen have had little testing.
- **Linux** (the native build) is built and tested by contributors, not by the maintainer. The automated checks run
  it through the menus, skirmishes and a two-player LAN game, with sound. Red Alert 2 saves have gone both ways
  between Linux and the Mac and Windows versions, and saves made by the original game load on Linux. Yuri's Revenge
  saves have gone both ways between Linux and the Mac, but not yet between Linux and Windows. Some Yuri's Revenge
  checks still fail on Linux (`docs/linux-port-notes.md`, Known issues). A firewall that drops incoming UDP (ufw's
  default on some distributions) hides LAN games from each other. A run started from a script or over a remote
  session should set `RA2_NATIVE_IGNORE_FOCUS=1`.
- **iPhone/iPad:** the first start needs about 2 GB of game files copied onto the device. The import shows no
  progress while it copies: wait for the launcher to come back.
- **Mac:** on very long loads the pointer may show the spinning wheel for a moment. A game folder on a slow network
  share makes loading slow.
- Bugs found by players that no test reaches yet are listed in the source repository (`docs/regressions.md`).

If the game stops with an error, a message names the part that failed and offers to show the log (paths in
section 3). Please include the log when you report a problem at https://github.com/meastes/redalert2-modern/issues.
