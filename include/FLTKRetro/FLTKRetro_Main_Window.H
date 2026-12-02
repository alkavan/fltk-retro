// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Main_Window.H
 * The IDE frame: a menu bar, the desktop of split panes, and a status line.
 */

#pragma once
#include <FLTKRetro/FLTKRetro_Desktop.H>
#include <FLTKRetro/FLTKRetro_Menu_Bar.H>
#include <FLTKRetro/FLTKRetro_Status_Line.H>

#include <FL/Fl_Double_Window.H>

namespace FLTKRetro {

/**
 * Top-level window that owns the menu bar, desktop, and status line.
 *
 * The window owns those three children and deletes them with itself.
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
     * The status line at the bottom (owned by this window).
     * @return The status line; never null after construction.
     */
    [[nodiscard]] Status_Line *status_line() const { return status_; }

    /**
     * Add the standard Window commands under @p title.
     *
     * Split, close, close all, zoom, next, previous, swap, rotate, equal
     * sizes, and "Change View" with every registered kind (add kinds first).
     * Kind labels are shown as given: `/` and `&` are literal characters.
     * @param[in] title Menu path, default `"&Window"`.
     */
    void add_window_menu(const char *title = "&Window");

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
    static void grow_cb(void *data);

    Menu_Bar *menu_;
    Desktop *desktop_;
    Status_Line *status_;
};

} // namespace FLTKRetro
