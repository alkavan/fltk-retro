// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Memo_View.H
 * A themed plain-text editor that owns its text buffer.
 */

#pragma once

#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Editor.H>

#include <string>

namespace FLTKRetro {

/**
 * A themed memo: a plain @c Fl_Text_Editor that owns its @c Fl_Text_Buffer.
 *
 * Use this for ordinary text in a pane or a dialog. (Highlighted source
 * belongs in @ref Code_Editor.) @ref apply_theme updates colors and the
 * font after a scheme or font change. @ref take_over copies the text, the
 * caret, and the scroll position when @ref Desktop::rebuild replaces the
 * view, so the application does not have to reload the buffer itself.
 */
class Memo_View : public Fl_Text_Editor, public Themed {
public:
    /**
     * Create an empty memo at @p x, @p y, @p w, @p h in pixels.
     * @param[in] x,y,w,h Position and size in pixels.
     * @param[in] surface Surface colors to use (a window, a tool pane, or a dialog).
     */
    Memo_View(int x, int y, int w, int h, Surface surface = Surface::Window);

    /** Detach the owned buffer and destroy the memo. */
    ~Memo_View() override;

    /**
     * The surface this memo is drawn on.
     * @return The surface passed to the constructor or @ref surface "surface()".
     */
    [[nodiscard]] Surface surface() const { return surface_; }

    /**
     * Use @p s for the memo colors and restyle.
     * @param[in] s The new surface.
     */
    void surface(Surface s);

    /**
     * Replace the text and move the caret to the start.
     * @param[in] s The new contents.
     */
    void text(const std::string &s);

    /**
     * The current text.
     * @return A copy of the buffer contents.
     */
    [[nodiscard]] std::string text() const;

    /** Apply the current scheme and font to the memo. */
    void apply_theme() override;

    /**
     * Copy the text, caret, and scroll position from @p old when it is a
     * @ref Memo_View.
     * @param[in] old The view being replaced; may be null or a different type.
     */
    void take_over(Fl_Widget *old) override;

private:
    Fl_Text_Buffer buf_;
    Surface surface_ = Surface::Window;
};

} // namespace FLTKRetro
