// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Tabs.H
 * Text-mode tabs: the chosen tab is a box open into the page frame.
 */

#pragma once
#include <FLTKRetro/FLTKRetro_Rect.H>

#include <FL/Fl_Tabs.H>

namespace FLTKRetro {

/**
 * Tabs drawn the text-mode way.
 *
 * The chosen tab is a single-line box open into the page's frame; the
 * others are plain labels on the frame's top line. Place pages as children
 * at `y() + bar_h()`, the full width.
 *
 * @code
 * +-------+
 * | Lists |  Multi   Tree
 * +-+     +-----------------+
 * |  (the page)             |
 * @endcode
 */
class Tabs : public Fl_Tabs {
public:
    /**
     * Create a tab widget at @p x, @p y, @p w, @p h in pixels.
     * @param[in] x,y,w,h Position and size in pixels.
     */
    Tabs(const int x, const int y, const int w, const int h) : Fl_Tabs(x, y, w, h) {}

    /**
     * Height of the tab row: one text row plus the frame lines, in pixels.
     * @return The row height from the current metrics grid.
     */
    static int bar_h();

    /**
     * The child whose tab contains the point (@p event_x, @p event_y), or null.
     * @param[in] event_x X coordinate in pixels.
     * @param[in] event_y Y coordinate in pixels.
     * @return The page widget, or nullptr.
     */
    Fl_Widget *which(int event_x, int event_y) override;

    /**
     * Handle events; Alt+letter picks a tab only when @ref form_hotkeys is on.
     * @param[in] event An FLTK event.
     * @return Non-zero if the event was used.
     */
    int handle(int event) override;

protected:
    /** Draw the tab row and the page frame. */
    void draw() override;

private:
    [[nodiscard]] Rect tab_rect(int i) const;
};

} // namespace FLTKRetro
