// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Default_Button.H
 * Default dialog button: Enter fires it; the label is centered, with no return arrow.
 */

#pragma once
#include <FL/Fl.H>
#include <FL/Fl_Return_Button.H>

namespace FLTKRetro {

/**
 * The default button of a dialog or form.
 *
 * Enter and the keypad Enter press it. @ref style gives it the default-button
 * face and text (`Role::ButtonDefault*`). It draws as a normal button: the
 * label is centered, with no FLTK return arrow. Hidden or inactive, Enter
 * does not fire it.
 */
class Default_Button : public Fl_Return_Button {
public:
    /**
     * Create a default button at @p x, @p y, @p w, @p h with an optional label.
     * @param[in] x,y,w,h Position and size in pixels.
     * @param[in] label Button label; may be null.
     */
    Default_Button(const int x, const int y, const int w, const int h, const char *label = nullptr)
    : Fl_Return_Button(x, y, w, h, label) {}

    /**
     * Handle events; swallow Enter when the button is hidden or inactive.
     * @param[in] event An FLTK event.
     * @return Non-zero if the event was used.
     */
    int handle(const int event) override
    {
        if (event == FL_SHORTCUT &&
            (Fl::event_key() == FL_Enter || Fl::event_key() == FL_KP_Enter) &&
            (!active_r() || !visible_r())) {
            return 0;
        }
        return Fl_Return_Button::handle(event);
    }

protected:
    /** Draw as a normal @c Fl_Button so there is no return-arrow glyph. */
    void draw() override { Fl_Button::draw(); }
};

} // namespace FLTKRetro
