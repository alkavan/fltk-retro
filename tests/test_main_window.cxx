// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The main window: Esc at the top level, "Change View" items for kind
// labels with '/' and '&', and the toolbar between the menu bar and the desktop.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Desktop.H>
#include <FLTKRetro/FLTKRetro_Main_Window.H>
#include <FLTKRetro/fltkr_metrics.H>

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

namespace {
// The shortcut of the menu item labeled @p label (0 if none, -1 if there is no such item).
int shortcut_of(const FLTKRetro::Main_Window &win, const char *label)
{
    for (int i = 0; i < win.menu_bar()->size(); ++i) {
        if (const Fl_Menu_Item *m = win.menu_bar()->menu() + i;
            m->label() && std::string(m->label()) == label) {
            return m->shortcut();
        }
    }
    return -1;
}
} // namespace

RETRO_TEST(main_window, window_keys_default)
{
    FLTKRetro::Main_Window win(640, 400, "Test");
    win.add_window_menu();
    CHECK_EQ(shortcut_of(win, "&Zoom"), FL_F + 5);
    CHECK_EQ(shortcut_of(win, "&Next"), FL_F + 6);
    CHECK_EQ(shortcut_of(win, "&Previous"), FL_SHIFT + FL_F + 6);
    CHECK_EQ(shortcut_of(win, "S&wap with Next"), FL_F + 7);
    CHECK_EQ(shortcut_of(win, "Swap with Previou&s"), FL_SHIFT + FL_F + 7);
    CHECK_EQ(shortcut_of(win, "&Close"), FL_ALT + FL_F + 3);
    CHECK_EQ(shortcut_of(win, "Split &Vertically  (side by side)"), FL_CTRL + '\\');
    CHECK_EQ(shortcut_of(win, "Split &Horizontally (stacked)"), FL_CTRL + '-');
    CHECK_EQ(shortcut_of(win, "&Rotate Split"), 0);
    CHECK_EQ(shortcut_of(win, "Close &All"), 0);
}

RETRO_TEST(main_window, window_keys_custom)
{
    // Free F5 and F6 for the application, move Next, and add one.
    FLTKRetro::Window_Keys keys;
    keys.zoom = 0;
    keys.next = FL_F + 8;
    keys.previous = FL_SHIFT + FL_F + 8;
    keys.swap = 0;
    keys.rotate = FL_CTRL + 'r';
    FLTKRetro::Main_Window win(640, 400, "Test");
    win.add_window_menu("&Window", keys);
    CHECK_EQ(shortcut_of(win, "&Zoom"), 0);
    CHECK_EQ(shortcut_of(win, "&Next"), FL_F + 8);
    CHECK_EQ(shortcut_of(win, "&Previous"), FL_SHIFT + FL_F + 8);
    CHECK_EQ(shortcut_of(win, "S&wap with Next"), 0);
    CHECK_EQ(shortcut_of(win, "Swap with Previou&s"), FL_SHIFT + FL_F + 7);   // not named: unchanged
    CHECK_EQ(shortcut_of(win, "&Rotate Split"), FL_CTRL + 'r');
    CHECK_EQ(shortcut_of(win, "&Close"), FL_ALT + FL_F + 3);   // not named: unchanged

    // Designated initializers work too.
    FLTKRetro::Main_Window win2(640, 400, "Test");
    win2.add_window_menu("&Window", {.zoom = 0, .next = 0, .previous = 0});
    CHECK_EQ(shortcut_of(win2, "&Zoom"), 0);
    CHECK_EQ(shortcut_of(win2, "&Next"), 0);
    CHECK_EQ(shortcut_of(win2, "&Previous"), 0);
    CHECK_EQ(shortcut_of(win2, "S&wap with Next"), FL_F + 7);
    CHECK_EQ(shortcut_of(win2, "Swap with Previou&s"), FL_SHIFT + FL_F + 7);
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

RETRO_TEST(main_window, shortcut_text)
{
    CHECK_EQ(FLTKRetro::shortcut_text(0), std::string());
    CHECK_EQ(FLTKRetro::shortcut_text(FL_F + 5), std::string("F5"));
    CHECK_EQ(FLTKRetro::shortcut_text(FL_CTRL + '-'), std::string("Ctrl+-"));
    CHECK_EQ(FLTKRetro::shortcut_text(FL_CTRL + '\\'), std::string("Ctrl+\\"));
    CHECK_EQ(FLTKRetro::shortcut_text(FL_SHIFT + FL_F + 6), std::string("Shift+F6"));
    CHECK_EQ(FLTKRetro::shortcut_text(FL_CTRL + FL_F + 7), std::string("Ctrl+F7"));
    CHECK_EQ(FLTKRetro::shortcut_text(FL_SHIFT + FL_F + 7), std::string("Shift+F7"));
    CHECK_EQ(FLTKRetro::shortcut_text(FL_ALT + FL_F + 3), std::string("Alt+F3"));
    CHECK_EQ(FLTKRetro::shortcut_text(FL_CTRL + 'f'), std::string("Ctrl+f"));
}

RETRO_TEST(main_window, window_status_hints)
{
    const auto def = FLTKRetro::window_status_hints({});
    CHECK_EQ(def.size(), 5u);
    CHECK_EQ(def[0], std::string("~F5~ Zoom"));
    CHECK_EQ(def[1], std::string("~F6~ Next"));
    CHECK_EQ(def[2], std::string("~F7~ Swap"));
    CHECK_EQ(def[3], std::string("~Ctrl+\\~ VSplit"));
    CHECK_EQ(def[4], std::string("~Alt+F3~ Close"));
    for (const std::string &h : def) {
        CHECK(h.find("Shift+F6") == std::string::npos);
        CHECK(h.find("Shift+F7") == std::string::npos);
        CHECK(h.find("HSplit") == std::string::npos);
    }

    FLTKRetro::Window_Keys keys;
    keys.zoom = 0;
    keys.next = FL_F + 8;
    keys.previous = 0;
    keys.swap = 0;
    keys.swap_previous = 0;
    keys.split_columns = 0;
    keys.split_rows = 0;
    keys.close = 0;
    keys.rotate = FL_CTRL + 'r';
    const auto custom = FLTKRetro::window_status_hints(keys);
    CHECK_EQ(custom.size(), 2u);
    CHECK_EQ(custom[0], std::string("~F8~ Next"));
    CHECK_EQ(custom[1], std::string("~Ctrl+r~ Rotate"));
}

RETRO_TEST(main_window, standard_key_help)
{
    const auto rows = FLTKRetro::standard_key_help();
    auto has = [&](const std::string &key, const std::string &action) {
        for (const auto &ln : rows) {
            if (ln.key == key && ln.action == action) {
                return true;
            }
        }
        return false;
    };
    auto heading = [&](const std::string &title) {
        for (const auto &ln : rows) {
            if (ln.key.empty() && ln.action == title) {
                return true;
            }
        }
        return false;
    };

    CHECK(heading("Panes"));
    CHECK(heading("Menu"));
    CHECK(heading("Dialogs"));
    CHECK(heading("The main window"));
    CHECK(heading("Editing"));
    CHECK(heading("Navigation"));
    CHECK(has("Ctrl+-", "Split horizontally (stacked)"));
    CHECK(has("Shift+F6", "Previous pane"));
    CHECK(has("F7", "Swap with the next pane"));
    CHECK(has("Shift+F7", "Swap with the previous pane"));
    CHECK(has("F10", "Open the menu bar"));
    CHECK(has("Esc", "Close the dialog"));
    CHECK(has("Esc", "Ignored; it does not close the window"));
    CHECK(has("Alt+1..9", "Activate a pane by number"));

    // A disabled Window_Keys entry is left out; the fixed rows stay.
    FLTKRetro::Window_Keys keys;
    keys.zoom = 0;
    keys.swap = 0;
    const auto slim = FLTKRetro::standard_key_help(keys);
    auto has_key = [&](const std::string &key) {
        for (const auto &ln : slim) {
            if (ln.key == key) {
                return true;
            }
        }
        return false;
    };
    CHECK(!has_key("F5"));
    CHECK(!has_key("F7"));
    CHECK(has_key("F6"));
    CHECK(has_key("F10"));
}


RETRO_TEST(main_window, toolbar)
{
    FLTKRetro::Main_Window win(640, 400, "Test");
    const int bar = FLTKRetro::metrics::bar_h();
    CHECK(win.toolbar() == nullptr);
    CHECK_EQ(win.desktop()->y(), bar);

    auto *tool = new Fl_Box(0, 0, 10, 30);
    win.set_toolbar(tool);
    CHECK(win.toolbar() == tool);
    CHECK_EQ(tool->y(), bar);
    CHECK_EQ(tool->w(), 640);   // across the whole width
    CHECK_EQ(win.desktop()->y(), bar + 30);
    CHECK_EQ(win.desktop()->y() + win.desktop()->h(), 400 - bar);

    win.resize(win.x(), win.y(), 800, 500);
    CHECK_EQ(tool->w(), 800);
    CHECK_EQ(tool->h(), 30);
    CHECK_EQ(win.desktop()->y(), bar + 30);
    CHECK_EQ(win.desktop()->y() + win.desktop()->h(), 500 - bar);

    tool->size(tool->w(), 40);   // a taller bar after a font change
    win.refresh();
    CHECK_EQ(win.desktop()->y(), bar + 40);
    CHECK_EQ(win.desktop()->y() + win.desktop()->h(), 500 - bar);
}

RETRO_TEST(main_window, shown_layout)
{
    // Show the frame, check that the bars and the desktop stack without gaps,
    // resize it, then hide it.
    CHECK(FLTKRetro::init_theme("classic"));
    FLTKRetro::Main_Window win(640, 400, "Test");
    win.desktop()->add_kind("editor", "Editor", [](const std::string &) { return make("A"); });
    win.add_window_menu();
    REQUIRE(win.desktop()->open("editor"));

    retro_test::show_and_pump(win);
    CHECK(win.shown());
    CHECK(win.menu_bar()->visible());
    CHECK(win.desktop()->visible());
    CHECK(win.status_line()->visible());

    const auto stacked = [&win] {
        const Fl_Widget *menu = win.menu_bar();
        const Fl_Widget *desk = win.desktop();
        const Fl_Widget *status = win.status_line();
        CHECK_EQ(menu->y(), 0);
        CHECK_EQ(menu->w(), win.w());
        CHECK_EQ(desk->y(), menu->y() + menu->h());
        CHECK_EQ(desk->w(), win.w());
        CHECK_EQ(desk->y() + desk->h(), status->y());
        CHECK_EQ(status->y() + status->h(), win.h());
        CHECK_EQ(status->w(), win.w());
    };
    stacked();
    const FLTKRetro::Pane *pane = win.desktop()->active_pane();
    REQUIRE(pane != nullptr);
    CHECK(pane->visible());
    CHECK(pane->w() > 0 && pane->h() > 0);
    CHECK(pane->x() >= 0 && pane->x() + pane->w() <= win.desktop()->w());

    win.resize(win.x(), win.y(), 900, 600);
    retro_test::pump();
    CHECK_EQ(win.w(), 900);
    CHECK_EQ(win.h(), 600);
    stacked();
    CHECK(pane->w() > 0 && pane->h() > 0);

    win.hide();
    retro_test::pump();
    CHECK(!win.shown());
}
