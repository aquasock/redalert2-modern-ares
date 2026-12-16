// SPDX-License-Identifier: GPL-3.0-or-later
// mod-import-check <Mods folder>: runs the app's mod import (platform/sdl/mod_import.cpp, mods::import_zips) on a
// folder and prints how many archives it unpacked. Driven by tests/mod_import.py; native test code, not game code.
#include <stdio.h>

#include "../platform/sdl/mod_import.hpp"

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: mod-import-check <Mods folder>\n");
        return 64;
    }
    printf("%d\n", mods::import_zips(argv[1]));
    return 0;
}
