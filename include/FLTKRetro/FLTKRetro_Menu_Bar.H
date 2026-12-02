// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Menu_Bar.H
 * Menu bar of the IDE frame: F10, colored hotkeys, and check marks.
 */

#pragma once
#include <FL/Fl_Menu_Bar.H>

#include <string>

namespace FLTKRetro {

/**
 * Escape a string so it can be used as one @c Fl_Menu_::add() item label.
 *
 * `Fl_Menu_::add()` treats `/` as a path separator and `&` as the hotkey
 * marker; this function inserts the backslashes those characters need.
 * @param[in] text Raw label text.
 * @return The escaped copy.
 */
std::string menu_escape(const std::string &text);

/**
 * Whether unmodified menu shortcuts run while a text-input widget has focus.
 *
 * The default is false: Ins, Del, Space, letters, and other keys without
 * Ctrl, Alt, or Meta do not activate a menu item while a @c Fl_Input,
 * @c Fl_Text_Editor, or @c Fl_Text_Display has focus. Ctrl, Alt, Meta,
 * and function keys (F1-F12) still run. Set true to use FLTK's usual
 * global shortcuts.
 * @param[in] allow true to let plain menu shortcuts run while typing.
 */
void menu_shortcuts_when_typing(bool allow);

/**
 * The current menu-shortcut-while-typing policy.
 * @return true if plain menu shortcuts run while a text-input widget has focus.
 */
bool menu_shortcuts_when_typing();

/**
 * Whether a menu shortcut with @p key and @p modifiers should run while a
 * text-input widget has focus, given @ref menu_shortcuts_when_typing.
 * @param[in] key An FLTK key (for example @c FL_Delete or @c 'n').
 * @param[in] modifiers A mask of @c FL_CTRL, @c FL_ALT, @c FL_META, @c FL_SHIFT, @c FL_COMMAND.
 * @return true if the shortcut should activate a menu item.
 */
bool menu_shortcut_ok(int key, int modifiers);

/**
 * Menu bar that opens with F10 and draws `&` hotkeys in the hotkey color.
 *
 * Toggle and radio items are marked with a check, not FLTK's default
 * glyphs. Add items with @c Fl_Menu_::add (not a static array), so @ref style
 * can set their label type.
 */
class Menu_Bar : public Fl_Menu_Bar {
public:
    /**
     * Create a menu bar at @p x, @p y, @p w, @p h in pixels.
     * @param[in] x,y,w,h Position and size in pixels.
     */
    Menu_Bar(int x, int y, int w, int h);

    /** Destroy the menu bar. */
    ~Menu_Bar() override;

    /**
     * Handle events; F10 with no modifiers opens the first menu.
     * @param[in] event An FLTK event.
     * @return Non-zero if the event was used.
     */
    int handle(int event) override;

    /** Open the first menu (F10, or a status-line action). */
    void open();

protected:
    /** Draw the bar, restyling items first if they have changed. */
    void draw() override;
};

} // namespace FLTKRetro
