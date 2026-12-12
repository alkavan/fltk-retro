// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Plain menu shortcuts are off while typing (the default). Ctrl, Alt, Meta,
// and function keys still run. This tests the policy; no widget is shown.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Menu_Bar.H>

#include <FL/Enumerations.H>

using FLTKRetro::menu_shortcut_ok;
using FLTKRetro::menu_shortcuts_when_typing;

RETRO_TEST(menu, shortcut_policy)
{
    // Leave the default as we found it.
    const bool saved = menu_shortcuts_when_typing();
    menu_shortcuts_when_typing(false);
    CHECK(!menu_shortcuts_when_typing());

    CHECK(menu_shortcut_ok('n', FL_CTRL));
    CHECK(menu_shortcut_ok('x', FL_ALT));
    CHECK(menu_shortcut_ok('s', FL_CTRL | FL_SHIFT));
    CHECK(menu_shortcut_ok(FL_F + 2, 0));
    CHECK(menu_shortcut_ok(FL_F + 10, 0));
    CHECK(menu_shortcut_ok(FL_F + 8, FL_SHIFT));

    CHECK(!menu_shortcut_ok(' ', 0));
    CHECK(!menu_shortcut_ok(FL_Delete, 0));
    CHECK(!menu_shortcut_ok(FL_Insert, 0));
    CHECK(!menu_shortcut_ok(FL_BackSpace, 0));
    CHECK(!menu_shortcut_ok('a', 0));
    CHECK(!menu_shortcut_ok('a', FL_SHIFT));

    menu_shortcuts_when_typing(true);
    CHECK(menu_shortcuts_when_typing());
    CHECK(menu_shortcut_ok(' ', 0));
    CHECK(menu_shortcut_ok(FL_Delete, 0));

    menu_shortcuts_when_typing(saved);
}
