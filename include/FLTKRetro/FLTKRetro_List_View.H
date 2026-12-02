// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_List_View.H
 * A themed list of selectable items, with an optional dimmed state.
 */

#pragma once

#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl_Hold_Browser.H>

#include <string>
#include <vector>

namespace FLTKRetro {

/**
 * A themed, single-selection list for a pane or a dialog.
 *
 * Items are numbered from 1, like @c Fl_Browser. Each item has a label, an
 * optional dimmed (inactive-looking) flag, and an optional `void *` pointer.
 * Keyboard navigation is the usual arrow, page, home, and end keys.
 * Selection uses the widget's @c callback with @c FL_WHEN_CHANGED.
 *
 * @ref apply_theme updates colors and the font after a scheme or font
 * change. @ref take_over copies the items and the selection when
 * @ref Desktop::rebuild replaces the view.
 */
class List_View : public Fl_Hold_Browser, public Themed {
public:
    /**
     * Create an empty list at @p x, @p y, @p w, @p h in pixels.
     * @param[in] x,y,w,h Position and size in pixels.
     * @param[in] surface Surface colors to use (a tool pane, a window, or a dialog).
     */
    List_View(int x, int y, int w, int h, Surface surface = Surface::Window);

    /**
     * The surface this list is drawn on.
     * @return The surface passed to the constructor or @ref surface "surface()".
     */
    [[nodiscard]] Surface surface() const { return surface_; }

    /**
     * Use @p s for the list colors and restyle.
     * @param[in] s The new surface.
     */
    void surface(Surface s);

    /** Remove every item. */
    void clear_items();

    /**
     * Append an item and return its 1-based index.
     * @param[in] label Text shown in the row.
     * @param[in] dimmed If true, the row is drawn in the inactive color.
     * @param[in] data Optional pointer stored with the item (not owned).
     * @return The new item's index (1-based).
     */
    int add_item(const std::string &label, bool dimmed = false, void *data = nullptr);

    /**
     * Remove the item at 1-based @p index, or do nothing if it is out of range.
     * @param[in] index A 1-based index.
     */
    void remove_item(int index);

    /**
     * The number of items.
     * @return The item count (0 if the list is empty).
     */
    [[nodiscard]] int item_count() const;

    /**
     * The label of the item at 1-based @p index, or an empty string if out of range.
     * @param[in] index A 1-based index.
     * @return The item's label.
     */
    [[nodiscard]] const std::string &item_label(int index) const;

    /**
     * Replace the label of the item at 1-based @p index.
     * @param[in] index A 1-based index.
     * @param[in] label The new label.
     */
    void item_label(int index, const std::string &label);

    /**
     * Whether the item at 1-based @p index is dimmed.
     * @param[in] index A 1-based index.
     * @return true if the item exists and is dimmed.
     */
    [[nodiscard]] bool item_dimmed(int index) const;

    /**
     * Dim or restore the item at 1-based @p index.
     * @param[in] index A 1-based index.
     * @param[in] dimmed The new flag.
     */
    void item_dimmed(int index, bool dimmed);

    /**
     * The pointer stored with the item at 1-based @p index, or null.
     * @param[in] index A 1-based index.
     * @return The pointer last passed to @ref add_item or @ref item_data.
     */
    [[nodiscard]] void *item_data(int index) const;

    /**
     * Store @p data with the item at 1-based @p index.
     * @param[in] index A 1-based index.
     * @param[in] data A pointer; not owned.
     */
    void item_data(int index, void *data);

    /**
     * The selected item (1-based), or 0 if none is selected.
     * @return A 1-based index, or 0.
     */
    [[nodiscard]] int selected() const;

    /**
     * Select the item at 1-based @p index, or clear the selection if @p index is 0.
     * @param[in] index A 1-based index, or 0.
     */
    void selected(int index);

    /** Apply the current scheme and font to the list. */
    void apply_theme() override;

    /**
     * Copy the items and the selection from @p old when it is a @ref List_View.
     * @param[in] old The view being replaced; may be null or a different type.
     */
    void take_over(Fl_Widget *old) override;

private:
    struct Item {
        std::string label;
        bool dimmed = false;
        void *data = nullptr;
    };

    void relabel_all();
    void write_line(int index);
    [[nodiscard]] Item *item_ptr(int index);
    [[nodiscard]] const Item *item_ptr(int index) const;

    std::vector<Item> items_;
    Surface surface_ = Surface::Window;
};

} // namespace FLTKRetro
