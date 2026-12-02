// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Split_Tree.H
 * The split layout as data (no FLTK): a binary tree of pane ids.
 *
 * Leaves are pane ids; inner nodes split their area into two columns or two
 * rows.
 *
 * @code
 * cols(project, rows(editor, output, 0.7), 0.25)
 * @endcode
 *
 * is a project pane on the left quarter, and an editor over an output pane
 * on the right. @ref FLTKRetro::Desktop turns the placements into FLTK widgets.
 */

#pragma once
#include <FLTKRetro/FLTKRetro_Rect.H>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace FLTKRetro {

/** Direction of a split. */
enum class Split_Dir {
    Columns,  ///< Side by side, a vertical divider ("split vertically").
    Rows      ///< One above the other, a horizontal divider ("split horizontally").
};

/** A binary tree of pane ids and split ratios, independent of widgets. */
class Split_Tree {
public:
    /** A pane's rectangle after @ref layout. */
    struct Placement {
        int pane{};    ///< Pane id.
        Rect rect;     ///< Allocated rectangle, in pixels.
    };

    /** A divider the user can drag, after @ref layout. */
    struct Divider {
        int split{};        ///< Id for @ref set_ratio, the split's position in pre-order.
        Split_Dir dir{};    ///< Divider orientation.
        Rect grip;          ///< Where the mouse can grab it (@ref metrics::grip either side).
        Rect area;          ///< The split's whole area (`ratio` = offset / size).
    };

    /** An empty tree. */
    Split_Tree() = default;

    /**
     * Deep copy of @p other.
     * @param[in] other The tree to copy.
     */
    Split_Tree(const Split_Tree &other);

    /**
     * Deep copy of @p other.
     * @param[in] other The tree to copy.
     * @return `*this`.
     */
    Split_Tree &operator=(const Split_Tree &other);

    /**
     * Whether there are no panes.
     * @return true if the tree is empty.
     */
    [[nodiscard]] bool empty() const { return !root_; }

    /**
     * Number of panes (leaves).
     * @return The leaf count, or 0 if empty.
     */
    [[nodiscard]] int count() const;

    /**
     * Whether @p pane is a leaf in this tree.
     * @param[in] pane A pane id.
     * @return true if the id is present.
     */
    [[nodiscard]] bool contains(int pane) const;

    /**
     * Pane ids in reading order (left/top first).
     * @return The ids, or empty if the tree is empty.
     */
    [[nodiscard]] std::vector<int> panes() const;

    /** Remove every pane and split. */
    void clear();

    /**
     * Replace the tree with a single pane filling everything.
     * @param[in] pane The only pane id.
     */
    void reset(int pane);

    /**
     * Split @p pane in two; the new pane goes right (@ref Split_Dir::Columns) or below (@ref Split_Dir::Rows).
     * @param[in] pane Existing pane to split; must be in the tree.
     * @param[in] dir Split direction.
     * @param[in] new_pane Id of the new leaf.
     * @param[in] ratio Share of the area kept by the original pane (0..1).
     * @return true if @p pane was found and split.
     */
    bool split(int pane, Split_Dir dir, int new_pane, double ratio = 0.5);

    /**
     * Remove @p pane; its sibling takes the space.
     * @param[in] pane Id to remove.
     * @return true if the pane was in the tree.
     */
    bool close(int pane);

    /**
     * Exchange the ids of two panes.
     * @param[in] a,b Pane ids; both must be in the tree.
     * @return true if both were found and swapped.
     */
    [[nodiscard]] bool swap(int a, int b) const;

    /**
     * Flip the split that holds @p pane (columns become rows, and the reverse).
     * @param[in] pane A pane in that split.
     * @return true if @p pane has a parent split that was flipped.
     */
    [[nodiscard]] bool rotate(int pane) const;

    /**
     * Replace the id @p pane with @p new_pane, leaving the layout alone.
     * @param[in] pane Existing pane id.
     * @param[in] new_pane The id that takes its place.
     * @return true if @p pane was found.
     */
    [[nodiscard]] bool replace(int pane, int new_pane) const;

    /** Set every split ratio back to 0.5. */
    void equalize() const;

    /**
     * The pane @p step steps from @p pane in reading order, wrapping around.
     * @param[in] pane Starting pane id.
     * @param[in] step Positive or negative step (usually 1 or -1).
     * @return The resulting pane id, or 0 if the tree is empty.
     */
    [[nodiscard]] int next(int pane, int step) const;

    /**
     * Number of inner split nodes.
     * @return The split count, or 0 if empty or a single pane.
     */
    [[nodiscard]] int splits() const;

    /**
     * Set the ratio of the split numbered @p split in pre-order, clamped to 0.05 .. 0.95.
     * @param[in] split Pre-order index of an inner node (as in @ref Divider::split).
     * @param[in] ratio Requested share of the first child (clamped).
     * @return true if that split exists.
     */
    bool set_ratio(int split, double ratio) const;

    /**
     * The ratio of the split numbered @p split in pre-order.
     * @param[in] split Pre-order index of an inner node.
     * @return The ratio, or -1 if there is no such split.
     */
    [[nodiscard]] double ratio(int split) const;

    /** The smallest size each pane may have (a form that must stay fully visible sets its width here). */
    using MinSize = std::function<Size(int pane)>;

    /**
     * Compute pane rectangles for @p area.
     *
     * Every split keeps both of its sides at least as large as their panes'
     * minimum sizes when the area allows it, whatever its ratio says; so a
     * divider stops where a pane would get too small. An area smaller than
     * @ref min_size cannot honor every minimum.
     * @param[in] area The rectangle to split, in pixels.
     * @param[in] min Minimum size for each pane id.
     * @param[out] out Replaced with the placements.
     * @param[out] dividers Optional list of draggable dividers.
     */
    void layout(Rect area, const MinSize &min, std::vector<Placement> &out,
                std::vector<Divider> *dividers = nullptr) const;

    /**
     * @ref layout with the same minimum width and height for every pane.
     * @param[in] area The rectangle to split, in pixels.
     * @param[in] min_w,min_h Minimum size in pixels, applied to every pane.
     * @param[out] out Replaced with the placements.
     * @param[out] dividers Optional list of draggable dividers.
     */
    void layout(Rect area, int min_w, int min_h, std::vector<Placement> &out,
                std::vector<Divider> *dividers = nullptr) const;

    /**
     * The smallest area that honors every pane's minimum (`{0, 0}` if empty).
     * @param[in] min Minimum size for each pane id.
     * @return The minimum width and height, in pixels.
     */
    [[nodiscard]] Size min_size(const MinSize &min) const;

    /**
     * Format the tree as `"cols(a, rows(b, c, 0.7), 0.25)"`.
     * @param[in] name Maps each pane id to a name (a view kind).
     * @return The layout text.
     */
    std::string to_string(const std::function<std::string(int)> &name) const;

    /**
     * Parse the same form as @ref to_string.
     *
     * @p make creates a pane id for a name (0 means the name is unknown).
     * On error the tree is unchanged and @p error says why.
     * @param[in] spec Layout text.
     * @param[in] make Factory from a name to a pane id.
     * @param[out] error Optional reason when the result is false.
     * @return true if the tree was replaced with the parsed layout.
     */
    bool parse(const std::string &spec, const std::function<int(const std::string &)> &make,
               std::string *error = nullptr);

private:
    struct Node {
        int pane = 0;                        // leaf only
        Split_Dir dir = Split_Dir::Columns;
        double ratio = 0.5;
        std::unique_ptr<Node> a, b;          // both set, or neither (leaf)
        Node *parent = nullptr;
        [[nodiscard]] bool leaf() const { return !a; }
    };

    static std::unique_ptr<Node> clone(const Node *n, Node *parent);
    static Size min_of(const Node *n, const MinSize &min);
    [[nodiscard]] Node *find(int pane) const;
    [[nodiscard]] Node *split_at(int index) const;
    void replace_node(const Node *old, std::unique_ptr<Node> with);

    std::unique_ptr<Node> root_;
};

} // namespace FLTKRetro
