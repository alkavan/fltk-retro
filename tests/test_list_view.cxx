// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// List_View items, dimmed state, selection, and take_over. No display
// needed: the list is created and queried, never shown.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_List_View.H>
#include <FLTKRetro/fltkr_theme.H>

#include <cstdint>

using FLTKRetro::List_View;
using FLTKRetro::Surface;
using FLTKRetro::init_theme;

namespace {

RETRO_TEST(list_view, items)
{
    init_theme();
    List_View list(0, 0, 200, 120, Surface::Tool);
    CHECK(list.item_count() == 0);
    CHECK(list.selected() == 0);
    CHECK(list.surface() == Surface::Tool);

    const int a = list.add_item("One");
    const int b = list.add_item("Two", true, reinterpret_cast<void *>(static_cast<intptr_t>(42)));
    CHECK(a == 1 && b == 2);
    CHECK(list.item_count() == 2);
    CHECK(list.item_label(1) == "One");
    CHECK(!list.item_dimmed(1));
    CHECK(list.item_dimmed(2));
    CHECK(reinterpret_cast<intptr_t>(list.item_data(2)) == 42);
    CHECK(list.item_label(0).empty());
    CHECK(!list.item_dimmed(99));

    list.item_dimmed(1, true);
    CHECK(list.item_dimmed(1));
    list.item_label(2, "Done");
    CHECK(list.item_label(2) == "Done");
    list.item_data(1, reinterpret_cast<void *>(static_cast<intptr_t>(7)));
    CHECK(reinterpret_cast<intptr_t>(list.item_data(1)) == 7);

    list.selected(2);
    CHECK(list.selected() == 2);
    list.selected(0);
    CHECK(list.selected() == 0);

    list.remove_item(1);
    CHECK(list.item_count() == 1);
    CHECK(list.item_label(1) == "Done");
    list.clear_items();
    CHECK(list.item_count() == 0);
}

RETRO_TEST(list_view, take_over)
{
    init_theme();
    List_View a(0, 0, 200, 120);
    a.add_item("Keep", false, reinterpret_cast<void *>(static_cast<intptr_t>(7)));
    a.add_item("Dim", true);
    a.selected(1);
    List_View b(0, 0, 200, 120, Surface::Dialog);
    b.take_over(&a);
    CHECK(b.item_count() == 2);
    CHECK(b.item_label(1) == "Keep");
    CHECK(b.item_dimmed(2));
    CHECK(reinterpret_cast<intptr_t>(b.item_data(1)) == 7);
    CHECK(b.selected() == 1);
    CHECK(b.surface() == Surface::Window);
}

} // namespace
