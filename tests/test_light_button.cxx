// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The light-button lamp stays a square on the face, including when the face
// has moved onto its shadow. style() selects FLTK's lamp path. No display
// needed: the geometry is pure, and the widget is styled, never shown.

#include "retro_test.h"

#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl_Group.H>
#include <FL/Fl_Light_Button.H>

#include <algorithm>

using FLTKRetro::Rect;
using FLTKRetro::Role;
using FLTKRetro::fl;
using FLTKRetro::init_theme;
using FLTKRetro::is_lamp_box;
using FLTKRetro::lamp_rect;
using FLTKRetro::style;
namespace m = FLTKRetro::metrics;

namespace {

// The box Fl_Light_Button asks for: a tall, narrow FL_THIN_DOWN_BOX, always
// placed from the raised box (dx = 2), even when the face is pressed.
Rect fltk_lamp(const int bh, const int labelsize, const int dx = 2)
{
    const int W = labelsize > 25 ? 25 : labelsize;
    const int dy = (bh - W) / 2;
    return {.x = dx, .y = dy + 1, .w = W / 2 + 1, .h = bh - 2 * dy - 2};
}

RETRO_TEST(light_button, geometry)
{
    const m::Grid g = m::make_grid(8, 16);
    m::set_grid(g);
    CHECK(g.shadow == 3 && g.button_h == 25 && g.field_h == 22);

    const int S = g.shadow, bh = g.button_h, bw = 80;
    const Rect raised{.x = 0, .y = 0, .w = bw - S, .h = bh - S};
    const Rect lamp = lamp_rect(raised);
    CHECK(lamp.w == lamp.h && lamp.w > 0);
    const int margin = std::max(2, g.cell_w / 2);
    CHECK(lamp.x == raised.x + margin && lamp.y == raised.y + margin);
    CHECK(lamp.w == raised.h - 2 * margin);

    // FLTK's raised placement sits on the face and is rewritten to the square.
    const Rect asked = fltk_lamp(bh, g.char_h);
    CHECK(asked.w < asked.h);   // the tall narrow bar
    CHECK(is_lamp_box(raised, asked));
    CHECK((lamp_rect(raised) == lamp));

    // Pressed: the face moves by S, but the asked box does not (asked.x is
    // 2, face.x is S).
    const Rect pressed{.x = S, .y = S, .w = bw - S, .h = bh - S};
    CHECK(asked.x < pressed.x);
    CHECK(is_lamp_box(pressed, asked));
    const auto [x_, y_, w_, h_] = lamp_rect(pressed);
    CHECK(w_ == h_ && w_ == lamp.w);
    CHECK(x_ == pressed.x + margin && y_ == pressed.y + margin);

    // A slider groove, well away from the face, is left alone.
    constexpr Rect groove{.x = 200, .y = 200, .w = 40, .h = 8};
    CHECK(!is_lamp_box(raised, groove));
    CHECK(!is_lamp_box(pressed, groove));
    CHECK(!is_lamp_box({}, asked));

    // A larger cell: the square still follows the face, slop still covers S.
    const m::Grid big = m::make_grid(16, 32);
    m::set_grid(big);
    const int Sb = big.shadow, bhb = big.button_h;
    CHECK(Sb > S);
    const Rect raised_big{.x = 0, .y = 0, .w = 120 - Sb, .h = bhb - Sb};
    const Rect pressed_big{.x = Sb, .y = Sb, .w = 120 - Sb, .h = bhb - Sb};
    const Rect asked_big = fltk_lamp(bhb, big.char_h);
    CHECK(asked_big.x < pressed_big.x);
    CHECK(is_lamp_box(raised_big, asked_big));
    CHECK(is_lamp_box(pressed_big, asked_big));
    const Rect sq = lamp_rect(pressed_big);
    CHECK(sq.w == sq.h && sq.x == pressed_big.x + std::max(2, big.cell_w / 2));

    m::set_grid(g);
}

RETRO_TEST(light_button, style)
{
    CHECK(init_theme("classic"));
    Fl_Group group(0, 0, 120, 40);
    const auto *lamp = new Fl_Light_Button(0, 0, 80, m::button_h(), "&Lamp");
    group.end();
    style(&group);
    CHECK(lamp->box() == FLTKRetro::BUTTON_BOX());
    CHECK(lamp->down_box() == FL_NO_BOX);
    CHECK(lamp->selection_color() == fl(Role::LampOn));
    CHECK(lamp->color() == fl(Role::ButtonFace));
}

} // namespace

