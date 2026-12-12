// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Memo_View owns its buffer, copies text and caret through take_over, and
// restyles with the current font. The view is not shown.

#include "retro_test.h"

#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/FLTKRetro_Memo_View.H>
#include <FLTKRetro/fltkr_theme.H>

using FLTKRetro::Memo_View;
using FLTKRetro::Surface;
using FLTKRetro::font;
using FLTKRetro::font_size;
using FLTKRetro::init_theme;

namespace {

RETRO_TEST(memo_view, text)
{
    init_theme();
    Memo_View m(0, 0, 200, 120);
    CHECK(m.text().empty());
    CHECK(m.surface() == Surface::Window);
    m.text("Hello\nWorld");
    CHECK(m.text() == "Hello\nWorld");
    m.insert_position(5);
    CHECK(m.insert_position() == 5);

    Memo_View n(0, 0, 200, 120, Surface::Dialog);
    n.take_over(&m);
    CHECK(n.text() == "Hello\nWorld");
    CHECK(n.insert_position() == 5);
    CHECK(n.surface() == Surface::Window);
    CHECK(n.textfont() == font());
    CHECK(n.textsize() == font_size());
}

} // namespace
