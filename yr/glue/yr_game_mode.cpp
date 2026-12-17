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

#include <stdio.h>
#include <stdlib.h>

extern "C" bool ra2port_game_modes_active(void);
extern "C" const char *ra2port_scenario_overlay(const char *name, const char *data, int size, int skirmish,
                                                 int sw_allowed);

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
    char const *merged = got > 0 ? ra2port_scenario_overlay(fname, data, got, Session.Type == GAME_SKIRMISH,
                                                              Session.Options.SWAllowed) : NULL;
    free(data);
    return merged ? merged : fname;
}

// The mod's maps in the skirmish and multiplayer list (lane C16; not original behaviour), at the end of
// Read_Scenario_Descriptions 0x00699980 (yr/fixups.json). With a mod running: a listed map the game cannot read is
// dropped (a mod's maps MIX that replaces the stock one, as Red Resurrection's mapsmd03.mix, leaves the stock
// MISSIONSMD.PKT naming maps it lacks: the first of them stopped a skirmish with "unable to read scenario"), then
// the maps of the mod's CnCNet client (port/src/mod_game_mode.cpp ra2port_mod_map) are added. A mod whose client
// has a maps list gets only those maps (the game's own list is dropped first, as its client offers only its own);
// each read as a .yrm is (its [Basic] game modes, name and players; the maps list's description wins).
extern "C" bool ra2port_mod_map(int index, char *file, int file_size, char *description, int desc_size, int *min_players,
                                int *max_players);
extern "C" const char *ra2port_mod_dir_c(void);
void __fastcall Read_Map_Header(char const *filename, wchar_t *description, char *digest, char *game_modes, bool *official,
                                int *min_players, int *max_players);

namespace {
char const *Base_Name(char const *path)
{
    char const *base = path;
    for (char const *p = path; *p; ++p) if (*p == '\\' || *p == '/') base = p + 1;
    return base;
}
}

void Yr_Mod_Add_Maps(DynamicVectorClass<MultiMission *> &scenarios)
{
    if (ra2port_mod_dir_c() == NULL) return;
    // A mod with a client maps list offers only the client's maps, as its client does: the game's own list (its
    // MISSIONSMD.PKT, .yro and .yrm maps, which such mods often leave pointing at maps they replaced) is dropped.
    {
        char probe_file[260], probe_text[16];
        int probe_min = 0, probe_max = 0;
        if (ra2port_mod_map(0, probe_file, sizeof(probe_file), probe_text, sizeof(probe_text), &probe_min, &probe_max)) {
            int count = scenarios.Count();
            for (int i = 0; i < count; ++i) delete scenarios[i];
            scenarios.Clear();
            if (count) fprintf(stderr, "mod: the game's %d listed maps left out: the mod's client maps list is used instead\n", count);
        }
    }
    int dropped = 0;
    for (int i = scenarios.Count() - 1; i >= 0; --i) {
        MultiMission *m = scenarios[i];
        if (m == NULL) continue;
        char const *name = m->Get_Filename();
        if (name == NULL || *name == '\0' || !stricmp(name, "RandMap.Sed")) continue;
        if (CCFileClass(name).Is_Available()) continue;
        if (dropped < 8) fprintf(stderr, "mod: map %s is listed but missing: left out of the map list\n", name);
        ++dropped;
        scenarios.Delete_Index(i);
        delete m;
    }
    if (dropped) fprintf(stderr, "mod: %d listed maps missing, left out\n", dropped);
    int added = 0;
    char file[260], text[128];
    for (int index = 0; ; ++index) {
        int min_players = 2, max_players = 8;
        if (!ra2port_mod_map(index, file, sizeof(file), text, sizeof(text), &min_players, &max_players)) break;
        bool dup = false;
        for (int i = 0; i < scenarios.Count() && !dup; ++i)
            if (scenarios[i] && !stricmp(scenarios[i]->Get_Filename(), file)) dup = true;
        if (dup) continue;
        wchar_t description[64];
        char digest[32] = "No Digest", modes[256] = "";
        bool official = false;
        int map_min = min_players, map_max = max_players;
        description[0] = L'\0';
        Read_Map_Header(file, description, digest, modes, &official, &map_min, &map_max);
        if (text[0] != '\0') {
            size_t n = 0;
            for (; text[n] != '\0' && n + 1 < sizeof(description) / sizeof(description[0]); ++n) description[n] = (wchar_t)(unsigned char)text[n];
            description[n] = L'\0';
        }
        if (description[0] == L'\0') {
            size_t n = 0;
            char const *base = Base_Name(file);
            for (; base[n] != '\0' && n + 1 < sizeof(description) / sizeof(description[0]); ++n) description[n] = (wchar_t)(unsigned char)base[n];
            description[n] = L'\0';
        }
        scenarios.Add(new MultiMission(file, description, digest, official, modes, min_players, max_players));
        ++added;
    }
    if (added) fprintf(stderr, "mod: %d client maps added to the map list (%d in all)\n", added, scenarios.Count());
}
