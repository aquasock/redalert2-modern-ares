// SPDX-License-Identifier: GPL-3.0-or-later
// The combined app's launcher (lane P106, issue #9): a screen before either game starts, in the thin
// host (yr/combined/one_game.cpp), drawn with SDL's renderer and its built-in 8x8 text, so it is the
// same code on the Mac, Windows and iOS. It shows Red Alert 2 and Yuri's Revenge (a game whose files
// are missing greyed, with the reason), the game folder (Change, Check Again; iOS: Import Game Files),
// "Start the game directly next time" (the settings' launcher=0) and the settings folder.
#pragma once
#include <string>

struct SDL_Window;

namespace launcher {

struct Settings {
    std::string (*get)(const char *key);
    void (*set)(const char *key, const char *value);
};

struct Choice {
    int game = -1;                 // RA2_ENGINE_RA2 or RA2_ENGINE_YR; -1: the player quit
    SDL_Window *window = nullptr;  // the launcher's window, kept for the game (its renderer gone)
    bool folder_changed = false;   // a new game folder was saved (data_dir), to be used over --data-dir
    std::string data_dir;
};

// The game a start may go to without the launcher (launcher=0 in the settings): its files are there
// (Mac/Windows: the folder and its MIX files; iOS: the imported MIX files). The cheap check only.
bool game_ready(int game, std::string const &data_dir);

// The launcher. preferred: the game chosen last (the default button); data_dir: the folder the app
// would use (--data-dir, RA2_DATA_DIR, else the settings' data_dir; ignored on iOS, which imports).
// settings_path: shown and opened by "Settings Folder". Runs until a game is chosen or the player quits.
// window: the window to draw in (iOS: the one a game ended in, lane P106), or null for a new one.
Choice run(int preferred, std::string const &data_dir, Settings const &settings, std::string const &settings_path,
           SDL_Window *window = nullptr);

}  // namespace launcher
