// SPDX-License-Identifier: GPL-3.0-or-later
// A mod's game mode merged into a skirmish or multiplayer map (lane C16; not original behaviour): Read_Scenario_INI
// 0x00686730 (yr/fixups.json) reads the file Yr_Mod_Scenario names. The map is read through the game's own file
// class (a loose file or one inside a MIX) and handed to the port (port/src/mod_game_mode.cpp), which merges the
// mod launcher's game mode and option INIs over it into spawnmap.ini in the write folder, as Mental Omega's client
// does before it starts the game. A campaign mission, a game without a mod, or a mod without game modes reads its
// map as it is.
#include "always.h"
#include "ccfile.h"
#include "globals.h"
#include "session.h"

#include <stdlib.h>

extern "C" bool ra2port_game_modes_active(void);
extern "C" const char *ra2port_scenario_overlay(const char *name, const char *data, int size, int skirmish);

char const *Yr_Mod_Scenario(char const *fname)
{
    if (fname == NULL || Session.Type == GAME_NORMAL || !ra2port_game_modes_active()) return fname;
    CCFileClass file(fname);
    if (!file.Is_Available()) return fname;
    int size = file.Size();
    if (size <= 0) return fname;
    char *data = (char *)malloc((size_t)size);
    if (data == NULL) return fname;
    int got = file.Read(data, size);
    file.Close();
    char const *merged = got > 0 ? ra2port_scenario_overlay(fname, data, got, Session.Type == GAME_SKIRMISH) : NULL;
    free(data);
    return merged ? merged : fname;
}
