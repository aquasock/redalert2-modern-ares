// SPDX-License-Identifier: GPL-3.0-or-later
// Which game.exe builds the native port can read its data from (AGENTS.md "Native phase",
// user decisions 2026-11-08: the port reads data the original stores from the user's installed
// game.exe at run time, from the rebuilt target or from another build, locating the data per
// build). No bytes of any executable are kept here: only the target's section layout and the
// SHA-256 digests of the sections the port reads.
//
// The port reads only the stored data: the globals of native/data/original_data.cpp (in .rdata
// and .data; pointers into code stay null) and the dialog/string resources (.rsrc). It never
// runs or reads code. So a build is readable at the target's addresses (an identity address
// map) when its section table is the target's and its .rdata, .data and .rsrc bytes are
// identical to the target's; its code section may differ.
//
// Known builds:
//   target    4,485,392 B, SHA-256 e6418111c2c36081... (base Red Alert 2 1.006 game.exe; the
//             exact-build acceptance target).
//   1.006 signed/no-CD  4,489,184 B, SHA-256 7bb2c7e1eeb5bb6b... (the same build with an
//             Authenticode signature appended, its header checksum and security directory set,
//             and four short code patches (file offsets 0x70197, 0x91A38, 0x983E0, 0x115439):
//             data, read-only data and resources identical): read through the identity map.
//   Steam (The Ultimate Collection) 5,077,312 B, SHA-256 73288c03b58d370b... (lane N15): the
//             same 1.006 build, Authenticode-signed (10,560-byte overlay), with a larger .rsrc
//             (icons 1 and 2 replaced, 14 icons added; every dialog, the menu, the cursor and the
//             version resource byte-identical, at other addresses inside .rsrc: the port finds them
//             through the resource directory), 2 bytes of .rdata in the debug directory (the debug
//             data's file offset, moved by the larger .rsrc), 3 bytes of .data ("TUC" after the
//             version format "%d.%3.3d" at 0x007F9930; no global the port reads covers either
//             change) and 62 bytes of code in 19 runs (CD checks). Not wrapped: no added section,
//             the entry point and the other sections are the target's, stored plainly. Recognised
//             by its own .rdata/.data/.rsrc hashes and read at the target's addresses.
// Any other build (another version, a cracked or repacked executable with moved data) is
// refused, with a message naming the supported builds.
#ifndef RA2PORT_GAME_BUILDS_HPP
#define RA2PORT_GAME_BUILDS_HPP

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <stdio.h>
#include <string>

namespace ra2build {

// FIPS 180-4 SHA-256 (portable; shared by the port and the app).
struct Sha256 {
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    unsigned char block[64];
    size_t used = 0;
    uint64_t bits = 0;
    static uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void compress(const unsigned char *p)
    {
        static const uint32_t k[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
            0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
            0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
            0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
            0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
            0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
            0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
            0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t t1 = hh + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
            uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    void update(const unsigned char *p, size_t n)
    {
        bits += (uint64_t)n * 8;
        while (n) {
            size_t take = 64 - used < n ? 64 - used : n;
            memcpy(block + used, p, take);
            used += take; p += take; n -= take;
            if (used == 64) { compress(block); used = 0; }
        }
    }
    void hex(char out[65])
    {
        uint64_t total = bits;
        unsigned char pad = 0x80;
        update(&pad, 1);
        unsigned char zero = 0;
        while (used != 56) update(&zero, 1);
        unsigned char len[8];
        for (int i = 0; i < 8; ++i) len[i] = (unsigned char)(total >> (56 - 8 * i));
        update(len, 8);
        for (int i = 0; i < 8; ++i) snprintf(out + 8 * i, 9, "%08x", h[i]);
    }
};


const long long kTargetSize = 4485392;
const char kTargetSha256[] = "e6418111c2c36081a1795fb000e0927beea1630170b334c5013d12102602e70f";

struct SectionSig {
    const char *name;
    uint32_t va, vsize, raw, rawsize;
    const char *sha256;     // of the raw bytes; null: not read by the port (code)
};
const SectionSig kTargetSections[4] = {
    {".text", 0x1000, 0x3985cd, 0x1000, 0x399000, nullptr},
    {".rdata", 0x39a000, 0x2ec36, 0x39a000, 0x2f000, "d1f7a2a28320f0b075c8188410f331396308ed19c6bdeac8e5f9bd7900c7bd6e"},
    {".data", 0x3c9000, 0x3639c4, 0x3c9000, 0x68000, "0c95ff98b80c378d6eb26c6cad478591046a69e9a14fec15aee72e7a07e6c746"},
    {".rsrc", 0x72d000, 0x15fb8, 0x431000, 0x16000, "2ff34f0c7d65f9d8a896d99920a66064b6f31bd7a28032c521dc3ee356723d85"},
};
const uint32_t kTargetImageBase = 0x400000;
// The Steam game.exe (see above): the target's section table but for .rsrc's sizes.
const SectionSig kSteamSections[4] = {
    {".text", 0x1000, 0x3985cd, 0x1000, 0x399000, nullptr},
    {".rdata", 0x39a000, 0x2ec36, 0x39a000, 0x2f000, "8d204dafa57063af0138d02a90c659dff52806a99773d21f3ee1593836261d41"},
    {".data", 0x3c9000, 0x3639c4, 0x3c9000, 0x68000, "b3913bb691a83981873c2c7409f669412acb9a056e6b41fb17f8c94bad67118e"},
    {".rsrc", 0x72d000, 0xa3d2c, 0x431000, 0xa4000, "3cac05fba16ce904c5c28abc46f975d8e73632491631da8feff3da43e5ee091d"},
};

enum class Kind { target, same_data, other };

// The native Yuri's Revenge game (lane Y2; native/yr): gamemd.exe 1.001, recognised by its section
// table and data sections (ra2-decomp's target build; .text is not read, so not pinned: PR #6). The retail copy with the official patch and
// copies that carry an installer overlay or a two-byte no-CD change (the jz at 0x0052F949 made
// two nops, as in the user's installation) are the same build: the section hashes are taken with
// that change put back. Nothing else of the file is read.
enum class Game { ra2, yr };
// .text carries no hash, as in the Red Alert 2 table (kTargetSections below): the port reads the data
// sections and never the code (original_image.cpp returns nullptr for an executable section), so a build
// whose .rdata/.data/.rsrc are the target's is read even when its code differs. A retail disc patched to
// 1.001 has the target's data sections but a different .text (3,778,500 of 4,059,136 bytes differ), so
// pinning .text refused it (PR #6). The layout is still checked in full (the four sections' sizes and
// addresses) and the three data sections by hash, which is what the port reads.
const SectionSig kYrSections[4] = {
    {".text", 0x1000, 0x3df38d, 0x1000, 0x3e0000, nullptr},
    {".rdata", 0x3e1000, 0x30074, 0x3e1000, 0x31000, "efce5b84ebf6fbb2dce20c3a065b35c5681e41fdd5185b10fcde17d21974d2d7"},
    {".data", 0x412000, 0x367be4, 0x412000, 0x6c000, "c67eaa0fffa56fe7f2ef2eaaccfd1e1c7e0b5078cc36666a9c674323d7d5d465"},
    {".rsrc", 0x77a000, 0x18128, 0x47e000, 0x19000, "02259fd60cbdbd5b7526e51618f4f7058837bda1a4c8f3df1d93481d97a5a31b"},
};
// The Steam gamemd.exe (The Ultimate Collection, 5,286,208 B, SHA-256 3e81a61775d2745d...; lane
// N15): the same 1.001 build, Authenticode-signed, with the same kinds of change as the Steam
// game.exe: a larger .rsrc (icons only; dialogs, menu, cursor and version identical), 2 bytes of
// the debug directory in .rdata, "TUC" after the version format at 0x00846370 in .data (no global
// the port reads covers either) and 26 bytes of code in 9 runs (CD checks; the jz at 0x0052F949
// is the retail one). Recognised by its own section hashes.
const SectionSig kYrSteamSections[4] = {
    {".text", 0x1000, 0x3df38d, 0x1000, 0x3e0000, "4cd5557a7490debc493ff965afc4483d8d2f1065f434f6b665cbb8fc4835b0cc"},
    {".rdata", 0x3e1000, 0x30074, 0x3e1000, 0x31000, "057ab12d49f7879e8707413511e0d2dc3c4326f4440d5164862a8ec9abdeab5d"},
    {".data", 0x412000, 0x367be4, 0x412000, 0x6c000, "50490286ee34220d562815ebc4ca3661e0e4d8c160b9aecd540d023e13f469af"},
    {".rsrc", 0x77a000, 0x89a9c, 0x47e000, 0x8a000, "a2377a82d5aa7c72562a657b2e294a24a4d69b2faa85cdd7287efc9caf52e380"},
};
struct KnownPatch { uint32_t va; unsigned char original[2], patched[2]; };
const KnownPatch kYrPatches[1] = {{0x0052F949, {0x74, 0x07}, {0x90, 0x90}}};
inline const char *exe_name(Game game) { return game == Game::yr ? "gamemd.exe" : "game.exe"; }
// The environment variable naming the executable kept elsewhere (the combined app runs both
// games in one process: each reads its own; lane Y5).
inline const char *exe_env(Game game) { return game == Game::yr ? "RA2_GAMEMD_EXE" : "RA2_GAME_EXE"; }

inline uint32_t rd32(const unsigned char *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
inline uint16_t rd16(const unsigned char *p) { return (uint16_t)(p[0] | p[1] << 8); }

// A build whose section table and read sections are the given ones (empty: it is), else why not.
// `layout` is set when the section table matched (the hashes were compared).
template <class Hex>
std::string match_sections(const unsigned char *file, size_t size, SectionSig const *sections, bool undo_yr_patches, Hex hex,
                           bool &layout)
{
    layout = false;
    if (size < 0x400 || file[0] != 'M' || file[1] != 'Z') return "not a Windows executable";
    uint32_t pe = rd32(file + 0x3C);
    if ((size_t)pe + 24 > size || memcmp(file + pe, "PE\0\0", 4) != 0) return "not a Windows executable";
    uint16_t nsec = rd16(file + pe + 6), opt = rd16(file + pe + 20);
    const unsigned char *o = file + pe + 24;
    if ((size_t)(o - file) + opt + 40u * nsec > size) return "truncated header";
    if (rd32(o + 28) != kTargetImageBase || nsec != 4) return "a different section layout";
    const unsigned char *s = o + opt;
    for (int i = 0; i < 4; ++i, s += 40) {
        SectionSig const &t = sections[i];
        char name[9] = {0};
        memcpy(name, s, 8);
        if (strcmp(name, t.name) != 0 || rd32(s + 8) != t.vsize || rd32(s + 12) != t.va || rd32(s + 16) != t.rawsize ||
            rd32(s + 20) != t.raw)
            return "a different section layout";
    }
    layout = true;
    for (int i = 0; i < 4; ++i) {
        SectionSig const &t = sections[i];
        if (!t.sha256) continue;
        if ((size_t)t.raw + t.rawsize > size) return "truncated sections";
        if (hex(file + t.raw, t.rawsize) == t.sha256) continue;
        if (undo_yr_patches && i == 0) {
            // The known no-CD change put back (kYrPatches), then the code compared again.
            std::string copy((const char *)file + t.raw, t.rawsize);
            for (KnownPatch const &k : kYrPatches) {
                size_t at = k.va - kTargetImageBase - t.va;
                if (at + 2 <= copy.size() && (unsigned char)copy[at] == k.patched[0] && (unsigned char)copy[at + 1] == k.patched[1]) {
                    copy[at] = (char)k.original[0];
                    copy[at + 1] = (char)k.original[1];
                }
            }
            if (hex((const unsigned char *)copy.data(), copy.size()) == t.sha256) continue;
        }
        return std::string("different ") + (i == 0 ? "code" : "data") + " in " + t.name;
    }
    return "";
}

template <class Hex>
Kind classify(const unsigned char *file, size_t size, std::string const &whole_sha256, Hex hex, std::string *why = nullptr,
              Game game = Game::ra2)
{
    if (game == Game::ra2 && (long long)size == kTargetSize && whole_sha256 == kTargetSha256) return Kind::target;
    // The builds read at the target's addresses: the game's own first (its reason is the one
    // given when none matches, unless only the Steam build's section table matched).
    struct Candidate { SectionSig const *sections; bool undo_yr_patches; };
    Candidate const candidates[2] = {
        {game == Game::yr ? kYrSections : kTargetSections, game == Game::yr},
        {game == Game::yr ? kYrSteamSections : kSteamSections, false},
    };
    std::string reason;
    bool reason_from_layout = false;
    for (Candidate const &c : candidates) {
        bool layout = false;
        std::string r = match_sections(file, size, c.sections, c.undo_yr_patches, hex, layout);
        if (r.empty()) return Kind::same_data;
        if (reason.empty() || (layout && !reason_from_layout)) { reason = r; reason_from_layout = layout; }
    }
    if (why) *why = reason;
    return Kind::other;
}

// For messages: what is supported.
inline const char *supported_builds_text(Game game = Game::ra2)
{
    if (game == Game::yr)
        return "Yuri's Revenge gamemd.exe 1.001 (the retail build with the official patch; copies with an installer "
               "overlay or the two-byte no-CD change are the same build), or the Steam gamemd.exe (5,286,208 bytes, "
               "SHA-256 3e81a617…)";
    return "the base Red Alert 2 1.006 game.exe (4,485,392 bytes, SHA-256 e6418111c2c36081…), or a copy of that "
           "build whose data is unchanged (for example the signed 4,489,184-byte game.exe with no-CD patches, "
           "SHA-256 7bb2c7e1…), or the Steam game.exe (5,077,312 bytes, SHA-256 73288c03…)";
}

// For messages (lane P98): what a player with a refused game.exe can do. The CD releases before the official patch
// (Red Alert 2 1.000/1.001, Yuri's Revenge 1.000) have other section layouts and are refused; the official patch makes
// them the supported build. The unpatched Red Alert 2 CD game.exe seen so far (4,387,088 B, SHA-256 135a57a0...) is
// named as such; any other refused build gets the same advice in general terms.
const char kRa2DiscUnpatchedSha256[] = "135a57a026aebd62d80ed71a896ad9b5ab56ada781cdf80be99727849db64743";
inline std::string refusal_advice(Game game, std::string const &whole_sha256)
{
    if (game == Game::yr)
        return "If this gamemd.exe came from a Yuri's Revenge CD (version 1.000), install the official 1.001 patch on "
               "that installation first, then choose it again.";
    if (whole_sha256 == kRa2DiscUnpatchedSha256)
        return "This is the Red Alert 2 CD release before the official patch. Install the official 1.006 patch on that "
               "installation first, then choose it again.";
    return "If this game.exe came from a Red Alert 2 CD (version 1.000 or 1.001), install the official 1.006 patch on "
           "that installation first, then choose it again.";
}

}  // namespace ra2build

#endif
