// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file fltkr_fonts.H
 * The interface font: one fixed-width face whose character cell sets the layout grid.
 *
 * Every label, menu, field, and editor uses this face. The IBM VGA faces are
 * TrueType files in `fonts/` (CC BY-SA 4.0, see `fonts/README.md`), registered
 * with the system font library FLTK draws with (fontconfig on X11 and Wayland,
 * GDI on Windows, CoreText on macOS). `"courier"` is FLTK's own fixed font. An
 * application can add faces of its own with @ref FLTKRetro::add_font. A widget
 * can use any face in the list with @ref FLTKRetro::load_font, without changing
 * the interface font.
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

/** One bundled, built-in, or registered face. */
struct Font_Face {
    const char *id{};       ///< Identifier for `--font` and @ref set_font, e.g. `"vga8x16"`.
    const char *name{};     ///< Menu and dialog name, e.g. `"IBM VGA 8x16"`.
    const char *family{};   ///< Family name in the font file; empty for courier.
    const char *file{};     ///< File name in a font directory; empty for courier.
    int size{};             ///< Pixel-exact FLTK size (one font pixel per screen pixel), or the default size.
    bool sharp_only = false;   ///< true when only whole multiples of @ref size are accepted (bitmap faces).
};

/**
 * The faces, with the default (`vga8x16`) first: the built-in ones, then those added with @ref FLTKRetro::add_font.
 *
 * References into the list stay valid when faces are added.
 * @return A reference to the list.
 */
const std::vector<Font_Face> &font_faces();

/**
 * Register a TrueType face so it can be used like a bundled one.
 *
 * The file is looked up in @ref font_dirs and added to the system font
 * library for this process. Afterwards the face is in @ref font_faces, so
 * @ref set_font, `--font`, the saved settings and @ref choose_font accept
 * its id. Unless @ref Font_Face::sharp_only is set,
 * every size in @ref FONT_SIZE_MIN .. @ref FONT_SIZE_MAX is accepted.
 *
 * Call it after constructing the @ref Application and before
 * @ref Application::start, so the command line and the saved settings can
 * name the face. Returns false, and nothing is registered, when the id is
 * empty, not made of letters, digits, `-` and `_`, or already used, when
 * @p face has no family or file, when its file is not a plain file name,
 * when its size is out of range, when the file cannot be found or loaded,
 * or when 32 faces are registered.
 * @param[in] face The face; the strings are copied. An empty @c name is the id.
 * @param[out] error Optional reason when the result is false.
 * @return true if the face was registered.
 */
bool add_font(const Font_Face &face, std::string *error = nullptr);

/**
 * Add a font file for this process without making it an interface face.
 *
 * For faces that a widget draws with, such as an editor's text font or a
 * document font, that should not be offered as the interface font (they are
 * not added to @ref font_faces). A relative @p file is looked up in
 * @ref font_dirs, an absolute one is used as it is.
 *
 * With fontconfig, a non-empty @p family replaces the family name stored in
 * the file, for this process. Give each file, or each set of styles, a family
 * of its own, and FLTK opens exactly that file: never an installed font of
 * the same name, nor another weight of the family. Windows and macOS cannot
 * rename a font: there @p family is ignored and the file's own family name
 * applies.
 *
 * Then give the face an FLTK font number with `Fl::set_font(n, name)`. On
 * X11, Wayland and Windows, @c name is FLTK's style letter (`' '` regular,
 * `'B'` bold, `'I'` italic, `'P'` bold italic) followed by the family name;
 * on macOS it is the family name itself, without a style letter. The string
 * must live as long as it is used.
 *
 * @code
 * FLTKRetro::add_font_dir(MY_SOURCE_DIR "/fonts");
 * FLTKRetro::add_font_file("Mono/Mono-Regular.ttf", "MyApp Mono");
 * Fl::set_font(MY_FONT, " MyApp Mono");
 * @endcode
 *
 * @param[in] file The file: a path relative to a font directory, or absolute.
 * @param[in] family The family name to open it by; empty keeps the file's own.
 * @param[out] error Optional reason when the result is false.
 * @return true if the file was found and added.
 */
bool add_font_file(const std::string &file, const std::string &family = "", std::string *error = nullptr);

/**
 * Search @p dir for font files too, after the other @ref font_dirs.
 *
 * For example the application's own source tree, so it finds its fonts when
 * it runs from a build directory.
 * @param[in] dir A directory; empty is ignored.
 */
void add_font_dir(const std::string &dir);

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
 * would blur them. Other fonts (courier, registered outline faces) take any
 * size in @ref FONT_SIZE_MIN .. @ref FONT_SIZE_MAX.
 * @param[in] f The face to test.
 * @return @ref Font_Face::sharp_only of @p f (true for the bundled VGA faces).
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
 * A face's own FLTK font number, loading the file if needed.
 *
 * Use this when a widget should draw in a face other than the interface
 * font (@ref set_font): pass the result to @c labelfont or @c textfont, and
 * the face's @ref Font_Face::size to @c labelsize or @c textsize. Drawing
 * with the returned number does not change the interface font.
 * @param[in] id Face identifier, e.g. `"vga9x8"`.
 * @param[out] error Optional reason when the result is -1.
 * @return An @c Fl_Font, or -1 if the face cannot be loaded.
 * @see set_font, find_font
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
 * measuring text (@ref text_width) is safe at any time. The numbers
 * `font() + FL_BOLD`, `+ FL_ITALIC` and `+ FL_BOLD_ITALIC` are the same face,
 * so widgets that add a style to their font (Fl_Help_View, style tables) work
 * with it; so are FL_HELVETICA and its styles, FLTK's default font.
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
 * 5. The directories added with @ref add_font_dir.
 *
 * An application installs its program and those fonts with `retro_install`
 * (`bin/<app>` and `share/<vendor>/fonts`).
 * @return The search path for this process.
 */
std::vector<std::string> font_dirs();

} // namespace FLTKRetro
