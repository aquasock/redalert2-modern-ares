// SPDX-License-Identifier: GPL-3.0-or-later
// Mods in the app (lane C16, mod support level 3): platform/sdl/mod_import.cpp.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace mods {
// Unpacks each <name>.zip, and <name>.rar (RAR4, RAR5: libarchive), in mods_dir into mods_dir/<name>
// unless that folder exists (Apple platforms; zlib). The archive is left where it is. Returns how many
// were unpacked.
int import_zips(const std::string &mods_dir);
// The mod's mod.ini [Mod] Name= and Description= (each left as it is when absent); false without one.
bool manifest(const std::string &mod_dir, std::string *name, std::string *description);
// A map pack's folder made one the game reads (Options > Enhancements > Mod settings): the game lists maps only at the top of a
// folder, so archives inside it (a .zip, or a WinZip self-extracting .exe such as Westwood's official
// packs: read as a zip, never run) are unpacked, and every map file (.mmx, .yro, .mpr, .yrm, .map) found
// in a subfolder or an archive is moved up to the top. An archive done is not unpacked again (a
// ".unpacked-<name>" marker). Returns how many map files were moved up.
int gather_map_pack(const std::string &pack_dir);
// Whether the mod is made for Ares (the Yuri's Revenge engine extension; the ares/ subproject): mod.ini
// [Mod] Requires= naming Ares, or Ares=yes, or Ares's own files in the folder (Ares.dll, Syringe.exe:
// a mod packaged for Windows, Mental Omega for one). Such a mod breaks without Ares: it always runs with Ares, and a
// Yuri's Revenge without Ares does not add, list or run it (main.cpp).
bool needs_ares(const std::string &mod_dir);
// The mod's file renames: mod.ini [Renames] <pattern>=<replacement> (ra2port::set_mod_renames).
std::vector<std::pair<std::string, std::string>> renames(const std::string &mod_dir);
// The archive a file is taken from: mod.ini [Sources] <file>=<archive> (ra2port::set_mod_sources). Mental Omega's
// expandmo97.mix replaces its menu title movie with a "launched incorrectly" banner (its launcher skips the menus,
// which this app shows): RA2TS_L.BIK=expandmo96.mix keeps its own.
std::vector<std::pair<std::string, std::string>> sources(const std::string &mod_dir);
// String table labels the mod sets: mod.ini [Strings] <label>=<text> (UTF-8), over the game's and the mod's tables
// (ra2port::set_mod_strings; with Ares, whose loader applies them). Mental Omega empties GUI:MainMenu, the sub-menus'
// way back (its launcher never shows the menus): GUI:MainMenu=Main Menu. An empty text is kept.
std::vector<std::pair<std::string, std::string>> strings(const std::string &mod_dir);
// mod.ini [Mod] SkipStartup=yes: no EA/Westwood logo, install intro or "Loading..." start-up screen, as the CnCNet
// spawner a mod's launcher starts the game with (its cncnet5.dll patches those three calls in Init_Game, 0x52C5EE,
// 0x52C5F3 and 0x52CB69, to return at once). Mental Omega's tables give that screen a "launched incorrectly" text
// the spawner never lets show (ra2port::set_mod_skip_startup).
bool skips_startup(const std::string &mod_dir);
// Which game the mod is for, so each game's Mod list shows only its own: 'y' Yuri's Revenge, 'r' Red Alert 2, 0 not
// known (listed in both). mod.ini [Mod] Game= (YR / Yuri / RA2 / RedAlert2) when set; else the files at its top:
// Yuri's Revenge's own (gamemd.exe, ra2md.*, a name ending md.ini or md.mix such as rulesmd.ini or expandmd01.mix,
// or Ares's Ares.dll / Syringe.exe, Ares being for Yuri's Revenge only; or a mod.ini that needs Ares or renames such a
// file) before Red Alert 2's (game.exe, ra2.mix, rules.ini, art.ini, ai.ini, expandNN.mix).
char game(const std::string &mod_dir);
}
