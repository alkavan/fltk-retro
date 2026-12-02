// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Form hotkeys are opt-in: after style(), form widgets take Alt+letter only
// with form_hotkeys(true); menus always keep theirs. (No display needed: the
// widgets are made and styled, never shown.)

#include "retro_test.h"

#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Tabs.H>

#include <cstring>

RETRO_TEST(hotkeys, form)
{
    Fl_Group g(0, 0, 400, 400);
    auto *button = new Fl_Button(0, 0, 80, 20, "&OK");
    auto *check = new Fl_Check_Button(0, 30, 80, 20, "&Wrap");
    auto *input = new Fl_Input(0, 60, 80, 20, "&Name");
    auto *choice = new Fl_Choice(0, 90, 80, 20, "&Mode");
    auto *spinner = new Fl_Spinner(0, 120, 80, 20, "&Size");
    const auto *box = new Fl_Box(0, 150, 80, 20, "Search & Replace");

    auto *bar = new Fl_Menu_Bar(0, 180, 200, 20);
    bar->add("&File/E&xit");
    auto *tabs = new Fl_Tabs(0, 210, 200, 100);
    auto *lists = new Fl_Group(0, 230, 200, 80, "&Lists");
    lists->end();
    auto *more = new Fl_Group(0, 230, 200, 80, "Q && &A");
    more->end();
    tabs->end();
    g.end();
    // Plain Fl_Tabs looks for the '&' in the label text itself.
    auto tab_hotkey = [](const Fl_Widget *w) { return Fl_Widget::label_shortcut(w->label()); };
    Fl_Widget *form[] = {button, check, input, choice, spinner};

    // Off by default: no form widget takes its '&' letter, the menu bar does.
    CHECK(!FLTKRetro::form_hotkeys());
    FLTKRetro::style(&g);
    for (const Fl_Widget *w : form) {
        CHECK(!w->shortcut_label());
    }
    CHECK(!box->shortcut_label() && box->labeltype() == FL_NORMAL_LABEL);   // a literal '&'
    CHECK(bar->shortcut_label());
    CHECK(!tab_hotkey(lists) && std::strcmp(lists->label(), "Lists") == 0);
    CHECK(!tab_hotkey(more) && std::strcmp(more->label(), "Q && A") == 0);
    FLTKRetro::style(&g);   // again: nothing more to take out
    CHECK(std::strcmp(lists->label(), "Lists") == 0);

    // Opt in: every form widget with a '&' takes it, static text still not.
    FLTKRetro::form_hotkeys(true);
    FLTKRetro::style(&g);
    for (const Fl_Widget *w : form) {
        CHECK(w->shortcut_label());
    }
    CHECK(!box->shortcut_label());
    CHECK(bar->shortcut_label());
    CHECK(tab_hotkey(lists) == 'L' && std::strcmp(lists->label(), "&Lists") == 0);
    CHECK(tab_hotkey(more) == 'A' && std::strcmp(more->label(), "Q && &A") == 0);

    // And off again.
    FLTKRetro::form_hotkeys(false);
    FLTKRetro::style(&g);
    for (const Fl_Widget *w : form) {
        CHECK(!w->shortcut_label());
    }
    CHECK(bar->shortcut_label());
    CHECK(!tab_hotkey(lists));

    // A page relabeled meanwhile keeps its new label when they come back on.
    lists->label("Files");
    FLTKRetro::form_hotkeys(true);
    FLTKRetro::style(&g);
    CHECK(std::strcmp(lists->label(), "Files") == 0);
    CHECK(std::strcmp(more->label(), "Q && &A") == 0);
}
