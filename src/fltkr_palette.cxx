// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/fltkr_palette.H>

#include <FL/Fl.H>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <strings.h>

namespace FLTKRetro {
namespace {

const PaletteEntry PALETTE[PALETTE_SIZE] = {
    {.color = Color::Black, .name = "Black", .rgb = 0x000000},
    {.color = Color::Blue, .name = "Blue", .rgb = 0x0000AA},
    {.color = Color::Green, .name = "Green", .rgb = 0x00AA00},
    {.color = Color::Cyan, .name = "Cyan", .rgb = 0x00AAAA},
    {.color = Color::Red, .name = "Red", .rgb = 0xAA0000},
    {.color = Color::Magenta, .name = "Magenta", .rgb = 0xAA00AA},
    {.color = Color::Brown, .name = "Brown", .rgb = 0xAA5500},
    {.color = Color::LightGray, .name = "LightGray", .rgb = 0xAAAAAA},
    {.color = Color::DarkGray, .name = "DarkGray", .rgb = 0x555555},
    {.color = Color::LightBlue, .name = "LightBlue", .rgb = 0x5555FF},
    {.color = Color::LightGreen, .name = "LightGreen", .rgb = 0x55FF55},
    {.color = Color::LightCyan, .name = "LightCyan", .rgb = 0x55FFFF},
    {.color = Color::LightRed, .name = "LightRed", .rgb = 0xFF5555},
    {.color = Color::LightMagenta, .name = "LightMagenta", .rgb = 0xFF55FF},
    {.color = Color::Yellow, .name = "Yellow", .rgb = 0xFFFF55},
    {.color = Color::White, .name = "White", .rgb = 0xFFFFFF},
};

// The current palette: the standard one, with a theme's overrides.
unsigned *current()
{
    static unsigned rgb[PALETTE_SIZE] = {};
    static const bool filled = [] {
        for (int i = 0; i < PALETTE_SIZE; ++i) {
            rgb[i] = PALETTE[i].rgb;
        }
        return true;
    }();
    (void)filled;
    return rgb;
}

void set_slot(const Color c)
{
    const unsigned v = current()[index(c) & 15];
    Fl::set_color(fl(c), static_cast<uchar>(v >> 16), static_cast<uchar>(v >> 8), static_cast<uchar>(v));
}

} // namespace

const PaletteEntry *palette() { return PALETTE; }
const PaletteEntry &palette_entry(const Color c) { return PALETTE[index(c) & 15]; }

Color color_at(int i)
{
    return static_cast<Color>(i < 0 ? 0 : i > 15 ? 15 : i);
}

unsigned rgb(const Color c) { return current()[index(c) & 15]; }
unsigned standard_rgb(const Color c) { return palette_entry(c).rgb; }

void set_rgb(const Color c, const unsigned rgb)
{
    current()[index(c) & 15] = rgb & 0xFFFFFF;
    set_slot(c);
}

bool parse_rgb(const std::string &text, unsigned *out)
{
    if (text.size() != 7 || text[0] != '#'
        || text.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) {
        return false;
    }
    *out = static_cast<unsigned>(std::stoul(text.substr(1), nullptr, 16));
    return true;
}

std::string rgb_text(const unsigned rgb)
{
    char buf[8];
    std::snprintf(buf, sizeof buf, "#%06X", rgb & 0xFFFFFF);
    return buf;
}
const char *name(const Color c) { return palette_entry(c).name; }

bool color_from_name(const char *n, Color *out)
{
    if (!n) {
        return false;
    }

    const auto *e = std::ranges::find_if(PALETTE, [n](const PaletteEntry &p) {
        return strcasecmp(n, p.name) == 0;
    });

    if (e == std::end(PALETTE)) {
        return false;
    }

    *out = e->color;
    return true;
}

Fl_Color fl(const Color c) { return PALETTE_SLOT + static_cast<Fl_Color>(index(c)); }

Fl_Color fl_rgb(const Color c)
{
    const unsigned v = rgb(c);
    return fl_rgb_color(static_cast<uchar>(v >> 16), static_cast<uchar>(v >> 8), static_cast<uchar>(v));
}

Fl_Color contrast_ink(const unsigned rgb)
{
    auto lum = [](const unsigned value) {
        double l = 0;
        for (int ch = 0; ch < 3; ++ch) {
            constexpr double w[3] = {0.2126, 0.7152, 0.0722};
            const double c = ((value >> (16 - 8 * ch)) & 255) / 255.0;
            l += w[ch] * (c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4));
        }
        return l;
    };
    const double s = lum(rgb & 0xFFFFFF);
    const double vs_black = (s + 0.05) / 0.05;            // luminance of black is 0
    const double vs_white = (1.0 + 0.05) / (s + 0.05);    // luminance of white is 1
    return vs_black >= vs_white ? FL_BLACK : FL_WHITE;
}

void install_palette()
{
    for (const PaletteEntry &e : PALETTE) {
        set_slot(e.color);
    }
}

} // namespace FLTKRetro
