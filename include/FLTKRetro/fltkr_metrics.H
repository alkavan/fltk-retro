// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file fltkr_metrics.H
 * Every layout size in the framework, derived from the theme font's character cell.
 *
 * The look is a text-mode screen: one character cell is @ref FLTKRetro::metrics::cell_w
 * by @ref FLTKRetro::metrics::char_h pixels, and every other size is derived from that
 * cell, so changing the font (@ref FLTKRetro::set_font) keeps the whole interface on
 * the same pixel grid. Bracketed numbers below are for the default font
 * (IBM VGA 8x16 at 16 px). All values are in pixels.
 */

#pragma once

/** Layout sizes derived from the theme font's character cell, in pixels. */
namespace FLTKRetro::metrics {

/** One complete set of layout sizes for a character cell. */
struct Grid {
    // The character cell.
    int cell_w;            ///< [8] Character width.
    int char_h;            ///< [16] Character height (ascent + descent).
    int row_h;             ///< [20] One text row: list rows, frame bands, check rows.

    // Menu bar and status line.
    int bar_h;             ///< [24] Height of the menu bar and of the status line.
    int bar_pad;           ///< [8] First title or hint starts here.

    // Controls. A field and a button face are the same height, so a row of them
    // lines up; a button adds its drop shadow below and to the right.
    int field_h;           ///< [22] Height of an input or button face.
    int shadow;            ///< [3] Button drop-shadow thickness.
    int button_h;          ///< [25] @ref field_h + @ref shadow.
    int button_pad;        ///< [16] Label to face edges, both sides together.
    int label_h;           ///< [18] A label row above a field.
    int gap;               ///< [6] Space between widgets in a row or column.
    int margin;            ///< [12] Dialog and form edges.
    int scrollbar;         ///< [16] Scrollbar thickness.

    // Pane and dialog frames, from the outer edge. Double lines are 4 px apart
    // (outer and inner); a single line (inactive pane) sits between them. The
    // title and footer text are centered on the lines, so the content starts
    // one band below the top and above the bottom.
    int frame_side_outer;  ///< [2] Outer vertical frame line.
    int frame_side_inner;  ///< [6] Inner vertical frame line.
    int frame_side_single; ///< [4] Single vertical frame line (inactive pane).
    int frame_top_outer;   ///< [7] Outer horizontal frame line.
    int frame_top_inner;   ///< [11] Inner horizontal frame line.
    int frame_top_single;  ///< [9] Single horizontal frame line (inactive pane).
    int content_x;         ///< [8] Content inset, left and right.
    int content_y;         ///< [20] Content inset, top and bottom.

    // Split layout.
    int grip;              ///< [4] A divider can be grabbed this far either side.
    int pane_min_w;        ///< [160] Minimum pane width.
    int pane_min_h;        ///< [100] Minimum pane height.

    // Dialogs: content origin.
    int dialog_x;          ///< [16] Dialog content x (two cells).
    int dialog_y;          ///< [28] Dialog content y.
};

/**
 * All sizes for a character cell of @p cell_w by @p char_h (pure arithmetic, no FLTK).
 * @param[in] cell_w Character width in pixels.
 * @param[in] char_h Character height in pixels.
 * @return A complete grid for that cell.
 */
Grid make_grid(int cell_w, int char_h);

/**
 * The current grid; set by @ref FLTKRetro::set_font / @ref FLTKRetro::init_theme.
 * @return The live grid.
 */
const Grid &grid();

/**
 * Replace the current grid (usually called from @ref FLTKRetro::set_font).
 * @param[in] g The new sizes.
 */
void set_grid(const Grid &g);

/**
 * Character width in pixels.
 * @return Character width in pixels.
 */
inline int cell_w() { return grid().cell_w; }

/**
 * Character height in pixels.
 * @return Character height in pixels.
 */
inline int char_h() { return grid().char_h; }

/**
 * One text row in pixels.
 * @return One text row in pixels.
 */
inline int row_h() { return grid().row_h; }

/**
 * Menu-bar and status-line height in pixels.
 * @return Menu-bar and status-line height in pixels.
 */
inline int bar_h() { return grid().bar_h; }

/**
 * Left padding of the first title or hint, in pixels.
 * @return Left padding of the first title or hint, in pixels.
 */
inline int bar_pad() { return grid().bar_pad; }

/**
 * Input and button-face height in pixels.
 * @return Input and button-face height in pixels.
 */
inline int field_h() { return grid().field_h; }

/**
 * Button drop-shadow thickness in pixels.
 * @return Button drop-shadow thickness in pixels.
 */
inline int shadow() { return grid().shadow; }

/**
 * Full button height (face plus shadow) in pixels.
 * @return Full button height (face plus shadow) in pixels.
 */
inline int button_h() { return grid().button_h; }

/**
 * Horizontal label padding on a button, both sides together, in pixels.
 * @return Horizontal label padding on a button, both sides together, in pixels.
 */
inline int button_pad() { return grid().button_pad; }

/**
 * Check or radio row height in pixels (same as @ref row_h).
 * @return Check or radio row height in pixels (same as @ref row_h).
 */
inline int check_h() { return grid().row_h; }

/**
 * Label-row height above a field, in pixels.
 * @return Label-row height above a field, in pixels.
 */
inline int label_h() { return grid().label_h; }

/**
 * Gap between widgets in pixels.
 * @return Gap between widgets in pixels.
 */
inline int gap() { return grid().gap; }

/**
 * Dialog and form edge margin in pixels.
 * @return Dialog and form edge margin in pixels.
 */
inline int margin() { return grid().margin; }

/**
 * Scrollbar thickness in pixels.
 * @return Scrollbar thickness in pixels.
 */
inline int scrollbar() { return grid().scrollbar; }

/**
 * Outer vertical frame line, in pixels from the edge.
 * @return Outer vertical frame line, in pixels from the edge.
 */
inline int frame_side_outer() { return grid().frame_side_outer; }

/**
 * Inner vertical frame line, in pixels from the edge.
 * @return Inner vertical frame line, in pixels from the edge.
 */
inline int frame_side_inner() { return grid().frame_side_inner; }

/**
 * Single vertical frame line, in pixels from the edge.
 * @return Single vertical frame line, in pixels from the edge.
 */
inline int frame_side_single() { return grid().frame_side_single; }

/**
 * Outer horizontal frame line, in pixels from the top.
 * @return Outer horizontal frame line, in pixels from the top.
 */
inline int frame_top_outer() { return grid().frame_top_outer; }

/**
 * Inner horizontal frame line, in pixels from the top.
 * @return Inner horizontal frame line, in pixels from the top.
 */
inline int frame_top_inner() { return grid().frame_top_inner; }

/**
 * Single horizontal frame line, in pixels from the top.
 * @return Single horizontal frame line, in pixels from the top.
 */
inline int frame_top_single() { return grid().frame_top_single; }

/**
 * Content inset on the left and right, in pixels.
 * @return Content inset on the left and right, in pixels.
 */
inline int content_x() { return grid().content_x; }

/**
 * Content inset on the top and bottom, in pixels.
 * @return Content inset on the top and bottom, in pixels.
 */
inline int content_y() { return grid().content_y; }

/**
 * Grab margin on each side of a split divider, in pixels.
 * @return Grab margin on each side of a split divider, in pixels.
 */
inline int grip() { return grid().grip; }

/**
 * Minimum pane width in pixels.
 * @return Minimum pane width in pixels.
 */
inline int pane_min_w() { return grid().pane_min_w; }

/**
 * Minimum pane height in pixels.
 * @return Minimum pane height in pixels.
 */
inline int pane_min_h() { return grid().pane_min_h; }

/**
 * Dialog content origin x, in pixels.
 * @return Dialog content origin x, in pixels.
 */
inline int dialog_x() { return grid().dialog_x; }

/**
 * Dialog content origin y, in pixels.
 * @return Dialog content origin y, in pixels.
 */
inline int dialog_y() { return grid().dialog_y; }

} // namespace FLTKRetro::metrics
