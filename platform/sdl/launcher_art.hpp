// SPDX-License-Identifier: GPL-3.0-or-later
// The launcher's backdrop (lane P106 round 2): the game's own shell backdrop, the picture its menus show behind
// their dialogs (MNSCRNL.SHP with SHELL.PAL, Art_Dialog_Back and ShellPalette in the rebuild's txtlabel2.cpp), read
// at run time from the player's ra2.mix. Nothing of it is in this repository or the app.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

namespace launcher_art {

struct Image {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;     // w * h * 4, opaque
};

// The backdrop from the game folder (any case for ra2.mix), its steel frame cropped off; false and why not.
bool load_backdrop(std::string const &game_dir, Image &out, std::string &why);

}  // namespace launcher_art
