// SPDX-License-Identifier: GPL-3.0-or-later
// A mod's game modes and lobby options (port/src/mod_game_mode.cpp), for the Mod settings page and the host: what a
// mod offers (read from its folder, without the game running) and the player's choice the game merges.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace ra2port {

struct GameModeInfo {
    std::string name;    // as the maps list names it ([GameModes] n=<name>; what the settings keep)
    std::string label;   // its UIName= when set, else the name
    // The options the mode forces (its ForcedOptions= section), control name -> value, for the options listed.
    std::vector<std::pair<std::string, std::string>> forced;
};
struct GameOptionInfo {
    std::string name;              // the control (chkNavalCombat, cmbSuperweapons)
    std::string label;             // the lobby's text (Text=, else OptionName=, else the drop-down's label)
    std::string tooltip;           // ToolTip=
    bool checkbox = true;          // a check box (else a drop-down)
    std::vector<std::string> items;   // a drop-down's item labels (ItemLabels=, else Items=)
    std::string def;               // "true"/"false", or the drop-down's default index
};
struct GameModesInfo {
    std::vector<GameModeInfo> modes;       // empty: the mod has no game modes
    std::vector<GameOptionInfo> options;   // only those that change the map (CustomIniPath=, DataWriteMode=MapCode)
};
// The modes and skirmish options of the mod in mod_folder (a host path), as its client's files or mod.ini
// [Game Modes] give them. Reads three small INI files; nothing is cached.
GameModesInfo game_modes(const std::string &mod_folder);
// The player's choice for the running mod (the settings' mode_yr:<mod> and options_yr:<mod>): the mode ("" its
// default) and options as "chkX=true,cmbY=2". RA2_NATIVE_GAME_MODE / RA2_NATIVE_GAME_OPTIONS still win.
void set_game_mode_choice(const std::string &mode, const std::string &options);

}  // namespace ra2port
