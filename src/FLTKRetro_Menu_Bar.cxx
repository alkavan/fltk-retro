// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Menu_Bar.H>

#include <FLTKRetro/fltkr_theme.H>
#include "common.h"

#include <FL/Fl.H>
#include <FL/Fl_Input_.H>
#include <FL/Fl_Text_Display.H>

namespace FLTKRetro {

namespace {

bool g_menu_shortcuts_when_typing = false;

bool text_input_has_focus()
{
    Fl_Widget *w = Fl::focus();
    if (!w) {
        return false;
    }
    return dynamic_cast<Fl_Input_ *>(w) != nullptr ||
           dynamic_cast<Fl_Text_Display *>(w) != nullptr;
}

bool is_function_key(const int key)
{
    return key >= FL_F + 1 && key <= FL_F + 12;
}

} // namespace

void menu_shortcuts_when_typing(const bool allow)
{
    g_menu_shortcuts_when_typing = allow;
}

bool menu_shortcuts_when_typing()
{
    return g_menu_shortcuts_when_typing;
}

bool menu_shortcut_ok(const int key, const int modifiers)
{
    if (g_menu_shortcuts_when_typing) {
        return true;
    }
    const int chord = modifiers & (FL_CTRL | FL_ALT | FL_META | FL_COMMAND);
    if (chord != 0) {
        return true;
    }
    return is_function_key(key);
}

std::string menu_escape(const std::string &text)
{
    std::string out;
    for (const char c : text) {
        out += c == '/' ? std::string("\\/") : c == '&' ? std::string("&&") : std::string(1, c);
    }
    return out;
}

Menu_Bar::Menu_Bar(const int x, const int y, const int w, const int h)
    : Fl_Menu_Bar(x, y, w, h) { style(this); }

Menu_Bar::~Menu_Bar() { detail::set_check_items(this, {}); }

void Menu_Bar::open()
{
    style_menu_items(this);
    if (menu() && menu()->label()) {
        play_menu(menu());
    }
}

int Menu_Bar::handle(const int event)
{
    if (event == FL_SHORTCUT && Fl::event_key() == FL_F + 10
        && !Fl::event_state(FL_SHIFT | FL_CTRL | FL_ALT)) {
        open();
        return 1;
    }
    if (event == FL_SHORTCUT && text_input_has_focus() &&
        !menu_shortcut_ok(Fl::event_key(), Fl::event_state())) {
        return 0;
    }
    if (event == FL_PUSH || event == FL_SHORTCUT) {   // items added since the last draw
        style_menu_items(this);
    }
    return Fl_Menu_Bar::handle(event);
}

void Menu_Bar::draw()
{
    style_menu_items(this);
    Fl_Menu_Bar::draw();
}

} // namespace FLTKRetro
