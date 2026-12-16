# Installing RA2 on iPhone or iPad

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

RA2 isn't on the App Store. You install it yourself ("sideloading") from the release download, signed with your own
Apple ID. This takes about 15 minutes the first time.

RA2 is an unofficial, fan-made port. It is not affiliated with, endorsed by, or sponsored by Electronic Arts Inc.
No game data is included: you need your own copy of Red Alert 2 (Yuri's Revenge is optional).

## What you need

- An **iPhone or iPad on iOS 17 or later**, with about **3 GB free**.
- A **Mac or Windows PC** and a USB cable for the device. This is needed for the install and for renewals.
- A free **Apple ID**. A paid Apple Developer account also works and lasts longer (see step 6).
- **Your own copy of the game:** the Steam or EA app *Command & Conquer: The Ultimate Collection*, or the retail
  discs patched to 1.006. The game installs on Windows; you copy its folder to the iPhone in step 4. See
  [PLAYING.md, section 1](PLAYING.md#1-get-a-supported-copy-of-the-game) for details.
- The download **`RA2-ios-unsigned.ipa`** from the
  [latest release](https://github.com/meastes/redalert2-modern/releases).

## 1. Install a sideloading tool on your computer

Use one of these free tools. Both work on Mac and Windows:

- **[Sideloadly](https://sideloadly.io)**: the simplest; installs straight over the cable.
- **[AltStore](https://altstore.io)**: also refreshes apps over Wi-Fi while AltServer runs on your computer.

On Windows, both also need Apple's iTunes and iCloud installed from Apple's website (not the Microsoft Store
versions). The tools' own pages explain this.

## 2. Install the app

1. Connect the iPhone or iPad with the cable. Unlock it, and tap **Trust** if it asks about the computer.
2. **Sideloadly:** drag `RA2-ios-unsigned.ipa` into the window, enter your Apple ID, then click **Start**.
   **AltStore:** install AltStore on the device first, following its guide. Then open the `.ipa` from AltStore's
   **My Apps** tab (the **+** button).
3. Sign in with your Apple ID when asked. The tool signs RA2 for your device only and installs it.

## 3. Allow the app to run

The first time, iOS asks you to confirm that you trust apps signed with your Apple ID:

1. **Settings › Privacy & Security › Developer Mode**: turn it on, and let the device restart. Then confirm
   **Turn On** after the restart.
2. **Settings › General › VPN & Device Management**: tap your Apple ID under *Developer App*, then **Trust**.

The RA2 icon on the home screen now opens.

## 4. Copy the game folder to the device

Copy the folder of your installed game, the one with `game.exe` and the `.mix` files, somewhere the Files app can
reach. Pick whichever is easiest:

- **From a Mac with Finder:** connect the device, select it in Finder's sidebar, open the **Files** tab and drag
  the game folder onto **RA2**. It appears in the Files app under *On My iPhone › RA2*.
- **iCloud Drive:** copy the folder into iCloud Drive and wait for it to upload.
- **A network share:** in the Files app, choose **Browse › ⋯ › Connect to Server** to reach a computer sharing the
  folder.
- **A USB drive** plugged into the device.

## 5. First launch: import the game

Open RA2. It starts with a launcher: **Red Alert 2** and **Yuri's Revenge**, greyed out until their files are
imported, and **Import Game Files...**. Tap **Import Game Files...**, go to the game folder and tap **Open**. RA2
copies what it needs, about 1 GB for Red Alert 2 and about 1 GB more for Yuri's Revenge, and checks the files. The
copy shows no progress: wait until the launcher shows the games as **Ready**. If something is missing, it says which
files. You can add Yuri's Revenge later the same way. Then tap a game to play.

Once the import has finished, you can delete the copy you made in step 4 to free the space; RA2 keeps its own.

Tick **Start directly next time** to skip the launcher and open the game you played last. **Exit Game** in the
game's main menu always brings the launcher back.

## 6. Every 7 days: renew the signature

With a **free** Apple ID the signature lasts **7 days**. After that RA2 won't open until it's signed again. Your
saves and imported game files are kept.

- **Sideloadly:** connect the device and install the same `.ipa` again, over the existing app.
- **AltStore:** open AltStore and tap **Refresh All**, with AltServer running on your computer on the same Wi-Fi.

With a free Apple ID you can have at most three sideloaded apps at once. A paid Apple Developer account
(US$99 a year) signs for a year instead of 7 days.

**Don't delete the app to renew it:** deleting RA2 deletes its imported game files and saved games.

## Updating to a new release

Download the new `RA2-ios-unsigned.ipa` and install it exactly as in step 2, over the existing app. Your saves and
imported files are kept.

## Saves and settings

Saved games and `RA2.INI` are in the Files app under *On My iPhone › RA2 › Game*. You can copy them to or from a Mac
or PC to carry a campaign between devices.

## Troubleshooting

- **"Untrusted Developer" or the app won't open:** repeat step 3, or renew the signature (step 6).
- **"Unable to install" or "Maximum number of apps":** a free Apple ID allows three sideloaded apps. Remove another
  sideloaded app, or use a paid account.
- **RA2 says the game files are unsupported:** use the Steam or EA app Ultimate Collection, or patch disc copies to
  1.006 (see [PLAYING.md](PLAYING.md)).
- **The Developer Mode option is missing:** it appears only after you try to open a sideloaded app once. Install RA2
  first (step 2), tap its icon, then look again.

Problems not covered here: please report them at
[github.com/meastes/redalert2-modern/issues](https://github.com/meastes/redalert2-modern/issues), with your device,
iOS version and what happened.
