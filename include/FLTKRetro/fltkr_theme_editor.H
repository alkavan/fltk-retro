// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file fltkr_theme_editor.H
 * Modal dialog to pick, edit, save, and reset theme files.
 */

#pragma once
#include <string>

namespace FLTKRetro {

/**
 * Run the theme editor on the themes in @p dir (typically @ref Application::themes_dir).
 *
 * The dialog is modal. Roles can be remapped to other palette colors and are
 * shown live in every open window. Save, Save As, Revert, Delete (a theme of
 * the user's own), and Reset (restore the built-in default files) write
 * `*.theme` files in @p dir. When it closes, the picked theme is the current
 * scheme, with its saved colors (unsaved changes are offered for saving
 * first), and every window is restyled.
 * @param[in] dir Folder of `*.theme` files.
 * @return true if the current scheme or the list of themes changed.
 */
bool edit_themes(const std::string &dir);

} // namespace FLTKRetro
