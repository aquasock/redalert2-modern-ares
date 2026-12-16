// SPDX-License-Identifier: GPL-3.0-or-later
// The RA2 game's hooks the shared host and port call (platform/sdl/main.cpp,
// port/src/user32.cpp), for yr-native (lanes Y1, Y2). The YR globals' table is generated
// (yr/tools/yr_data.py); there are no RA2 self-tests here.
#include <stdint.h>
#if defined(__linux__)
#include <dlfcn.h>
#include <stdlib.h>
#elif !defined(__MINGW32__)
#include <mach-o/getsect.h>
#include <dlfcn.h>
#endif
#include <stdio.h>
extern "C" {
// The game this process runs, for the port (original_image.cpp: gamemd.exe and its build check).
int ra2port_game_yr(void) { return 1; }
int ra2_native_draw_selftest(void) { return 2; }
int ra2_native_vqa_selftest(void) { return 2; }
// The launcher handshake (main.cpp: the native game is its own launcher). YR's names are the
// strings its CopyProtection code passes (IsLauncherRunning 0x0049F5C0, NotifyLauncher 0x0049F620,
// CheckProtectedData 0x0049F7A0); the symbols keep the RA2 host's names. `extern`: a const
// definition has internal linkage otherwise, and the link closure would make zero holes for them.
extern const char launch_mutex_name_007d515c[] = "48BC11BD-C4D7-466b-8A31-C6ABBAD47B3E";
}
extern const char launcher_event_007d51f0[] = "D6E7FC97-64F9-4d28-B52C-754EDF721C6F";
extern const char launcher_expected_message_007d52b8[] = "UIDATA,3DDATA,MAPS";
// After the port has filled the YR globals from gamemd.exe (main.cpp, before WinMain): the YR
// units' static initialisers, which defer_initializers.py took out of dyld's list, in link order
// (the units' order), as the original's _initterm ran them with its data in place.
void yr_construct_globals();   // yr_globals.cpp

#ifdef __MINGW32__
// The x86_64 Windows build (lane Y13): defer_initializers.py renamed the units' .ctors sections
// .yrini$m; lld groups them in link order between these two markers.
typedef void (*YrInitialiser)(void);
__attribute__((section(".yrini$a"), used)) static YrInitialiser yr_init_first = 0;
__attribute__((section(".yrini$z"), used)) static YrInitialiser yr_init_last = 0;

void ra2_native_original_records()
{
    yr_construct_globals();
    unsigned long count = 0;
    // The bounds through volatile pointers: the compiler may not reason about two objects' order.
    YrInitialiser *volatile first = &yr_init_first;
    YrInitialiser *volatile last = &yr_init_last;
    for (YrInitialiser *p = first + 1; p < last; ++p) {
        if (*p) {
            (*p)();
            ++count;
        }
    }
    fprintf(stderr, "yr-native: %lu static initialisers run after the original data\n", count);
}
#elif defined(__linux__)
// The x86_64 Linux build (lane L8, as rb_host_glue.cpp's lane L5): defer_initializers.py renamed the
// units' .init_array sections yr_init_func (plain data: the loader leaves them alone); lld lays them
// out in link order and marks the list's ends with __start_yr_init_func and __stop_yr_init_func.
// Weak, so a link with no section still resolves (no bounds, no list); hidden, so each image walks
// its own: yr-native's, or the yr-engine shared object's in the combined app (lane Y5).
typedef void (*YrInitialiser)(void);
extern "C" {
extern YrInitialiser __start_yr_init_func[] __attribute__((weak, visibility("hidden")));
extern YrInitialiser __stop_yr_init_func[] __attribute__((weak, visibility("hidden")));
}

void ra2_native_original_records()
{
    yr_construct_globals();
    YrInitialiser *volatile first = __start_yr_init_func;   // through volatile, as the Windows bounds
    YrInitialiser *volatile last = __stop_yr_init_func;
    unsigned long count = 0;
    bool trace = getenv("RA2_NATIVE_INIT_TRACE") != nullptr;
    for (YrInitialiser *p = first; p && p < last; ++p) {
        if (!*p) continue;
        if (trace) {
            Dl_info at = {};
            dladdr((const void *)*p, &at);
            fprintf(stderr, "yr-native: initialiser %lu %s\n", count, at.dli_sname ? at.dli_sname : "?");
        }
        (*p)();
        ++count;
    }
    fprintf(stderr, "yr-native: %lu static initialisers run after the original data\n", count);
}
#else
void ra2_native_original_records()
{
    yr_construct_globals();
    unsigned long size = 0;
    // This image's list: the executable's, or the yr-engine bundle's in the combined app (lane Y5).
    Dl_info self = {};
    dladdr((const void *)&ra2_native_original_records, &self);
    const struct mach_header_64 *image = (const struct mach_header_64 *)self.dli_fbase;
    uint8_t *start = getsectiondata(image, "__DATA", "__yr_init_func", &size);
    typedef void (*Initialiser)(void);
    Initialiser *list = (Initialiser *)start;
    unsigned long count = size / sizeof(Initialiser);
    for (unsigned long i = 0; i < count; ++i) list[i]();
    fprintf(stderr, "yr-native: %lu static initialisers run after the original data\n", count);
}
#endif
