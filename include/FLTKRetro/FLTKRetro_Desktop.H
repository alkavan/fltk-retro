// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Desktop.H
 * The desktop: panes in a split layout that changes at runtime.
 *
 * Split the active pane into columns or rows, drag a divider, close, zoom
 * (F5), cycle (F6), swap, and rotate; the layout reads and writes as text
 * (@ref FLTKRetro::Split_Tree).
 *
 * Views come from a factory, by kind: the app registers kinds (`"editor"`,
 * `"output"`) and the desktop asks for a new view when a split or a layout
 * string needs one.
 */

#pragma once
#include <FLTKRetro/FLTKRetro_Pane.H>
#include <FLTKRetro/FLTKRetro_Split_Tree.H>

#include <FL/Fl_Group.H>

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace FLTKRetro {

/** A view to place in a pane: the content widget, its title, surface, and minimum size. */
struct View {
    /** An empty view (no widget). */
    View() = default;

    /**
     * A view whose @p w is the content widget.
     *
     * The pane takes ownership of @p w when the desktop installs the view.
     * @param[in] w Content widget.
     * @param[in] t Title for the pane frame.
     * @param[in] s Color surface.
     * @param[in] m Smallest content size in pixels; `{0, 0}` means any.
     */
    View(Fl_Widget *w, std::string t, const Surface s = Surface::Window, const Size m = {})
        : widget(w), title(std::move(t)), surface(s), min(m) {}

    Fl_Widget *widget = nullptr;   ///< The content; the pane owns it once installed.
    std::string title;             ///< Title shown on the pane frame.
    Surface surface = Surface::Window;  ///< Color surface of the pane.
    Size min;                      ///< The content's smallest size (a form's full width); 0 means any.
};

/**
 * A group of split panes; the application registers view kinds and opens them by name.
 *
 * The desktop owns its @ref Pane children. The destructor deletes them
 * immediately (not with @c Fl::delete_widget) so bookkeeping stays valid.
 * Call methods from the FLTK main thread.
 */
class Desktop : public Fl_Group {
public:
    /** Factory that builds a @ref View for a registered kind name. */
    using Factory = std::function<View(const std::string &kind)>;

    /**
     * Create an empty desktop at @p x, @p y, @p w, @p h in pixels.
     * @param[in] x,y,w,h Position and size in pixels.
     */
    Desktop(int x, int y, int w, int h);

    /** Delete every pane immediately and clear callbacks. */
    ~Desktop() override;

    /**
     * Register a kind of view; @p menu_label is for "Window > Open" style menus.
     * @param[in] kind Kind id used in layouts and @ref open, e.g. `"editor"`.
     * @param[in] menu_label Display name; pass it through @ref menu_escape before
     *            adding it to a menu yourself.
     * @param[in] make Factory that creates a new view of this kind.
     */
    void add_kind(const std::string &kind, const std::string &menu_label, Factory make);

    /**
     * Registered kind ids, in the order they were added.
     * @return A reference to the list.
     */
    [[nodiscard]] const std::vector<std::string> &kinds() const { return kinds_; }

    /**
     * The menu label of @p kind, or @p kind itself if it has no label.
     * @param[in] kind A registered kind id.
     * @return The display name.
     */
    [[nodiscard]] std::string kind_label(const std::string &kind) const;

    /**
     * Open a view: split the active pane (or fill an empty desktop).
     *
     * Returns nullptr, and @ref on_message says why, when the panes would no
     * longer fit their minimum sizes in the desktop, or when @p kind is unknown.
     * @param[in] kind A registered kind id.
     * @param[in] dir How to split the active pane.
     * @param[in] ratio Share of the area kept by the existing pane (0..1).
     * @return The new pane, or nullptr if the command was refused.
     */
    Pane *open(const std::string &kind, Split_Dir dir = Split_Dir::Columns, double ratio = 0.5);

    /**
     * Split the active pane, opening a new view of the same kind.
     * @param[in] dir How to split.
     * @return The new pane, or nullptr if there is no active pane or it would not fit.
     */
    Pane *split(Split_Dir dir);

    /**
     * Close the active pane; its sibling takes the space.
     *
     * Refused (and @ref on_message says why) if the pane is not
     * @ref Pane::closable.
     * @return true if a pane was closed.
     */
    bool close_active();

    /**
     * Close every pane (Window > Close All), except those that are not
     * @ref Pane::closable; they stay where they are, without a message.
     *
     * Not named `clear()`: @c Fl_Group::clear() is not virtual in FLTK 1.4,
     * so it cannot be overridden. A call to the base @c clear() still updates
     * this desktop (see @ref on_remove).
     */
    void close_all();

    /** Toggle zoom: the active pane fills the desktop, or the split layout is restored. */
    void zoom();

    /**
     * Whether the active pane currently fills the desktop.
     * @return true if zoomed.
     */
    [[nodiscard]] bool zoomed() const { return zoomed_; }

    /**
     * Activate the pane @p step steps away in reading order (F6 / Shift+F6).
     * @param[in] step Positive or negative step (default 1).
     */
    void next(int step = 1);

    /**
     * Activate the pane whose window number is @p n (Alt+1..9).
     * @param[in] n A pane number, usually 1..9.
     * @return true if that pane exists and was activated.
     */
    bool activate_number(int n);

    /**
     * Swap the active pane with the next one in reading order; it stays active.
     * @return true if there was another pane to swap with.
     */
    bool swap_next();

    /**
     * Swap the active pane with the previous one in reading order; it stays active.
     * @return true if there was another pane to swap with.
     */
    bool swap_previous();

    /**
     * Flip the split that holds the active pane.
     * @return true if that split was rotated.
     */
    bool rotate();

    /** Set every split ratio to 0.5 and relayout. */
    void equalize();

    /**
     * Replace the active view with a new one of @p kind, keeping the pane's place.
     *
     * Refused (and @ref on_message says why) if the new view's minimum would
     * not fit, or if @p kind is unknown or already the active kind.
     * @param[in] kind A registered kind id.
     * @return true if the view was replaced.
     */
    bool change_kind(const std::string &kind);

    /**
     * Replace every view with a fresh one of the same kind, in the same layout.
     *
     * Call after @ref set_font. Each new view's @ref Themed::take_over
     * receives the old content widget.
     */
    void rebuild();

    /**
     * The active pane, or nullptr if the desktop is empty.
     * @return The selected pane.
     */
    [[nodiscard]] Pane *active_pane() const;

    /**
     * The pane with window number @p id, or nullptr.
     * @param[in] id Window number.
     * @return The pane, or nullptr.
     */
    [[nodiscard]] Pane *pane(int id) const;

    /**
     * Every pane, in reading order.
     * @return The panes; the desktop owns them.
     */
    [[nodiscard]] std::vector<Pane *> panes() const;

    /**
     * Number of panes.
     * @return The pane count.
     */
    [[nodiscard]] int count() const { return tree_.count(); }

    /**
     * The layout as text, e.g. `"cols(project, editor, 0.25)"` (kind names).
     * @return The @ref Split_Tree text.
     */
    [[nodiscard]] std::string layout() const;

    /**
     * Replace the panes with those described by @p spec.
     *
     * On a parse error the desktop is left unchanged and @p error says why.
     * After a successful parse every existing pane is closed first, closable
     * or not (the new panes are closable); if a view then cannot be created,
     * the desktop is left empty.
     * @param[in] spec Layout text using registered kind names.
     * @param[out] error Optional reason when the result is false.
     * @return true if the new layout was applied.
     */
    bool layout(const std::string &spec, std::string *error = nullptr);

    /**
     * The smallest desktop size that keeps every pane at its minimum size.
     *
     * The main window never gets smaller than this (@ref Main_Window::fit_desktop).
     * @return The minimum width and height, in pixels.
     */
    [[nodiscard]] Size min_size() const;

    /** Called after any layout or focus change (the application's hook). */
    std::function<void()> on_change;

    /** Called after the panes moved (used by @ref Main_Window). */
    std::function<void()> on_relayout;

    /** Called with a short reason when a command is refused. */
    std::function<void(const std::string &)> on_message;

    /**
     * The cursor the desktop last set on its window.
     *
     * A resize cursor while the pointer is over a divider, `FL_CURSOR_DEFAULT`
     * otherwise (a view may set its own cursor over its content).
     * @return The cursor.
     */
    [[nodiscard]] Fl_Cursor cursor() const { return cursor_; }

    /**
     * Resize the desktop and relayout the panes.
     * @param[in] x,y,w,h New position and size in pixels.
     */
    void resize(int x, int y, int w, int h) override;

    /**
     * Handle divider dragging and clicks that activate a pane.
     *
     * Over a divider the window cursor is the resize cursor; the desktop sets
     * the cursor only when that changes, so the views keep their own cursor
     * (such as the text cursor) while the pointer moves inside a pane.
     * @param[in] event An FLTK event.
     * @return Non-zero if the event was used.
     */
    int handle(int event) override;

protected:
    /** Draw the desktop background and the panes. */
    void draw() override;

    /**
     * Forget a child pane; also runs when @c Fl_Group::clear() deletes children.
     * @param[in] index Child index in the group.
     */
    void on_remove(int index) override;

private:
    void forget(const Pane *p);                // drop p from panes_ and the tree
    struct Quiet;                        // on_remove skips relayout and callbacks
    struct Kind {
        std::string label;
        Factory make;
    };

    Pane *create(const std::string &kind, int id = 0);   // id 0: the lowest free number
    [[nodiscard]] Split_Tree::MinSize pane_min() const;
    [[nodiscard]] bool fits(const Split_Tree &t) const;                 // every pane's minimum fits the desktop
    void refuse(const std::string &why) const;
    void destroy(Pane *p);
    void clear_panes();                  // every pane, closable or not
    void activate_pane(int id);
    bool swap_step(int step);
    void relayout();
    void set_cursor(Fl_Cursor c);              // only when it differs from cursor_
    void notify_changed() const;
    [[nodiscard]] const Split_Tree::Divider *divider_at(int x, int y) const;

    std::map<std::string, Kind> factories_;
    std::vector<std::string> kinds_;
    std::map<int, Pane *> panes_;        // id -> pane (id is the window number)
    Split_Tree tree_;
    std::vector<Split_Tree::Divider> dividers_;
    int active_ = 0;
    bool zoomed_ = false;
    int dragging_ = -1;                  // index into dividers_ while dragging
    Fl_Cursor cursor_ = FL_CURSOR_DEFAULT;   // the cursor this desktop last set on its window
    bool quiet_ = false;                 // set by Quiet / the destructor
};

} // namespace FLTKRetro
