// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Shared between fltkr_theme.cxx, fltkr_boxtype.cxx and fltkr_style.cxx;
// not part of the API.
#pragma once

#include <string>
#include <vector>

class Fl_Menu_;

namespace FLTKRetro::detail {

// Checkable menu items, by label text pointer: MENU_LABEL draws "√" (or
// nothing) over FLTK's own check box or radio dot. style_menu_items() keeps
// the list current; it runs whenever a menu bar opens.
struct Check_Item {
    const char *text;
    bool checked;
};
void set_check_items(const Fl_Menu_ *menu, const std::vector<Check_Item> &items);

void register_boxtypes();    // fltkr_boxtype.cxx
void register_labeltypes();  // fltkr_boxtype.cxx
void apply_globals();        // fltkr_theme.cxx: FLTK default colors from the scheme

// App_Info::vendor, set by Application. font_dirs() uses it for share/<vendor>/.
void set_asset_vendor(const std::string &vendor);

} // namespace FLTKRetro::detail
