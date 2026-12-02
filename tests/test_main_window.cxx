// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The main window: Esc at the top level, and "Change View" items for kind
// labels with '/' and '&'.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Desktop.H>
#include <FLTKRetro/FLTKRetro_Main_Window.H>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Menu_Item.H>

#include <string>

namespace {
FLTKRetro::View make(const std::string &title)
{
    return FLTKRetro::View{new Fl_Box(0, 0, 10, 10), title};
}
} // namespace

RETRO_TEST(main_window, change_view_labels)
{
    FLTKRetro::Main_Window win(640, 400, "Test");
    FLTKRetro::Desktop *desk = win.desktop();
    desk->add_kind("editor", "Editor", [](const std::string &) { return make("A"); });
    desk->add_kind("io", "Input/Output & Log", [](const std::string &) { return make("B"); });
    win.add_window_menu();
    REQUIRE(desk->open("editor"));

    // One item with the whole label; no "Input" submenu.
    const Fl_Menu_Item *item = nullptr;
    int inputs = 0;
    for (int i = 0; i < win.menu_bar()->size(); ++i) {
        const Fl_Menu_Item *m = win.menu_bar()->menu() + i;
        if (m->label() && std::string(m->label()) == "Input/Output && Log") {
            item = m;
        }
        if (m->label() && std::string(m->label()) == "Input") {
            ++inputs;
        }
    }
    REQUIRE(item != nullptr);
    CHECK_EQ(inputs, 0);

    win.menu_bar()->value(item);
    win.menu_bar()->picked(item);
    REQUIRE(desk->active_pane() != nullptr);
    CHECK_EQ(desk->active_pane()->kind, std::string("io"));
}

RETRO_TEST(main_window, escape_ignored)
{
    // An unused Esc is taken, so FLTK does not run the callback that closes the window.
    FLTKRetro::Main_Window win(640, 400, "Test");
    Fl::e_keysym = FL_Escape;
    CHECK_EQ(win.handle(FL_SHORTCUT), 1);
    Fl::e_keysym = 'q';
    CHECK_EQ(win.handle(FL_SHORTCUT), 0);
    Fl::e_keysym = 0;
}
