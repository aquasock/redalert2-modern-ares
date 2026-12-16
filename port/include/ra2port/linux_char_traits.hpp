// SPDX-License-Identifier: GPL-3.0-or-later
// x86_64 Linux (lane L1): std::basic_string<unsigned short> (storage.cpp's UTF-16 names) needs the generic
// character traits that libc++ removed (macOS's libc++ still supplies them). The Windows build's copy is in
// platform/win/port_compat.h; cmake/linux.cmake force-includes this one into the port.
#pragma once
#include <string.h>
#include <string>
namespace std {
template <> struct char_traits<unsigned short> {
    typedef unsigned short char_type;
    typedef unsigned int int_type;
    typedef streamoff off_type;
    typedef u16streampos pos_type;
    typedef mbstate_t state_type;
    static inline void assign(char_type &a, const char_type &b) noexcept { a = b; }
    static inline bool eq(char_type a, char_type b) noexcept { return a == b; }
    static inline bool lt(char_type a, char_type b) noexcept { return a < b; }
    static int compare(const char_type *a, const char_type *b, size_t n)
    {
        for (; n; --n, ++a, ++b) {
            if (*a < *b) return -1;
            if (*b < *a) return 1;
        }
        return 0;
    }
    static size_t length(const char_type *s) { size_t n = 0; while (s[n]) ++n; return n; }
    static const char_type *find(const char_type *s, size_t n, const char_type &c)
    {
        for (; n; --n, ++s) if (*s == c) return s;
        return nullptr;
    }
    static char_type *move(char_type *d, const char_type *s, size_t n) { return n ? (char_type *)memmove(d, s, n * 2) : d; }
    static char_type *copy(char_type *d, const char_type *s, size_t n) { return n ? (char_type *)memcpy(d, s, n * 2) : d; }
    static char_type *assign(char_type *d, size_t n, char_type c) { for (size_t i = 0; i < n; ++i) d[i] = c; return d; }
    static inline int_type not_eof(int_type c) noexcept { return c == eof() ? 0 : c; }
    static inline char_type to_char_type(int_type c) noexcept { return (char_type)c; }
    static inline int_type to_int_type(char_type c) noexcept { return c; }
    static inline bool eq_int_type(int_type a, int_type b) noexcept { return a == b; }
    static inline int_type eof() noexcept { return 0xFFFFFFFFu; }
};
}  // namespace std
