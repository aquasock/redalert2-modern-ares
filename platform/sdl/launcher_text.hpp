// SPDX-License-Identifier: GPL-3.0-or-later
// The launcher's text (lane P106 round 2): anti-aliased TrueType, rasterised by stb_truetype at the window's
// own pixel size (no scaled bitmaps), from the fonts built into the thin host (launcher_fonts.c: Oxanium for
// display text, IBM Plex Sans and IBM Plex Mono, SIL OFL 1.1, unmodified). Glyphs are cached in one atlas
// texture per renderer. UTF-8 text.
#pragma once
#include <SDL3/SDL.h>
#include <string>

namespace launcher_text {

enum Font { display_bold, display, ui, mono, kFonts };

class Renderer {
public:
    explicit Renderer(SDL_Renderer *renderer);
    ~Renderer();
    Renderer(Renderer const &) = delete;
    Renderer &operator=(Renderer const &) = delete;
    bool ok() const;
    // The advance of the text at px pixels a em (tracking: extra space after each glyph, in em).
    float width(Font font, float px, std::string const &text, float tracking = 0);
    float ascent(Font font, float px);
    // Draws with the baseline at y.
    void draw(Font font, float px, float x, float y, std::string const &text, SDL_FColor color, float tracking = 0);

private:
    struct Impl;
    Impl *impl_;
};

}  // namespace launcher_text
