// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/fltkr_metrics.H>

#include <algorithm>

namespace FLTKRetro::metrics {

Grid make_grid(int cell_w, int ch)
{
    cell_w = std::max(cell_w, 4);
    ch = std::max(ch, 6);
    Grid g{};
    g.cell_w = cell_w;
    g.char_h = ch;
    g.row_h = ch + 4;
    g.bar_h = ch + 8;
    g.bar_pad = cell_w;
    g.field_h = ch + 6;
    g.shadow = std::max(2, cell_w * 3 / 8);
    g.button_h = g.field_h + g.shadow;
    g.button_pad = 2 * cell_w;
    g.label_h = ch + 2;
    g.gap = cell_w * 3 / 4;
    g.margin = cell_w * 3 / 2;
    g.scrollbar = 2 * cell_w;
    g.frame_side_outer = cell_w / 4;
    g.frame_side_inner = cell_w * 3 / 4;
    g.frame_side_single = cell_w / 2;
    g.frame_top_outer = g.row_h / 2 - 3;
    g.frame_top_inner = g.row_h / 2 + 1;
    g.frame_top_single = g.row_h / 2 - 1;
    g.content_x = cell_w;
    g.content_y = g.row_h;
    g.grip = std::max(4, cell_w / 2);
    g.pane_min_w = 20 * cell_w;
    g.pane_min_h = 5 * g.row_h;
    g.dialog_x = 2 * cell_w;
    g.dialog_y = g.row_h + cell_w;
    return g;
}

namespace {
Grid g_grid = make_grid(8, 16);
} // namespace

const Grid &grid() { return g_grid; }
void set_grid(const Grid &g) { g_grid = g; }

} // namespace FLTKRetro::metrics
