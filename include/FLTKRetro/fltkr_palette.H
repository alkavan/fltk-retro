// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file fltkr_palette.H
 * The 16-color CGA / Borland palette that every drawn color comes from.
 *
 * A theme maps roles (menu bar, editor text, and so on) to these indices.
 * @ref FLTKRetro::install_palette copies the colors into FLTK's free colormap slots
 * 16..31 (`FL_FREE_COLOR` + index), so @ref FLTKRetro::fl "fl(Color::Blue)" is an
 * ordinary @c Fl_Color that works with every widget and @c fl_color().
 *
 * A theme may give some of the 16 other RGB values (a softer blue): the
 * current palette is the standard one with the theme's overrides, set when
 * the theme is applied (@ref FLTKRetro::use_scheme).
 */

#pragma once
#include <FL/Enumerations.H>

#include <string>

namespace FLTKRetro {

/** One of the 16 CGA / Borland palette colors. */
enum class Color : unsigned char {
    Black = 0,          ///< Standard RGB `#000000`.
    Blue = 1,           ///< Standard RGB `#0000AA`.
    Green = 2,          ///< Standard RGB `#00AA00`.
    Cyan = 3,           ///< Standard RGB `#00AAAA`.
    Red = 4,            ///< Standard RGB `#AA0000`.
    Magenta = 5,        ///< Standard RGB `#AA00AA`.
    Brown = 6,          ///< Standard RGB `#AA5500`.
    LightGray = 7,      ///< Standard RGB `#AAAAAA`.
    DarkGray = 8,       ///< Standard RGB `#555555`.
    LightBlue = 9,      ///< Standard RGB `#5555FF`.
    LightGreen = 10,    ///< Standard RGB `#55FF55`.
    LightCyan = 11,     ///< Standard RGB `#55FFFF`.
    LightRed = 12,      ///< Standard RGB `#FF5555`.
    LightMagenta = 13,  ///< Standard RGB `#FF55FF`.
    Yellow = 14,        ///< Standard RGB `#FFFF55`.
    White = 15,         ///< Standard RGB `#FFFFFF`.
};

constexpr int PALETTE_SIZE = 16;                    ///< Number of palette colors (0..15).
constexpr Fl_Color PALETTE_SLOT = FL_FREE_COLOR;    ///< Colormap slot of @ref Color::Black.

/** One of the 16 standard palette colors and its default RGB. */
struct PaletteEntry {
    Color color;          ///< Palette index.
    const char *name;     ///< Identifier such as `"LightCyan"`.
    unsigned rgb;         ///< Standard RGB as `0xRRGGBB`.
};

/**
 * The standard entry for @p c (the default CGA RGB, not a theme override).
 * @param[in] c A palette color; out-of-range values are masked to 0..15.
 * @return A reference to the static table.
 */
const PaletteEntry &palette_entry(Color c);

/**
 * All 16 standard entries, in index order.
 * @return A pointer to a table of @ref PALETTE_SIZE entries.
 */
const PaletteEntry *palette();

/**
 * The integer index of @p c.
 * @param[in] c A palette color.
 * @return 0..15.
 */
inline int index(Color c) { return static_cast<int>(c); }

/**
 * The color at @p index, clamped to 0..15.
 * @param[in] index A palette index.
 * @return The corresponding @ref Color.
 */
Color color_at(int index);

/**
 * RGB of @p c in the current palette (including theme overrides).
 * @param[in] c A palette color.
 * @return `0xRRGGBB`.
 */
unsigned rgb(Color c);

/**
 * The standard CGA RGB of @p c, ignoring theme overrides.
 * @param[in] c A palette color.
 * @return `0xRRGGBB`.
 */
unsigned standard_rgb(Color c);

/**
 * Set one color of the current palette and update its colormap slot.
 * @param[in] c A palette color.
 * @param[in] rgb New value as `0xRRGGBB` (high bits are dropped).
 */
void set_rgb(Color c, unsigned rgb);

/**
 * Parse `"#RRGGBB"` (any case) into `0xRRGGBB`.
 * @param[in] text The color string.
 * @param[out] out Receives the value on success; must not be null then.
 * @return true if @p text is a 7-character `#` plus six hex digits.
 */
bool parse_rgb(const std::string &text, unsigned *out);

/**
 * Format @p rgb as `"#RRGGBB"` (uppercase hex).
 * @param[in] rgb Value as `0xRRGGBB`.
 * @return A 7-character color string.
 */
std::string rgb_text(unsigned rgb);

/**
 * The standard name of @p c, e.g. `"LightCyan"`.
 * @param[in] c A palette color.
 * @return A static string.
 */
const char *name(Color c);

/**
 * Look up a color by @ref name, case-insensitively.
 * @param[in] name Color name; may be null.
 * @param[out] out Receives the color on success; must not be null then.
 * @return true if @p name matches a palette name.
 */
bool color_from_name(const char *name, Color *out);

/**
 * The colormap slot for @p c; valid after @ref install_palette.
 * @param[in] c A palette color.
 * @return An @c Fl_Color in the reserved 16-slot range.
 */
Fl_Color fl(Color c);

/**
 * The same color as an RGB @c Fl_Color (no colormap needed).
 * @param[in] c A palette color.
 * @return An RGB @c Fl_Color from the current palette.
 */
Fl_Color fl_rgb(Color c);

/**
 * Black or white, whichever contrasts more with `0xRRGGBB` (WCAG relative luminance).
 * @param[in] rgb Background color as `0xRRGGBB`.
 * @return @c FL_BLACK or @c FL_WHITE.
 */
Fl_Color contrast_ink(unsigned rgb);

/** Copy the current 16 colors into FLTK colormap slots @ref PALETTE_SLOT .. +15. */
void install_palette();

} // namespace FLTKRetro
