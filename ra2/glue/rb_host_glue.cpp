// SPDX-License-Identifier: GPL-3.0-or-later
// The RA2 game's hooks the shared host calls (platform/sdl/main.cpp), for the game
// on the rebuild tree (from redalert2-decomp's branch ports-on-rebuild, lane P2). Compiled by ra2/ra2.cmake
// beside the generated units; not appended to any unit.
//
// After the port has filled the initialised globals from game.exe (main.cpp, before WinMain): the
// units' static initialisers, which native/yr/tools/defer_initializers.py moved out of dyld's list
// into __DATA,__rb_init_func, in link order (the units' order: the original _initterm order,
// native/rb/data/initterm.json), as the original's _initterm ran them with its data in place.
// The same mechanism as yr-native's (native/yr/glue/yr_host_glue.cpp).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef __MINGW32__
// The x86_64 Windows build (lane P13, as yr_host_glue.cpp's): defer_initializers.py --coff-section .rbini$m renamed the
// units' .ctors sections; lld groups them in link order between these two markers (sorted by the part after the $).
typedef void (*RbInitialiser)(void);
__attribute__((section(".rbini$a"), used)) static RbInitialiser rb_init_first = 0;
__attribute__((section(".rbini$z"), used)) static RbInitialiser rb_init_last = 0;

void ra2_native_original_records()
{
    unsigned long count = 0;
    RbInitialiser *volatile first = &rb_init_first;   // through volatile: the compiler may not reason about two objects' order
    RbInitialiser *volatile last = &rb_init_last;
    for (RbInitialiser *p = first + 1; p < last; ++p) {
        if (*p) {
            (*p)();
            ++count;
        }
    }
    fprintf(stderr, "ra2-native: %lu static initialisers run after the original data\n", count);
}
#elif defined(__linux__)
// The x86_64 Linux build (lane L5): defer_initializers.py renamed the units' .init_array sections
// rb_init_func (plain data, so the loader leaves them alone); lld lays them out in link order and
// marks the list's ends with __start_rb_init_func and __stop_rb_init_func. Weak, so a link without
// the units (no section, no bounds) still resolves; hidden, so each image walks its own list.
#include <dlfcn.h>

typedef void (*RbInitialiser)(void);
extern "C" {
extern RbInitialiser __start_rb_init_func[] __attribute__((weak, visibility("hidden")));
extern RbInitialiser __stop_rb_init_func[] __attribute__((weak, visibility("hidden")));
}

void ra2_native_original_records()
{
    RbInitialiser *volatile first = __start_rb_init_func;   // through volatile, as the Windows bounds
    RbInitialiser *volatile last = __stop_rb_init_func;
    unsigned long count = 0;
    bool trace = getenv("RA2_NATIVE_INIT_TRACE") != nullptr;
    for (RbInitialiser *p = first; p && p < last; ++p) {
        if (!*p) continue;
        if (trace) {
            Dl_info at = {};
            dladdr((const void *)*p, &at);
            fprintf(stderr, "ra2-native: initialiser %lu %s\n", count, at.dli_sname ? at.dli_sname : "?");
        }
        (*p)();
        ++count;
    }
    fprintf(stderr, "ra2-native: %lu static initialisers run after the original data\n", count);
}
#else
#include <dlfcn.h>
#include <mach-o/getsect.h>

void ra2_native_original_records()
{
    unsigned long size = 0;
    Dl_info self = {};
    dladdr((const void *)&ra2_native_original_records, &self);
    const struct mach_header_64 *image = (const struct mach_header_64 *)self.dli_fbase;
    uint8_t *start = getsectiondata(image, "__DATA", "__rb_init_func", &size);
    typedef void (*Initialiser)(void);
    Initialiser *list = (Initialiser *)start;
    unsigned long count = size / sizeof(Initialiser);
    bool trace = getenv("RA2_NATIVE_INIT_TRACE") != nullptr;
    for (unsigned long i = 0; i < count; ++i) {
        if (trace) {
            Dl_info at = {};
            dladdr((const void *)list[i], &at);
            fprintf(stderr, "ra2-native: initialiser %lu %s\n", i, at.dli_sname ? at.dli_sname : "?");
        }
        list[i]();
    }
    fprintf(stderr, "ra2-native: %lu static initialisers run after the original data\n", count);
}
#endif
