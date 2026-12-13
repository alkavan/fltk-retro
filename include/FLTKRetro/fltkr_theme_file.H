// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file fltkr_theme_file.H
 * Theme files: a scheme as plain text, one `role = color` line per role.
 *
 * @code
 * # Comments start with # or ;
 * name        = Night Shift
 * description = Turbo, with a blue editor
 * base        = turbo            (roles you omit inherit from this: classic, turbo, mono, synthwave84, phosphor-night, pink-kitty)
 * win_bg      = Blue             (a palette name, any case, or an index 0..15)
 * win_text    = 15
 * palette.Blue = #3050A0         (optional: the RGB value of a palette color)
 * @endcode
 *
 * The themes folder holds `<id>.theme` files; the file name is the scheme id.
 * @ref FLTKRetro::Application keeps it at @ref FLTKRetro::Settings::data_path + `"themes/"` and
 * fills it with the built-in schemes the first time.
 */

#pragma once
#include <FLTKRetro/fltkr_theme.H>

#include <string>
#include <vector>

namespace FLTKRetro {

/**
 * Parse theme text into a scheme.
 *
 * @p out starts as the base scheme (`classic` when none is named) with that
 * base's palette; @p id becomes @p out's id. Problems such as
 * `"line 7: 'Pink' is not a palette color"` go to @p problems: unknown roles
 * are ignored, and bad colors keep the base color.
 * @param[in] text Theme file contents.
 * @param[in] id Scheme id to assign (usually the file stem).
 * @param[out] out The parsed scheme.
 * @param[out] problems Optional list of parse issues.
 * @return true when there were no problems.
 */
bool parse_theme(const std::string &text, const std::string &id, Scheme &out,
                 std::vector<std::string> *problems = nullptr);

/**
 * Serialize @p s: every role, grouped, with a header.
 *
 * Palette colors are written only when they differ from the standard CGA
 * values (or, when a base is named, from that base).
 * @param[in] s The scheme to write.
 * @return The theme file text.
 */
std::string theme_text(const Scheme &s);

/**
 * Read a `.theme` file; the scheme id is the file stem.
 *
 * Problems are prefixed with the file name (`"mine.theme: line 7: ..."`).
 * @param[in] path Path to the file.
 * @param[out] out The parsed scheme on success.
 * @param[out] problems Optional list of read or parse issues.
 * @return true when the file was read with no problems.
 * @see parse_theme
 */
bool read_theme_file(const std::string &path, Scheme &out, std::vector<std::string> *problems = nullptr);

/**
 * Write @p s to @p path with @ref theme_text, replacing the file if it exists.
 * @param[in] path Destination path.
 * @param[in] s The scheme to write.
 * @param[out] error Optional reason when the result is false.
 * @return true if the file was written.
 */
bool write_theme_file(const std::string &path, const Scheme &s, std::string *error = nullptr);

/**
 * Turn a display name into a scheme id: letters, digits, `-`, and `_`, in lower case.
 *
 * Spaces become `-`. The result is empty when nothing usable is left.
 * @param[in] name A display name such as `"Night Shift!"`.
 * @return An id such as `"night-shift"`.
 */
std::string theme_id(const std::string &name);

/**
 * Path of `<dir>/<id>.theme`.
 * @param[in] dir Themes folder.
 * @param[in] id Scheme id (file stem).
 * @return The file path.
 */
std::string theme_path(const std::string &dir, const std::string &id);

/**
 * Write the built-in schemes into @p dir as `.theme` files.
 *
 * Files that do not exist yet are written; existing files are left alone
 * unless @p replace is true. With @p replace, a file that differs from the
 * built-in text is copied to `<id>.theme.bak` first, then rewritten. The
 * folder is created if needed.
 * @param[in] dir Themes folder.
 * @param[in] replace Rewrite built-in files that already exist.
 * @return How many files were written.
 */
int install_default_themes(const std::string &dir, bool replace = false);

/**
 * Read every `*.theme` in @p dir, sorted by id.
 *
 * A file that parses with problems is still included if it could be read.
 * @param[in] dir Themes folder.
 * @param[out] problems Optional list of issues from each file.
 * @return The schemes that were read.
 */
std::vector<Scheme> find_themes(const std::string &dir, std::vector<std::string> *problems = nullptr);

/**
 * Load every theme in @p dir with @ref find_themes and @ref set_schemes.
 * @param[in] dir Themes folder.
 * @param[out] problems Optional list of issues from each file.
 * @return The number of themes found.
 */
int load_themes(const std::string &dir, std::vector<std::string> *problems = nullptr);

} // namespace FLTKRetro
