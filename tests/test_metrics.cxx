// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The character grid: sizes follow the font's cell, and the font table.

#include "retro_test.h"

#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/fltkr_metrics.H>

#include <set>
#include <string>
#include <vector>

namespace m = FLTKRetro::metrics;

RETRO_TEST(metrics, grid)
{
    // The default grid is the 8x16 cell, with the sizes the widgets were drawn at.
    const m::Grid g = m::make_grid(8, 16);
    CHECK(m::grid().cell_w == 8 && m::grid().char_h == 16);
    CHECK(g.row_h == 20 && g.bar_h == 24 && g.field_h == 22 && g.label_h == 18);
    CHECK(g.shadow == 3 && g.gap == 6 && g.margin == 12 && g.scrollbar == 16);
    CHECK(g.button_h == g.field_h + g.shadow);
    CHECK(g.pane_min_w == 160 && g.pane_min_h == 100);

    // Twice the cell: text sizes grow with it, nothing shrinks.
    const m::Grid big = m::make_grid(16, 32);
    CHECK(big.row_h == 36 && big.field_h == 38 && big.scrollbar == 32 && big.margin == 24);
    CHECK(big.pane_min_w == 2 * g.pane_min_w && big.shadow > g.shadow);

    // A 9x14 cell: the widths follow the 9, the heights the 14.
    const m::Grid odd = m::make_grid(9, 14);
    CHECK(odd.cell_w == 9 && odd.row_h == 18 && odd.pane_min_w == 180);

    // set_grid() is what the accessors read.
    m::set_grid(big);
    CHECK(m::row_h() == 36 && m::cell_w() == 16);
    m::set_grid(g);
    CHECK(m::row_h() == 20);

}

RETRO_TEST(metrics, fonts)
{
    // The font table: unique ids, 8x16 first (the default), every size valid.
    const auto &faces = FLTKRetro::font_faces();
    CHECK(faces.size() >= 2);
    CHECK(std::string(faces.front().id) == "vga8x16" && faces.front().size == 16);
    std::set<std::string> ids;
    for (const FLTKRetro::Font_Face &f : faces) {
        CHECK(ids.insert(f.id).second);
        CHECK(f.size >= FLTKRetro::FONT_SIZE_MIN && f.size <= FLTKRetro::FONT_SIZE_MAX);
        CHECK(FLTKRetro::find_font(f.id) == &f);
    }
    CHECK(FLTKRetro::find_font("nope") == nullptr);

    // The IBM faces take only whole multiples of their pixel-exact size.
    const FLTKRetro::Font_Face &vga = *FLTKRetro::find_font("vga8x16");
    CHECK(FLTKRetro::sharp_sizes_only(vga));
    CHECK(FLTKRetro::font_size_ok(vga, 16) && FLTKRetro::font_size_ok(vga, 32) && FLTKRetro::font_size_ok(vga, 64));
    CHECK(!FLTKRetro::font_size_ok(vga, 8) && !FLTKRetro::font_size_ok(vga, 24) && !FLTKRetro::font_size_ok(vga, 17));
    CHECK(!FLTKRetro::font_size_ok(vga, 80));   // a multiple, but over FONT_SIZE_MAX
    CHECK((FLTKRetro::font_sizes(vga) == std::vector<int>{16, 32, 48, 64}));
    CHECK(FLTKRetro::font_sizes_text(vga) == "16, 32, 48, 64");
    const FLTKRetro::Font_Face &small = *FLTKRetro::find_font("vga9x8");
    CHECK(FLTKRetro::font_size_ok(small, 8) && FLTKRetro::font_size_ok(small, 24) && !FLTKRetro::font_size_ok(small, 12));
    CHECK(FLTKRetro::font_sizes(small).size() == 8);
    // Courier is not a bitmap face: any size in range.
    const FLTKRetro::Font_Face &courier = *FLTKRetro::find_font("courier");
    CHECK(!FLTKRetro::sharp_sizes_only(courier));
    CHECK(FLTKRetro::font_size_ok(courier, 13) && FLTKRetro::font_size_ok(courier, 6) && !FLTKRetro::font_size_ok(courier, 65));
    CHECK(FLTKRetro::font_sizes(courier).size() == static_cast<size_t>(FLTKRetro::FONT_SIZE_MAX - FLTKRetro::FONT_SIZE_MIN + 1));
    CHECK(FLTKRetro::font_sizes_text(courier) == "6..64");
    for (const FLTKRetro::Font_Face &f : faces) {
        CHECK(FLTKRetro::font_size_ok(f, f.size));   // every face's own size is allowed
    }
}
