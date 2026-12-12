// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Pane.H
 * A Turbo Vision window frame around one view.
 *
 * A double-line border when active (single when not), the title centered on
 * the top line, the close box `"[■]"` on the left (not on a pane that is not
 * closable), the window number and zoom
 * box `"[↑]"` on the right, and an optional footer on the bottom line (an
 * editor shows `"12:5"` there).
 */

#pragma once
#include <FLTKRetro/FLTKRetro_Rect.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl_Group.H>

#include <functional>
#include <string>

namespace FLTKRetro {

/** A framed pane that holds one content widget on a @ref Surface. */
class Pane : public Fl_Group {
public:
    /**
     * Create a pane at @p x, @p y, @p w, @p h with @p title, on @p surface.
     * @param[in] x,y,w,h Position and size in pixels.
     * @param[in] title Title shown on the top frame; may be null.
     * @param[in] surface Color surface for the frame and the content.
     */
    Pane(int x, int y, int w, int h, const char *title, Surface surface = Surface::Window);

    /**
     * Set the view widget; it fills the frame and resizes with it.
     *
     * The pane takes ownership of @p w and adds it as a child. A previous
     * content widget is removed and deleted with @c Fl::delete_widget
     * (deferred until the event loop is idle). @p w may be null to clear.
     * @param[in] w The new content widget.
     */
    void content(Fl_Widget *w);

    /**
     * The current content widget, or nullptr.
     * @return The view; owned by this pane.
     */
    [[nodiscard]] Fl_Widget *content() const { return content_; }

    /**
     * Set the smallest content size the view needs (0 by 0: any).
     *
     * The desktop never makes the pane smaller than that plus its frame, or
     * than the grid's @ref metrics::pane_min_w by @ref metrics::pane_min_h.
     * @param[in] s Minimum content size in pixels.
     */
    void content_min(const Size s) { content_min_ = s; }

    /**
     * The smallest size of this pane, including the frame, in pixels.
     * @return The minimum width and height.
     */
    [[nodiscard]] Size min_size() const;

    /**
     * Set the title shown on the top frame and redraw.
     * @param[in] t The new title.
     */
    void title(const std::string &t);

    /**
     * The current title.
     * @return The title string.
     */
    [[nodiscard]] const std::string &title() const { return title_; }

    /**
     * Set the footer on the bottom frame (for example `"12:5"`) and redraw.
     * @param[in] f The footer text; empty hides it.
     */
    void footer(const std::string &f);

    /**
     * Set the window number shown at the top right; 0 hides it.
     * @param[in] n The number, usually 1..9.
     */
    void number(int n);

    /**
     * The window number, or 0 if hidden.
     * @return The number last passed to @ref number.
     */
    [[nodiscard]] int number() const { return number_; }

    /**
     * Mark the pane selected (active) or not, and redraw the frame.
     * @param[in] a true for the active pane.
     */
    void selected(bool a);

    /**
     * Whether this is the active pane.
     * @return true if selected.
     */
    [[nodiscard]] bool selected() const { return selected_; }

    /**
     * Set whether the pane is zoomed; the zoom box shows `"↕"` instead of `"↑"`.
     * @param[in] z true if this pane fills the desktop.
     */
    void zoomed(bool z);

    /**
     * Set whether the user can close this pane (default true).
     *
     * A pane that cannot be closed has no close box on its frame, and
     * @ref Desktop::close_active and @ref Desktop::close_all leave it open.
     * The flag stays with the pane when it is swapped, moved by a split, or
     * given a new view (@ref Desktop::change_kind, @ref Desktop::rebuild).
     * @param[in] c false to keep the pane open.
     */
    void closable(bool c);

    /**
     * Whether the user can close this pane.
     * @return true unless @ref closable was set to false.
     */
    [[nodiscard]] bool closable() const { return closable_; }

    /**
     * The surface this pane was created with.
     * @return The color surface.
     */
    [[nodiscard]] Surface surface() const { return surface_; }

    /**
     * What kind of view this is (e.g. `"editor"`).
     *
     * The desktop uses it to clone a view on split and to write the layout.
     */
    std::string kind;

    /** Called when the close box is clicked (never for a pane that is not @ref closable); may delete this pane. */
    std::function<void(Pane *)> on_close;

    /** Called when the zoom box is clicked. */
    std::function<void(Pane *)> on_zoom;

    /**
     * Resize the frame and its content inset.
     * @param[in] x,y,w,h New position and size in pixels.
     */
    void resize(int x, int y, int w, int h) override;

    /**
     * Handle clicks on the close and zoom boxes when this pane is selected.
     * @param[in] event An FLTK event.
     * @return Non-zero if the event was used.
     */
    int handle(int event) override;

    /**
     * The pane holding @p w (@p w itself, or its nearest @ref Pane parent), or nullptr.
     * @param[in] w A widget; may be null.
     * @return The enclosing pane, or nullptr.
     */
    static Pane *of(Fl_Widget *w);

protected:
    /** Draw the frame, title, icons, footer, and children. */
    void draw() override;

private:
    [[nodiscard]] Fl_Color frame_color() const;
    [[nodiscard]] Rect close_box() const;
    [[nodiscard]] Rect zoom_box() const;

    std::string title_;
    std::string footer_;
    int number_ = 0;
    bool selected_ = false;
    bool zoomed_ = false;
    bool closable_ = true;
    Surface surface_;
    Fl_Widget *content_ = nullptr;
    Size content_min_;
};

} // namespace FLTKRetro
