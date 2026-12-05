// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Form.H
 * Small helpers to build forms on the metrics grid.
 *
 * Widgets are plain FLTK widgets; @ref FLTKRetro::style (or @ref FLTKRetro::Dialog::run, which
 * calls it) gives them the theme. New widgets are created with `new` and
 * become children of the current FLTK group.
 *
 * @code
 * FLTKRetro::Form f(16, 28, 240);
 * auto *name = f.field<Fl_Input>("Name");
 * auto *wrap = f.row<Fl_Check_Button>("Wrap lines");
 * @endcode
 */

#pragma once
#include <FLTKRetro/fltkr_metrics.H>

#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Widget.H>

#include <string>

namespace FLTKRetro {

/**
 * Width of @p text in the theme font; `&` in the string is not counted.
 * @param[in] text Label or field text; may be null (treated as empty).
 * @return Width in pixels.
 */
int text_width(const char *text);

/**
 * @p text shortened with `...` so that it is at most @p width pixels wide.
 *
 * Text that fits is returned as it is. Whole UTF-8 characters are kept or
 * dropped, never split. Unlike @ref text_width, `&` is an ordinary character.
 * @param[in] text The text to fit.
 * @param[in] width Available width in pixels, in the theme font.
 * @return @p text, or its longest fitting start followed by `...`; empty if
 *         not even the dots fit.
 */
std::string ellipsize(const std::string &text, int width);

/**
 * Width of a button for @p label: the text plus padding and the drop shadow.
 * @param[in] label Button label; may be null.
 * @return Width in pixels.
 */
int button_width(const char *label);

/**
 * A push button; @p w of 0 sizes it to the label.
 * @param[in] x,y Top-left of the widget, in pixels.
 * @param[in] label Button label; may be null.
 * @param[in] cb Optional click callback.
 * @param[in] data User data passed to @p cb.
 * @param[in] w Width in pixels, or 0 to size to the label.
 * @return A new button (current group owns it).
 */
Fl_Button *button(int x, int y, const char *label, Fl_Callback *cb = nullptr, void *data = nullptr,
                  int w = 0);

/**
 * A heading or static text, left aligned, one label row high.
 * @param[in] x,y,w Position and width in pixels.
 * @param[in] text Label; may be null.
 * @return A new box (current group owns it).
 */
Fl_Box *label(int x, int y, int w, const char *text);

/** Lays widgets out top to bottom in one column. */
class Form {
public:
    /**
     * Start a column at @p x, @p y with width @p w, all in pixels.
     * @param[in] x,y Left-top of the column, in pixels.
     * @param[in] w Column width in pixels.
     */
    Form(const int x, const int y, const int w) : x_(x), y_(y), w_(w) {}

    /**
     * A field with its label in a row above it.
     *
     * When @ref form_hotkeys is on, `"&Name"` focuses the field with Alt+N.
     * @param[in] label Field label; may be null.
     * @param[in] h Field height in pixels; default @ref metrics::field_h.
     * @return A new widget of type @p T (current group owns it).
     */
    template <class T> T *field(const char *label, int h = metrics::field_h())
    {
        auto *t = new T(x_, y_ + metrics::label_h(), w_, h, label);
        t->align(FL_ALIGN_TOP_LEFT);
        y_ += metrics::label_h() + h + metrics::gap();
        return t;
    }

    /**
     * A check or radio row; consecutive rows touch and form one cluster.
     * @param[in] label Row label; may be null.
     * @return A new widget of type @p T (current group owns it).
     */
    template <class T> T *row(const char *label)
    {
        auto *t = new T(x_, y_, w_, metrics::check_h(), label);
        y_ += metrics::check_h();
        return t;
    }

    /**
     * A heading at the current position, then advance by one label row.
     * @param[in] text Heading text; may be null.
     * @return A new box (current group owns it).
     */
    Fl_Box *heading(const char *text);

    /**
     * Advance the insertion point by @p g pixels (default @ref metrics::gap).
     * @param[in] g Extra vertical space in pixels.
     */
    void gap(const int g = metrics::gap()) { y_ += g; }

    /**
     * Advance the insertion point by @p h pixels after placing something by hand at @ref y.
     * @param[in] h Height of the hand-placed widget, in pixels.
     */
    void skip(const int h) { y_ += h; }

    /**
     * Left edge of the column, in pixels.
     * @return The column x.
     */
    [[nodiscard]] int x() const { return x_; }

    /**
     * Next insertion y, in pixels (below the last placed widget).
     * @return The next insertion y.
     */
    [[nodiscard]] int y() const { return y_; }

    /**
     * Column width, in pixels.
     * @return The column width.
     */
    [[nodiscard]] int w() const { return w_; }

private:
    int x_, y_, w_;
};

} // namespace FLTKRetro
