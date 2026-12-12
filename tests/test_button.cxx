// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Button face geometry, the parent color filled behind a pressed face, and
// the focus ring (1 px inside the face, following it when the face is down).
// style() picks the box that draws that face for every push-button kind.
// A light button keeps a raised face (the lamp shows its state). The focus
// ring of a toggle that is off matches a push button, including while the
// mouse is still down. Most cases style and draw the widgets offscreen;
// shown_toggle shows them in a window and hides it by itself.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Default_Button.H>
#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Image_Surface.H>
#include <FL/Fl_Light_Button.H>
#include <FL/Fl_Repeat_Button.H>
#include <FL/Fl_Toggle_Button.H>
#include <FL/Fl_Window.H>

#include <memory>
#include <vector>

using FLTKRetro::Default_Button;
using FLTKRetro::Rect;
using FLTKRetro::Role;
using FLTKRetro::button_behind;
using FLTKRetro::button_face;
using FLTKRetro::button_focus_rect;
using FLTKRetro::fl;
using FLTKRetro::init_theme;
using FLTKRetro::style;
namespace m = FLTKRetro::metrics;

namespace {

RETRO_TEST(button, face_geometry)
{
    const m::Grid g = m::make_grid(8, 16);
    m::set_grid(g);
    CHECK(g.shadow == 3 && g.button_h == 25);

    const int S = g.shadow, bw = 80, bh = g.button_h;
    const Rect box{.x = 10, .y = 20, .w = bw, .h = bh};
    const Rect raised = button_face(box, false);
    const Rect down = button_face(box, true);
    CHECK((raised == Rect{.x = 10, .y = 20, .w = bw - S, .h = bh - S}));
    CHECK((down == Rect{.x = 10 + S, .y = 20 + S, .w = bw - S, .h = bh - S}));
    CHECK(raised.w == down.w && raised.h == down.h);
    CHECK(down.x - raised.x == S && down.y - raised.y == S);

    // A box too small for a shadow has no face.
    CHECK((button_face({.x = 0, .y = 0, .w = S, .h = bh}, false) == Rect{}));
    CHECK((button_face({.x = 0, .y = 0, .w = bw, .h = S}, true) == Rect{}));

    const m::Grid big = m::make_grid(16, 32);
    m::set_grid(big);
    const int Sb = big.shadow;
    CHECK(Sb > S);
    const Rect box_big{.x = 0, .y = 0, .w = 120, .h = big.button_h};
    const Rect down_big = button_face(box_big, true);
    CHECK(down_big.x == Sb && down_big.y == Sb);
    CHECK(down_big.w == 120 - Sb && down_big.h == big.button_h - Sb);
    m::set_grid(g);
}

RETRO_TEST(button, focus_rect)
{
    const m::Grid g = m::make_grid(8, 16);
    m::set_grid(g);
    const int S = g.shadow, bw = 80, bh = g.button_h;
    const Rect box{.x = 10, .y = 20, .w = bw, .h = bh};

    const Rect raised = button_face(box, false);
    const Rect ring = button_focus_rect(box, false);
    CHECK(ring.x == raised.x + 1 && ring.y == raised.y + 1);
    CHECK(ring.w == raised.w - 2 && ring.h == raised.h - 2);
    // Even inset: the same 1 px margin on every side of the face.
    CHECK(ring.x - raised.x == (raised.x + raised.w) - (ring.x + ring.w));
    CHECK(ring.y - raised.y == (raised.y + raised.h) - (ring.y + ring.h));

    const Rect down = button_face(box, true);
    const Rect down_ring = button_focus_rect(box, true);
    CHECK(down_ring.x == down.x + 1 && down_ring.y == down.y + 1);
    CHECK(down_ring.w == down.w - 2 && down_ring.h == down.h - 2);
    CHECK(down_ring.x - ring.x == S && down_ring.y - ring.y == S);

    CHECK((button_focus_rect({.x = 0, .y = 0, .w = S + 2, .h = bh}, false) == Rect{}));

    const m::Grid big = m::make_grid(16, 32);
    m::set_grid(big);
    const Rect box_big{.x = 0, .y = 0, .w = 120, .h = big.button_h};
    const Rect face_big = button_face(box_big, true);
    const Rect ring_big = button_focus_rect(box_big, true);
    CHECK(ring_big.x == face_big.x + 1 && ring_big.w == face_big.w - 2);
    m::set_grid(g);
}

RETRO_TEST(button, behind_color)
{
    CHECK(init_theme("classic"));
    CHECK(button_behind(nullptr) == fl(Role::DialogBg));

    Fl_Group root(0, 0, 200, 80);
    root.box(FL_FLAT_BOX);
    root.color(fl(Role::WinBg));
    root.begin();
    Fl_Group hole(0, 0, 200, 80);
    hole.box(FL_NO_BOX);
    hole.begin();
    Fl_Group panel(0, 0, 200, 80);
    panel.box(FL_FLAT_BOX);
    panel.color(fl(Role::DialogBg));
    panel.begin();
    Fl_Button btn(10, 10, 80, m::button_h());
    panel.end();
    hole.end();
    root.end();

    CHECK(fl(Role::WinBg) != fl(Role::DialogBg));
    CHECK(button_behind(&btn) == fl(Role::DialogBg));   // skips the FL_NO_BOX hole
    CHECK(button_behind(&panel) == fl(Role::WinBg));
    CHECK(button_behind(&hole) == fl(Role::WinBg));
    CHECK(button_behind(&root) == fl(Role::DialogBg));  // no boxed ancestor

    Fl_Group bare(0, 0, 100, 40);
    bare.box(FL_NO_BOX);
    bare.begin();
    Fl_Button orphan(0, 0, 80, m::button_h());
    bare.end();
    CHECK(button_behind(&orphan) == fl(Role::DialogBg));
}

RETRO_TEST(button, style)
{
    CHECK(init_theme("classic"));
    Fl_Group group(0, 0, 200, 80);
    group.begin();
    const auto *push = new Fl_Button(0, 0, 80, m::button_h(), "&OK");
    const auto *toggle = new Fl_Toggle_Button(80, 0, 80, m::button_h(), "&Toggle");
    const auto *repeat = new Fl_Repeat_Button(0, 30, 80, m::button_h(), "&Repeat");
    const auto *lamp = new Fl_Light_Button(80, 30, 80, m::button_h(), "&Lamp");
    const auto *ok = new Default_Button(160, 0, 40, m::button_h(), "OK");
    group.end();
    style(&group);

    CHECK(push->box() == FLTKRetro::BUTTON_BOX());
    CHECK(push->down_box() == FLTKRetro::BUTTON_DOWN_BOX());
    CHECK(push->color() == fl(Role::ButtonFace));
    CHECK(push->selection_color() == fl(Role::ButtonDown));

    CHECK(toggle->box() == FLTKRetro::BUTTON_BOX());
    CHECK(toggle->down_box() == FLTKRetro::BUTTON_DOWN_BOX());
    CHECK(toggle->selection_color() == fl(Role::ButtonDown));

    CHECK(repeat->box() == FLTKRetro::BUTTON_BOX());
    CHECK(repeat->down_box() == FLTKRetro::BUTTON_DOWN_BOX());

    // The lamp, not the face, shows the value: FLTK's lamp path, raised box.
    CHECK(lamp->box() == FLTKRetro::BUTTON_BOX());
    CHECK(lamp->down_box() == FL_NO_BOX);
    CHECK(lamp->color() == fl(Role::ButtonFace));
    CHECK(lamp->selection_color() == fl(Role::LampOn));

    CHECK(ok->box() == FLTKRetro::BUTTON_BOX());
    CHECK(ok->down_box() == FLTKRetro::BUTTON_DOWN_BOX());
    CHECK(ok->color() == fl(Role::ButtonDefaultFace));
    CHECK(ok->selection_color() == fl(Role::ButtonDown));
}

// Pixels of @p w, drawn at its own size. The widget is not shown.
std::vector<unsigned char> render_widget(Fl_Widget *w)
{
    Fl_Image_Surface surface(w->w(), w->h());
    surface.draw(w, 0, 0);
    const std::unique_ptr<Fl_RGB_Image> img(surface.image());
    const int depth = img->d();
    const int n = w->w() * w->h() * depth;
    const auto *p = reinterpret_cast<const unsigned char *>(img->data()[0]);
    return {p, p + n};
}

RETRO_TEST(button, toggle_focus_off)
{
    // A focused toggle that is off must use the same inset ring as a push
    // button, even while it is still Fl::pushed() (clicking it off already
    // set value to 0 and drew the raised box; release does not redraw).
    CHECK(init_theme("classic"));
    const int bw = 80, bh = m::button_h();

    Fl_Window win(bw, bh);
    win.begin();
    auto *push = new Fl_Button(0, 0, bw, bh, "X");
    auto *toggle = new Fl_Toggle_Button(0, 0, bw, bh, "X");
    win.end();
    style(&win);

    auto ring = [](Fl_Button *b, const int value, Fl_Widget *pushed) {
        b->hide();
        b->show();
        b->value(value);
        Fl::focus(b);
        Fl::pushed(pushed);
        return render_widget(b);
    };

    push->hide();
    toggle->hide();
    const auto push_off = ring(push, 0, nullptr);
    push->hide();
    const auto toggle_off = ring(toggle, 0, nullptr);
    const auto toggle_off_held = ring(toggle, 0, toggle);   // mouse still down after clicking off
    const auto toggle_on = ring(toggle, 1, nullptr);

    CHECK(toggle_off == push_off);
    CHECK(toggle_off_held == push_off);
    CHECK(toggle_on != push_off);

    Fl::pushed(nullptr);
    Fl::focus(nullptr);
}


RETRO_TEST(button, draw_after_window_hidden)
{
    // Fl_Window::current() keeps naming the last window drawn, also after it
    // is hidden or destroyed. A widget drawn offscreen later must not look
    // inside that window: its pressed face is filled as before.
    CHECK(init_theme("classic"));
    const int bw = 80, bh = m::button_h();

    Fl_Window win(bw, bh);
    win.begin();
    auto *button = new Fl_Button(0, 0, bw, bh, "X");
    win.end();
    style(&win);
    button->value(1);
    const auto before = render_widget(button);

    Fl_Window other(bw, bh);
    other.begin();
    auto *twin = new Fl_Button(0, 0, bw, bh, "X");
    other.end();
    style(&other);
    other.color(FL_RED);
    twin->color(FL_RED);
    retro_test::show_and_pump(other);
    other.make_current();
    other.hide();

    CHECK(render_widget(button) == before);
}


RETRO_TEST(button, shown_toggle)
{
    // A shown window with a push button and a toggle button: callbacks and
    // the toggle state, then the window is hidden.
    CHECK(init_theme("classic"));
    int pushes = 0;
    Fl_Window win(200, m::button_h());
    auto *push = new Fl_Button(0, 0, 100, m::button_h(), "Push");
    auto *toggle = new Fl_Toggle_Button(100, 0, 100, m::button_h(), "Toggle");
    win.end();
    push->callback([](Fl_Widget *, void *d) { ++*static_cast<int *>(d); }, &pushes);
    style(&win);

    retro_test::show_and_pump(win);
    CHECK(win.shown());
    CHECK(push->visible() && toggle->visible());
    CHECK_EQ(push->w() + toggle->w(), win.w());

    push->do_callback();
    CHECK_EQ(pushes, 1);

    CHECK_EQ(toggle->value(), 0);
    toggle->value(1);
    retro_test::pump();
    CHECK_EQ(toggle->value(), 1);
    toggle->value(0);
    retro_test::pump();
    CHECK_EQ(toggle->value(), 0);

    win.resize(win.x(), win.y(), 300, win.h());
    retro_test::pump();
    CHECK_EQ(win.w(), 300);

    win.hide();
    retro_test::pump();
    CHECK(!win.shown());
}

} // namespace

