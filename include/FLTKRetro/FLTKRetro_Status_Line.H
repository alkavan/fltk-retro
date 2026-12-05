// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Status_Line.H
 * Bottom hint line: `~F2~ Save` keys, clickable actions, and a timed message.
 */

#pragma once
#include <FLTKRetro/FLTKRetro_Rect.H>

#include <FL/Fl_Widget.H>

#include <functional>
#include <string>
#include <vector>

namespace FLTKRetro {

/**
 * Bottom line of a Turbo Vision style window: hints, a message, and a fixed info string.
 *
 * Text between `~` in a hint is drawn in the status hotkey color
 * (`~F2~ Save`). A hint may carry a shortcut and an action so it works both
 * as a key and as a click target. @ref message appears after the hints and
 * clears itself after a few seconds; @ref info stays until replaced. A
 * message has priority over the info text: while one is shown and does not
 * fit before it, the info text is not drawn, and a message that is still too
 * long ends in `...`.
 */
class Status_Line : public Fl_Widget {
public:
    /**
     * Create a status line at @p x, @p y, @p w, @p h in pixels.
     * @param[in] x,y,w,h Position and size in pixels.
     */
    Status_Line(int x, int y, int w, int h);

    /** Destroy the status line and cancel a pending message timer. */
    ~Status_Line() override;

    /**
     * Append a hint on the left.
     *
     * @p shortcut is an FLTK key combination (0 if the hint is not a key).
     * When @p action is set, a click or the shortcut runs it.
     * @param[in] hint Label, with `~key~` around the hotkey text.
     * @param[in] shortcut FLTK shortcut, or 0.
     * @param[in] action Optional callback.
     */
    void add(const std::string &hint, int shortcut = 0, std::function<void()> action = {});

    /** Remove every hint added with @ref add. */
    void clear();

    /**
     * Show a temporary message after the hints; it disappears after @p seconds.
     * @param[in] text Message to show.
     * @param[in] seconds How long it stays; default 5.
     */
    void message(const std::string &text, double seconds = 5.0);

    /**
     * Set a right-aligned string that stays (for example the current scheme).
     * @param[in] text The info string; empty clears it.
     */
    void info(const std::string &text);

    /**
     * Handle clicks and shortcuts on the hints.
     * @param[in] event An FLTK event.
     * @return Non-zero if the event was used.
     */
    int handle(int event) override;

    /** Draw the hints, message, and info. */
    void draw() override;

private:
    struct Item {
        std::string hint;
        int shortcut;
        std::function<void()> action;
        Rect hit;   // set by draw()
    };
    static void clear_cb(void *data);
    std::vector<Item> items_;
    std::string message_, info_;
};

} // namespace FLTKRetro
