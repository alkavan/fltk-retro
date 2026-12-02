// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Default_Button: Enter / keypad Enter fire the callback; hidden or inactive
// it does not. style() gives it the default-button colors. No display needed:
// the widgets are made, never shown.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Default_Button.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Return_Button.H>

using FLTKRetro::Default_Button;
using FLTKRetro::Role;
using FLTKRetro::fl;
using FLTKRetro::style;

namespace {

int fires;

void count(Fl_Widget *, void *) { ++fires; }

int press(Fl_Widget *w, const int key)
{
    Fl::e_keysym = key;
    return w->handle(FL_SHORTCUT);
}

RETRO_TEST(default_button, enter)
{
    Fl_Group g(0, 0, 220, 40);
    auto *ok = new Default_Button(0, 0, 80, 24, "&OK");
    auto *cancel = new Fl_Button(90, 0, 80, 24, "&Cancel");
    ok->callback(count);
    cancel->callback(count);
    g.end();

    fires = 0;
    CHECK(press(ok, FL_Enter) == 1);
    CHECK(fires == 1);

    fires = 0;
    CHECK(press(ok, FL_KP_Enter) == 1);
    CHECK(fires == 1);

    // An ordinary button has no Enter shortcut.
    fires = 0;
    CHECK(press(cancel, FL_Enter) == 0);
    CHECK(fires == 0);

    fires = 0;
    ok->deactivate();
    CHECK(press(ok, FL_Enter) == 0);
    CHECK(fires == 0);
    ok->activate();
    CHECK(press(ok, FL_Enter) == 1);
    CHECK(fires == 1);

    fires = 0;
    ok->hide();
    CHECK(press(ok, FL_Enter) == 0);
    CHECK(fires == 0);
    ok->show();

    // Hidden because the parent is hidden (visible_r()).
    fires = 0;
    g.hide();
    CHECK(press(ok, FL_Enter) == 0);
    CHECK(fires == 0);
    g.show();
    CHECK(press(ok, FL_Enter) == 1);
    CHECK(fires == 1);
}

RETRO_TEST(default_button, style)
{
    Fl_Group g(0, 0, 300, 40);
    const auto *ok = new Default_Button(0, 0, 80, 24, "&OK");
    const auto *cancel = new Fl_Button(90, 0, 80, 24, "&Cancel");
    const auto *ret = new Fl_Return_Button(180, 0, 80, 24, "&Ret");
    g.end();

    CHECK(FLTKRetro::set_scheme("classic"));
    style(&g);
    CHECK(ok->color() == fl(Role::ButtonDefaultFace));
    CHECK(ok->labelcolor() == fl(Role::ButtonDefaultText));
    CHECK(cancel->color() == fl(Role::ButtonFace));
    CHECK(cancel->labelcolor() == fl(Role::ButtonText));
    // A raw Fl_Return_Button is FLTK's arrow button, not our default button.
    CHECK(ret->color() == fl(Role::ButtonFace));
    CHECK(ret->labelcolor() == fl(Role::ButtonText));

    CHECK(FLTKRetro::set_scheme("turbo"));
    style(&g);
    CHECK(ok->color() == fl(Role::ButtonDefaultFace));
    CHECK(ok->labelcolor() == fl(Role::ButtonDefaultText));
    CHECK(ok->color() != cancel->color() || ok->labelcolor() != cancel->labelcolor());

    CHECK(FLTKRetro::set_scheme("classic"));
}

} // namespace

