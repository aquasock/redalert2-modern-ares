// SPDX-License-Identifier: GPL-3.0-or-later
// The launcher's backdrop from the player's game files (launcher_art.hpp; lane P106 round 2).
//
// RA2's MIX files (TibSun's MIXFILE.CPP format, the rebuild's mixfile.cpp): a 4-byte flags word; with the
// encrypted flag (0x20000) an 80-byte key block follows, RSA-decrypted with the game's public "fast key" into the
// 56-byte Blowfish key of the header (a 16-bit file count, a 32-bit data size, 12-byte entries: id, offset, size,
// sorted by id); the data follows the header, padded to Blowfish's 8-byte blocks. An id is the CRC-32 of the name in
// upper case, padded to a multiple of four bytes (the length's remainder, then copies of the last block's first
// character). MNSCRNL.SHP sits in a MIX inside ra2.mix and SHELL.PAL in another (cache.mix), so every MIX inside
// ra2.mix is searched. The public key is the game's own (vendor/ra2-rebuild/src/_pk.cpp's Keys, exponent 65537,
// PKey::Get_PKey(true)); the Blowfish engine is the port's (ra2port/blowfish_engine.hpp).
// SHP (TS format): a header (0, width, height, frames), 24-byte frame headers (x, y, w, h, flags, ..., offset); the
// backdrop is one uncompressed frame. PAL: 256 RGB triples of 6 bits.
#include "launcher_art.hpp"

#include <stdio.h>
#include <string.h>
#include <map>

#include "game_files.hpp"
#include "ra2port/blowfish_engine.hpp"

#if defined(_WIN32)
#define ra2_fseek _fseeki64
#define ra2_ftell _ftelli64
#else
#define ra2_fseek fseeko
#define ra2_ftell ftello
#endif

namespace launcher_art {
namespace {

// ---- the fast key's RSA (320-bit numbers, little-endian 32-bit limbs) ----------------------------------
constexpr int kLimbs = 11;      // 352 bits: the 319-bit modulus and a carry
struct Big { uint32_t v[kLimbs] = {}; };

int compare(Big const &a, Big const &b)
{
    for (int i = kLimbs - 1; i >= 0; --i)
        if (a.v[i] != b.v[i]) return a.v[i] < b.v[i] ? -1 : 1;
    return 0;
}
void subtract(Big &a, Big const &b)
{
    uint64_t borrow = 0;
    for (int i = 0; i < kLimbs; ++i) {
        uint64_t d = (uint64_t)a.v[i] - b.v[i] - borrow;
        a.v[i] = (uint32_t)d;
        borrow = (d >> 63) & 1;
    }
}
void add_mod(Big &a, Big const &b, Big const &n)
{
    uint64_t carry = 0;
    for (int i = 0; i < kLimbs; ++i) {
        uint64_t s = (uint64_t)a.v[i] + b.v[i] + carry;
        a.v[i] = (uint32_t)s;
        carry = s >> 32;
    }
    if (compare(a, n) >= 0) subtract(a, n);
}
// a * b mod n by doubling and adding (both below n).
Big mul_mod(Big const &a, Big const &b, Big const &n)
{
    Big r;
    for (int bit = kLimbs * 32 - 1; bit >= 0; --bit) {
        add_mod(r, r, n);
        if (b.v[bit / 32] >> (bit % 32) & 1) add_mod(r, a, n);
    }
    return r;
}
Big pow_mod(Big const &m, uint32_t e, Big const &n)
{
    Big r;
    r.v[0] = 1;
    Big base = m;
    while (compare(base, n) >= 0) subtract(base, n);
    for (; e; e >>= 1) {
        if (e & 1) r = mul_mod(r, base, n);
        base = mul_mod(base, base, n);
    }
    return r;
}

// The game's public key: base64 of a DER-style integer (02, length, big-endian bytes).
bool fast_key(Big &modulus, int &bits)
{
    static const char kPublicKey[] = "AihRvNoIbTn85FZRYNZRcT+i6KpU+maCsEqr3Q5q+LDB5tH7Tz2qQ38V";
    static const char kAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::vector<uint8_t> raw;
    uint32_t acc = 0;
    int have = 0;
    for (const char *p = kPublicKey; *p; ++p) {
        const char *at = strchr(kAlphabet, *p);
        if (!at) return false;
        acc = acc << 6 | (uint32_t)(at - kAlphabet);
        have += 6;
        if (have >= 8) {
            have -= 8;
            raw.push_back((uint8_t)(acc >> have));
        }
    }
    if (raw.size() < 2 || raw[0] != 2 || raw[1] + 2u > raw.size() || raw[1] > 40) return false;
    int len = raw[1];
    modulus = Big();
    for (int i = 0; i < len; ++i) {
        int byte = len - 1 - i;     // little-endian
        modulus.v[byte / 4] |= (uint32_t)raw[2 + i] << (8 * (byte % 4));
    }
    bits = 0;
    for (int i = kLimbs * 32 - 1; i >= 0; --i)
        if (modulus.v[i / 32] >> (i % 32) & 1) { bits = i + 1; break; }
    return bits > 0;
}

// The 80-byte key block to the Blowfish key: blocks of (len-1)/8+1 bytes, each m^65537 mod n, keeping
// (len-1)/8 bytes of each (len: the modulus's bit length less one), as Westwood's PKey does.
bool blowfish_key(const uint8_t *block, uint8_t key[56])
{
    Big n;
    int bits = 0;
    if (!fast_key(n, bits)) return false;
    int a = (bits - 1 - 1) / 8;
    uint8_t out[80] = {};
    int done = 0;
    for (int at = 0; at + a + 1 <= 80; at += a + 1) {
        Big m;
        for (int i = 0; i < a + 1; ++i) m.v[i / 4] |= (uint32_t)block[at + i] << (8 * (i % 4));
        Big r = pow_mod(m, 65537, n);
        for (int i = 0; i < a && done < 80; ++i) out[done++] = (uint8_t)(r.v[i / 4] >> (8 * (i % 4)));
    }
    if (done < 56) return false;
    memcpy(key, out, 56);
    return true;
}

// ---- MIX files ----------------------------------------------------------------------------------------
uint32_t crc32(const uint8_t *p, size_t n)
{
    static uint32_t table[256];
    if (!table[1])
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
    uint32_t c = 0xFFFFFFFFu;
    while (n--) c = table[(c ^ *p++) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}
uint32_t mix_id(const char *name)
{
    std::string s;
    for (const char *p = name; *p; ++p) s += (char)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p);
    size_t l = s.size(), a = l >> 2 << 2;
    if (l & 3) {
        s += (char)(l - a);
        s += std::string(3 - (l & 3), s[a]);
    }
    return crc32((const uint8_t *)s.data(), s.size());
}

struct Entry { uint64_t offset, size; };     // absolute in the file

struct Mix {
    FILE *f = nullptr;
    std::map<uint32_t, Entry> entries;

    bool read_at(uint64_t at, void *buf, size_t n)
    {
        return ra2_fseek(f, (int64_t)at, SEEK_SET) == 0 && fread(buf, 1, n, f) == n;
    }
    static uint32_t u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
    static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

    // The index of a MIX starting at base (size bytes); false when it is not one.
    bool open_index(uint64_t base, uint64_t size)
    {
        entries.clear();
        uint8_t head[92];
        if (size < 10 || !read_at(base, head, size < sizeof head ? (size_t)size : sizeof head)) return false;
        uint32_t flags = u32(head);
        std::vector<uint8_t> index;
        uint64_t data;
        unsigned count;
        if (flags & 0xFFFF) {                       // the old format: no flags
            count = u16(head);
            data = 6 + 12ull * count;
            if (data > size) return false;
            index.resize(12 * count);
            if (count && !read_at(base + 6, index.data(), index.size())) return false;
        } else if (flags & 0x20000) {                 // encrypted
            if (size < 92) return false;
            uint8_t key[56];
            if (!blowfish_key(head + 4, key)) return false;
            ra2port::blowfish::Engine fish;
            fish.Submit_Key(key, 56);
            uint8_t first[8];
            fish.Process(head + 84, 8, first, fish.P_Decrypt);
            count = u16(first);
            uint64_t bytes = (6 + 12ull * count + 7) & ~7ull;
            data = 84 + bytes;
            if (data > size || count > 65535) return false;
            std::vector<uint8_t> block(bytes);
            if (!read_at(base + 84, block.data(), block.size())) return false;
            fish.Process(block.data(), (int)block.size(), block.data(), fish.P_Decrypt);
            index.assign(block.begin() + 6, block.begin() + 6 + 12 * count);
        } else {                                      // flags, not encrypted
            count = u16(head + 4);
            data = 10 + 12ull * count;
            if (data > size) return false;
            index.resize(12 * count);
            if (count && !read_at(base + 10, index.data(), index.size())) return false;
        }
        for (unsigned i = 0; i < count; ++i) {
            const uint8_t *e = index.data() + 12 * i;
            uint64_t off = u32(e + 4), len = u32(e + 8);
            if (data + off + len > size) return false;   // not a MIX after all
            entries[u32(e)] = {base + data + off, len};
        }
        return count > 0;
    }
};

// A file by name in ra2.mix or in any MIX inside it.
bool find(FILE *f, uint64_t file_size, const char *name, std::vector<uint8_t> &out)
{
    Mix top;
    top.f = f;
    if (!top.open_index(0, file_size)) return false;
    uint32_t id = mix_id(name);
    auto read = [&](Entry const &e) {
        out.resize((size_t)e.size);
        return top.read_at(e.offset, out.data(), out.size());
    };
    auto hit = top.entries.find(id);
    if (hit != top.entries.end()) return read(hit->second);
    std::map<uint32_t, Entry> outer = top.entries;
    for (auto const &kv : outer) {
        Mix inner;
        inner.f = f;
        if (kv.second.size < 92 || !inner.open_index(kv.second.offset, kv.second.size)) continue;
        auto in = inner.entries.find(id);
        if (in != inner.entries.end()) return read(in->second);
    }
    return false;
}

}  // namespace

bool load_backdrop(std::string const &game_dir, Image &out, std::string &why)
{
    std::string path = gamefiles::find_file(game_dir, "ra2.mix");
    FILE *f = path.empty() ? nullptr : fopen(path.c_str(), "rb");
    if (!f) {
        why = "no ra2.mix";
        return false;
    }
    ra2_fseek(f, 0, SEEK_END);
    uint64_t size = (uint64_t)ra2_ftell(f);
    std::vector<uint8_t> shp, pal;
    bool found = find(f, size, "MNSCRNL.SHP", shp) && find(f, size, "SHELL.PAL", pal);
    fclose(f);
    if (!found) {
        why = "MNSCRNL.SHP or SHELL.PAL not found in ra2.mix";
        return false;
    }
    if (pal.size() < 768 || shp.size() < 8 + 24) {
        why = "unexpected SHELL.PAL or MNSCRNL.SHP";
        return false;
    }
    auto u16 = [&](size_t at) { return (int)(shp[at] | shp[at + 1] << 8); };
    auto u32 = [&](size_t at) { return (uint32_t)(shp[at] | shp[at + 1] << 8 | shp[at + 2] << 16 | (uint32_t)shp[at + 3] << 24); };
    int w = u16(2), h = u16(4), frames = u16(6);
    int fx = u16(8), fy = u16(10), fw = u16(12), fh = u16(14);
    uint32_t flags = u32(16), offset = u32(28);
    if (frames < 1 || w <= 0 || h <= 0 || fw <= 0 || fh <= 0 || fx + fw > w || fy + fh > h || (flags & 2) ||
        offset + (uint64_t)fw * fh > shp.size()) {
        why = "MNSCRNL.SHP is not one plain frame";
        return false;
    }
    // The picture inside its steel frame (8 pixels each side at 632x568).
    int crop = w >= 400 && h >= 300 ? 8 : 0;
    out.w = w - 2 * crop;
    out.h = h - 2 * crop;
    out.rgba.assign((size_t)out.w * out.h * 4, 0);
    for (int y = 0; y < out.h; ++y) {
        for (int x = 0; x < out.w; ++x) {
            int sx = x + crop - fx, sy = y + crop - fy;
            uint8_t index = 0;
            if (sx >= 0 && sy >= 0 && sx < fw && sy < fh) index = shp[offset + (size_t)sy * fw + sx];
            uint8_t *p = &out.rgba[((size_t)y * out.w + x) * 4];
            for (int c = 0; c < 3; ++c) {
                uint8_t v = pal[index * 3 + c] & 63;
                p[c] = (uint8_t)(v << 2 | v >> 4);
            }
            p[3] = 255;
        }
    }
    return true;
}

}  // namespace launcher_art
