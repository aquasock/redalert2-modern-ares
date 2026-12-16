// SPDX-License-Identifier: GPL-3.0-or-later
// The launcher's TrueType text (launcher_text.hpp; lane P106 round 2). stb_truetype (Sean Barrett, public
// domain / MIT, RA2_LAUNCHER_ASSETS: THIRD_PARTY.md) compiled into this file alone, its functions static.
#include "launcher_text.hpp"

#include <math.h>
#include <stdint.h>
#include <string.h>
#include <map>
#include <tuple>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wsign-compare"
#endif
#include "stb_truetype.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

// launcher_fonts.c: the font files, built in.
extern "C" {
extern const unsigned char ra2_launcher_font_oxanium_bold[], ra2_launcher_font_oxanium_semibold[],
    ra2_launcher_font_plex_sans[], ra2_launcher_font_plex_mono[];
extern const unsigned int ra2_launcher_font_oxanium_bold_size, ra2_launcher_font_oxanium_semibold_size,
    ra2_launcher_font_plex_sans_size, ra2_launcher_font_plex_mono_size;
}

namespace launcher_text {

namespace {
constexpr int kAtlas = 2048;

uint32_t next_codepoint(std::string const &s, size_t &i)
{
    unsigned char c = (unsigned char)s[i++];
    if (c < 0x80) return c;
    int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    uint32_t cp = c & (0x3F >> extra);
    for (int k = 0; k < extra && i < s.size(); ++k) cp = cp << 6 | ((unsigned char)s[i++] & 0x3F);
    return extra ? cp : 0xFFFD;
}
}  // namespace

struct Renderer::Impl {
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *atlas = nullptr;
    stbtt_fontinfo fonts[kFonts];
    bool loaded = false;
    struct Glyph { SDL_FRect src; int x0, y0; bool empty; };
    std::map<std::tuple<int, int, uint32_t>, Glyph> glyphs;     // font, pixel size x 4, codepoint
    int shelf_x = 0, shelf_y = 0, shelf_h = 0;

    float scale(Font f, float px) { return stbtt_ScaleForMappingEmToPixels(&fonts[f], px); }

    void reset()
    {
        glyphs.clear();
        shelf_x = shelf_y = shelf_h = 0;
    }

    Glyph const *glyph(Font f, float px, uint32_t cp)
    {
        auto key = std::make_tuple((int)f, (int)lroundf(px * 4), cp);
        auto it = glyphs.find(key);
        if (it != glyphs.end()) return &it->second;
        float s = scale(f, px);
        int w = 0, h = 0, x0 = 0, y0 = 0;
        unsigned char *bitmap = stbtt_GetCodepointBitmap(&fonts[f], s, s, (int)cp, &w, &h, &x0, &y0);
        Glyph g = {};
        g.x0 = x0, g.y0 = y0, g.empty = !bitmap || w <= 0 || h <= 0;
        if (!g.empty) {
            if (w + 2 > kAtlas || h + 2 > kAtlas) {
                stbtt_FreeBitmap(bitmap, nullptr);
                g.empty = true;
                return &(glyphs[key] = g);
            }
            if (shelf_x + w + 1 > kAtlas) { shelf_x = 0; shelf_y += shelf_h + 1; shelf_h = 0; }
            if (shelf_y + h + 1 > kAtlas) {     // full: start again (the next frame draws what it needs)
                reset();
                stbtt_FreeBitmap(bitmap, nullptr);
                return glyph(f, px, cp);
            }
            std::vector<uint8_t> rgba((size_t)w * h * 4);
            for (int i = 0; i < w * h; ++i) {
                rgba[i * 4 + 0] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255;
                rgba[i * 4 + 3] = bitmap[i];
            }
            SDL_Rect r = {shelf_x, shelf_y, w, h};
            SDL_UpdateTexture(atlas, &r, rgba.data(), w * 4);
            g.src = {(float)shelf_x, (float)shelf_y, (float)w, (float)h};
            shelf_x += w + 1;
            if (h > shelf_h) shelf_h = h;
        }
        if (bitmap) stbtt_FreeBitmap(bitmap, nullptr);
        return &(glyphs[key] = g);
    }

    float advance(Font f, float px, uint32_t cp, uint32_t next)
    {
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&fonts[f], (int)cp, &adv, &lsb);
        float a = adv * scale(f, px);
        if (next) a += stbtt_GetCodepointKernAdvance(&fonts[f], (int)cp, (int)next) * scale(f, px);
        return a;
    }
};

Renderer::Renderer(SDL_Renderer *renderer) : impl_(new Impl)
{
    impl_->renderer = renderer;
    const unsigned char *data[kFonts] = {ra2_launcher_font_oxanium_bold, ra2_launcher_font_oxanium_semibold,
                                         ra2_launcher_font_plex_sans, ra2_launcher_font_plex_mono};
    bool ok = true;
    for (int i = 0; i < kFonts; ++i) ok = ok && stbtt_InitFont(&impl_->fonts[i], data[i], stbtt_GetFontOffsetForIndex(data[i], 0));
    impl_->atlas = ok ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, kAtlas, kAtlas) : nullptr;
    if (impl_->atlas) {
        std::vector<uint8_t> clear((size_t)kAtlas * 4, 0);
        for (int y = 0; y < kAtlas; ++y) {
            SDL_Rect row = {0, y, kAtlas, 1};
            SDL_UpdateTexture(impl_->atlas, &row, clear.data(), kAtlas * 4);
        }
        SDL_SetTextureBlendMode(impl_->atlas, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(impl_->atlas, SDL_SCALEMODE_NEAREST);
    }
    impl_->loaded = ok && impl_->atlas;
    (void)ra2_launcher_font_oxanium_bold_size;
}

Renderer::~Renderer()
{
    if (impl_->atlas) SDL_DestroyTexture(impl_->atlas);
    delete impl_;
}

bool Renderer::ok() const { return impl_->loaded; }

float Renderer::ascent(Font font, float px)
{
    if (!impl_->loaded) return px * 0.8f;
    int a = 0, d = 0, g = 0;
    stbtt_GetFontVMetrics(&impl_->fonts[font], &a, &d, &g);
    return a * impl_->scale(font, px);
}

float Renderer::width(Font font, float px, std::string const &text, float tracking)
{
    if (!impl_->loaded) return text.size() * px * 0.5f;
    float w = 0;
    for (size_t i = 0; i < text.size();) {
        uint32_t cp = next_codepoint(text, i);
        size_t j = i;
        uint32_t next = j < text.size() ? next_codepoint(text, j) : 0;
        w += impl_->advance(font, px, cp, next) + tracking * px;
    }
    return w;
}

void Renderer::draw(Font font, float px, float x, float y, std::string const &text, SDL_FColor color, float tracking)
{
    if (!impl_->loaded) return;
    SDL_SetTextureColorModFloat(impl_->atlas, color.r, color.g, color.b);
    SDL_SetTextureAlphaModFloat(impl_->atlas, color.a);
    float pen = x;
    for (size_t i = 0; i < text.size();) {
        uint32_t cp = next_codepoint(text, i);
        size_t j = i;
        uint32_t next = j < text.size() ? next_codepoint(text, j) : 0;
        Impl::Glyph const *g = impl_->glyph(font, px, cp);
        if (g && !g->empty) {
            SDL_FRect dst = {floorf(pen + 0.5f) + g->x0, floorf(y + 0.5f) + g->y0, g->src.w, g->src.h};
            SDL_RenderTexture(impl_->renderer, impl_->atlas, &g->src, &dst);
        }
        pen += impl_->advance(font, px, cp, next) + tracking * px;
    }
}

}  // namespace launcher_text
