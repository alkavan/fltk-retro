// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Main_Window.H
 * The IDE frame: a menu bar, an optional toolbar, the desktop of split panes, and a status line.
 */

#pragma once
#include <FLTKRetro/FLTKRetro_Desktop.H>
#include <FLTKRetro/FLTKRetro_Menu_Bar.H>
#include <FLTKRetro/FLTKRetro_Status_Line.H>

#include <FL/Enumerations.H>
#include <FL/Fl_Double_Window.H>

#include <string>
#include <vector>

namespace FLTKRetro {

/**
 * Keyboard shortcuts of the Window menu, as FLTK shortcut codes.
 *
 * The defaults are the ones the menu has always had, except Swap, which is
 * F7, and Swap with Previous, which is Shift+F7. Set a member to another
 * code (for example `FL_F + 8`) to move a command, or to 0 to leave it
 * without a shortcut.
 */
struct Window_Keys {
    int split_columns = FL_CTRL + '\\';        ///< Split Vertically (side by side).
    int split_rows = FL_CTRL + '-';            ///< Split Horizontally (stacked).
    int zoom = FL_F + 5;                       ///< Zoom the active pane.
    int next = FL_F + 6;                       ///< Next pane.
    int previous = FL_SHIFT + FL_F + 6;        ///< Previous pane.
    int swap = FL_F + 7;                       ///< Swap with the next pane.
    int swap_previous = FL_SHIFT + FL_F + 7;   ///< Swap with the previous pane.
    int rotate = 0;                            ///< Rotate Split.
    int equalize = 0;                          ///< Equal Sizes.
    int close = FL_ALT + FL_F + 3;             ///< Close the active pane.
    int close_all = 0;                         ///< Close All.
};

/**
 * A row of keyboard help: a key and what it does.
 *
 * An empty @p key makes @p action a section heading.
 */
struct Key_Line {
    std::string key;      ///< Key text ("F5", "Ctrl+-"), or empty for a heading.
    std::string action;   ///< What the key does, or the heading title.
};

/**
 * Format an FLTK shortcut as "F5", "Ctrl+-", "Shift+F6", or "Alt+F3".
 * @param[in] shortcut An FLTK shortcut code.
 * @return The text, or an empty string if @p shortcut is 0.
 */
std::string shortcut_text(int shortcut);

/**
 * Status-line hints for the Window-menu keys that appear on the footer.
 *
 * Each hint is `~key~ Label` with a short label, in this order: Zoom, Next,
 * Swap, VSplit, Close, then Rotate / Equal / CloseAll when they have a
 * shortcut. Previous pane, horizontal split, and Swap with Previous stay on
 * the menu and in @ref standard_key_help, but are not listed here. A key set
 * to 0 is omitted.
 * @param[in] keys The Window-menu shortcuts.
 * @return Hints in status-line order.
 */
std::vector<std::string> window_status_hints(const Window_Keys &keys);

/**
 * Keyboard-help rows for the Window-menu keys in @p keys (a key set to 0 is
 * omitted), plus the standard pane, menu, dialog, editing, and Esc rows.
 * @param[in] keys The Window-menu shortcuts.
 * @return Rows with section headings, ready for @ref keys_help.
 */
std::vector<Key_Line> standard_key_help(const Window_Keys &keys = {});

/**
 * Show a keyboard-help dialog listing @p lines, grouped by headings, with
 * the keys in an aligned column. Section headings are rows whose key is empty.
 * @param[in] lines Rows to list.
 * @param[in] title Dialog title; default `"Keyboard"`.
 */
void keys_help(const std::vector<Key_Line> &lines, const char *title = "Keyboard");

/**
 * Top-level window that owns the menu bar, desktop, and status line.
 *
 * The window owns those three children and deletes them with itself, and the
 * toolbar if the application adds one.
 */
class Main_Window : public Fl_Double_Window {
public:
    /**
     * Create a frame of @p w by @p h pixels with @p title.
     * @param[in] w,h Initial size in pixels.
     * @param[in] title Window title; may be null.
     */
    Main_Window(int w, int h, const char *title);

    /** Destroy the frame and its owned bars and desktop. */
    ~Main_Window() override;

    /**
     * The menu bar at the top (owned by this window).
     * @return The bar; never null after construction.
     */
    [[nodiscard]] Menu_Bar *menu_bar() const { return menu_; }

    /**
     * The desktop that fills the area between the bars (owned by this window).
     * @return The desktop; never null after construction.
     */
    [[nodiscard]] Desktop *desktop() const { return desktop_; }

    /**
     * Put @p bar between the menu bar and the desktop, across the full width.
     *
     * The window takes ownership. The bar keeps the height it has; if that
     * depends on the font (button rows do), make it a @ref Themed widget that
     * resizes itself in @ref Themed::apply_theme: @ref refresh restyles the
     * window and then lays it out again. Call once.
     * @param[in] bar The toolbar; a null pointer is ignored.
     */
    void set_toolbar(Fl_Widget *bar);

    /**
     * The toolbar set with @ref set_toolbar.
     * @return The bar, or null if there is none.
     */
    [[nodiscard]] Fl_Widget *toolbar() const { return toolbar_; }

    /**
     * The status line at the bottom (owned by this window).
     * @return The status line; never null after construction.
     */
    [[nodiscard]] Status_Line *status_line() const { return status_; }

    /**
     * Add the standard Window commands under @p title.
     *
     * Split, close, close all, zoom, next, previous, swap, swap with
     * previous, rotate, equal sizes, and "Change View" with every registered
     * kind (add kinds first). Kind labels are shown as given: `/` and `&`
     * are literal characters. The keys are kept so @ref add_window_hints and
     * @ref window_keys can use them.
     * @param[in] title Menu path, default `"&Window"`.
     * @param[in] keys Shortcuts for the commands; the default is @ref Window_Keys as it is.
     */
    void add_window_menu(const char *title = "&Window", const Window_Keys &keys = {});

    /**
     * The Window-menu shortcuts last passed to @ref add_window_menu.
     * @return The keys; the defaults if the menu has not been added yet.
     */
    [[nodiscard]] const Window_Keys &window_keys() const { return keys_; }

    /**
     * Append status-line hints for Zoom, Next, Swap, VSplit, and Close (and
     * Rotate / Equal / CloseAll when they have a shortcut).
     *
     * Previous pane, horizontal split, and Swap with Previous stay on the
     * menu and in the F1 help, but are left off the status line. A key set
     * to 0 is omitted, so a changed or disabled shortcut is shown correctly.
     * Call after @ref add_window_menu, where the hints should appear among
     * the application's own. Clicks run the same commands as the menu; the
     * keys themselves stay on the menu.
     */
    void add_window_hints() const;

    /**
     * Rebuild the bars, panes, and views on the current metrics grid.
     *
     * Call after @ref set_font so existing widgets pick up the new cell size.
     */
    void refresh();

    /**
     * Keep the window at least as large as the desktop's minimum.
     *
     * Sets @c size_range() and grows the window if needed (the panes'
     * minimum sizes). The desktop calls it after every layout change.
     */
    void fit_desktop();

    /**
     * Handle events; Alt+1..9 activates a pane by number.
     *
     * An Esc that no widget uses is ignored, so it does not close the window.
     * @param[in] event An FLTK event.
     * @return Non-zero if the event was used.
     */
    int handle(int event) override;

    /**
     * Resize the frame; never smaller than the panes need, even if the window manager asks.
     * @param[in] x,y,w,h Requested position and size in pixels.
     */
    void resize(int x, int y, int w, int h) override;

private:
    [[nodiscard]] Size min_window_size() const;
    void place() const;
    static void grow_cb(void *data);

    Menu_Bar *menu_;
    Fl_Widget *toolbar_ = nullptr;
    Desktop *desktop_;
    Status_Line *status_;
    Window_Keys keys_;
};

} // namespace FLTKRetro
