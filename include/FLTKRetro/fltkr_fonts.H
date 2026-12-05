// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file fltkr_fonts.H
 * The interface font: one fixed-width face whose character cell sets the layout grid.
 *
 * Every label, menu, field, and editor uses this face. The IBM VGA faces are
 * TrueType files in `fonts/` (CC BY-SA 4.0, see `fonts/README.md`), registered
 * with the system font library FLTK draws with (fontconfig on X11, GDI on
 * Windows). `"courier"` is FLTK's own fixed font.
 *
 * @code
 * FLTKRetro::set_font("vga9x16");        // its pixel-exact size, 16
 * FLTKRetro::set_font("vga8x16", 32);    // twice as large (24 is refused: not sharp)
 * main_window->refresh();                // rebuild the interface on the new grid
 * @endcode
 */

#pragma once
#include <FL/Enumerations.H>

#include <string>
#include <vector>

namespace FLTKRetro {

/** One bundled or built-in face that can be used as the interface font. */
struct Font_Face {
    const char *id;       ///< Identifier for `--font` and @ref set_font, e.g. `"vga8x16"`.
    const char *name;     ///< Menu and dialog name, e.g. `"IBM VGA 8x16"`.
    const char *family;   ///< Family name in the font file; empty for courier.
    const char *file;     ///< File name in a font directory; empty for courier.
    int size;             ///< Pixel-exact FLTK size (one font pixel per screen pixel).
};

/**
 * The built-in faces, with the default (`vga8x16`) first.
 * @return A reference to the static list; it never changes.
 */
const std::vector<Font_Face> &font_faces();

/**
 * Look up a face by @ref Font_Face::id.
 * @param[in] id Face identifier, e.g. `"vga8x16"`.
 * @return A pointer into @ref font_faces, or nullptr if @p id is unknown.
 */
const Font_Face *find_font(const std::string &id);

constexpr int FONT_SIZE_MIN = 6;    ///< Smallest accepted font size, in pixels.
constexpr int FONT_SIZE_MAX = 64;   ///< Largest accepted font size, in pixels.

/**
 * Whether only whole multiples of @ref Font_Face::size are accepted for @p f.
 *
 * Bundled bitmap faces are drawn only at those sizes (16, 32, 48, 64 for
 * 8x16), where every font pixel is a square of screen pixels; any other size
 * would blur them. Other fonts (courier) take any size in
 * @ref FONT_SIZE_MIN .. @ref FONT_SIZE_MAX.
 * @param[in] f The face to test.
 * @return true when @p f has a font file (the bundled VGA faces).
 */
bool sharp_sizes_only(const Font_Face &f);

/**
 * Whether @p size is an accepted pixel size for @p f.
 * @param[in] f The face to test.
 * @param[in] size Size in pixels.
 * @return true if @p size is in @ref FONT_SIZE_MIN .. @ref FONT_SIZE_MAX and,
 *         when @ref sharp_sizes_only is true, a multiple of @p f.size.
 */
bool font_size_ok(const Font_Face &f, int size);

/**
 * The sizes @ref font_size_ok accepts for @p f, in increasing order.
 * @param[in] f The face to list sizes for.
 * @return The accepted sizes in pixels.
 */
std::vector<int> font_sizes(const Font_Face &f);

/**
 * A short list of accepted sizes, e.g. `"16, 32, 48, 64"` or `"6..64"`.
 * @param[in] f The face to describe.
 * @return A display string of the accepted sizes.
 */
std::string font_sizes_text(const Font_Face &f);

/**
 * Use a face at a size in pixels as the interface font.
 *
 * A @p size of 0 means the face's pixel-exact size. The file is loaded the
 * first time, then the character cell is measured and the metrics grid is
 * set. Widgets made before keep their sizes: rebuild them
 * (@ref Main_Window::refresh).
 *
 * Returns false, and nothing changes, for an unknown @p id, a size
 * @ref font_size_ok refuses, or a missing file.
 * @param[in] id Face identifier, e.g. `"vga8x16"`.
 * @param[in] size Size in pixels, or 0 for the face's default.
 * @param[out] error Optional reason when the result is false.
 * @return true if the interface font and grid were updated.
 * @see load_font
 */
bool set_font(const std::string &id, int size = 0, std::string *error = nullptr);

/**
 * A face's own FLTK font number, loading it if needed; for previews.
 *
 * Drawing with the returned number does not change the interface font.
 * @param[in] id Face identifier.
 * @param[out] error Optional reason when the result is -1.
 * @return An @c Fl_Font, or -1 if the face cannot be loaded.
 * @see set_font
 */
Fl_Font load_font(const std::string &id, std::string *error = nullptr);

/**
 * The current interface face, or `vga8x16` before the first successful @ref set_font.
 * @return A reference into @ref font_faces.
 */
const Font_Face &font_face();

/**
 * The FLTK font number of the current interface font.
 *
 * Before the first successful @ref set_font the slot holds FLTK's Courier, so
 * measuring text (@ref text_width) is safe at any time.
 * @return The reserved theme slot (always @c FL_FREE_FONT).
 */
Fl_Font font();

/**
 * The current interface font size in pixels.
 * @return The size last set by @ref set_font, or 16 before then.
 */
Fl_Fontsize font_size();

/**
 * Directories searched for the bundled `.ttf` files, in order:
 *
 * 1. `$RETRO_FONT_DIR`, if set.
 * 2. `fonts/` next to the program.
 * 3. `../share/<vendor>/fonts` relative to the program, using
 *    @ref App_Info::vendor of the @ref Application (omitted if none).
 * 4. The source tree's `fonts/`, so a program run from a build tree works
 *    without being installed.
 *
 * An application installs its program and those fonts with `retro_install`
 * (`bin/<app>` and `share/<vendor>/fonts`).
 * @return The search path for this process.
 */
std::vector<std::string> font_dirs();

} // namespace FLTKRetro
