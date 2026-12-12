// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Desktop pane cleanup: close_all(), Fl_Group::clear() (not virtual in FLTK
// 1.4), destruction, and opening again afterwards. shown_panes shows the desktop
// in a main window and closes it by itself.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Desktop.H>
#include <FLTKRetro/FLTKRetro_Main_Window.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>

using FLTKRetro::Desktop;
using FLTKRetro::Pane;
using FLTKRetro::View;

namespace {

// Counts how many probe widgets are still alive (pane content).
struct Probe : Fl_Box {
    int *live;
    Probe(int *n) : Fl_Box(0, 0, 10, 10), live(n) { ++*live; }
    ~Probe() override { --*live; }
};

View make(int *live, const std::string &title)
{
    return View{new Probe(live), title};
}

void add_kinds(Desktop &desk, int *live)
{
    desk.add_kind("editor", "Editor", [live](const std::string &) { return make(live, "DEMO.CPP"); });
    desk.add_kind("output", "Output", [live](const std::string &) { return make(live, "Message"); });
}

RETRO_TEST(desktop, close_all)
{
    int live = 0;
    Desktop desk(0, 0, 640, 400);
    add_kinds(desk, &live);

    CHECK(desk.count() == 0 && desk.active_pane() == nullptr && desk.layout().empty());
    CHECK(desk.open("editor") && desk.open("output"));
    CHECK(desk.count() == 2 && live == 2);
    CHECK(desk.active_pane() && desk.active_pane()->kind == "output");
    CHECK(desk.layout() == "cols(editor, output)");
    CHECK(desk.panes().size() == 2);
    CHECK(desk.children() == 2);
    desk.zoom();
    CHECK(desk.zoomed());

    int changes = 0;
    desk.on_change = [&] { ++changes; };
    desk.close_all();
    Fl::do_widget_deletion();

    CHECK(desk.count() == 0 && live == 0);
    CHECK(desk.active_pane() == nullptr && desk.panes().empty());
    CHECK(desk.layout().empty() && !desk.zoomed());
    CHECK(desk.children() == 0);
    CHECK(changes == 1);

    // Opening again after a close uses the same factories and fresh ids.
    CHECK(desk.open("editor") && desk.open("output"));
    CHECK(desk.count() == 2 && live == 2);
    CHECK(desk.layout() == "cols(editor, output)");
    CHECK(desk.pane(1) && desk.pane(1)->kind == "editor");
    CHECK(desk.pane(2) && desk.pane(2)->kind == "output");

    desk.close_all();
    Fl::do_widget_deletion();
    CHECK(desk.count() == 0 && live == 0);

    CHECK(desk.layout("cols(output, editor, 0.25)"));
    CHECK(desk.count() == 2 && live == 2);
    CHECK(desk.layout() == "cols(output, editor, 0.25)");
}

RETRO_TEST(desktop, group_clear)
{
    int live = 0;
    Desktop desk(0, 0, 640, 400);
    add_kinds(desk, &live);
    // Three panes so Fl_Group::clear() takes its on_remove() fast path
    // (children_ > 2), not only the remove() path used for one or two.
    CHECK(desk.open("editor") && desk.open("output") && desk.open("editor"));
    CHECK(desk.count() == 3 && live == 3);

    int changes = 0;
    desk.on_change = [&] { ++changes; };
    // The non-virtual Fl_Group::clear(): on_remove() must drop the bookkeeping
    // so the desktop can be used again.
    static_cast<Fl_Group &>(desk).clear();

    CHECK(desk.count() == 0 && live == 0);
    CHECK(desk.active_pane() == nullptr && desk.layout().empty());
    CHECK(desk.children() == 0);
    CHECK(changes >= 1);

    CHECK(desk.open("editor"));
    CHECK(desk.count() == 1 && live == 1);
    CHECK(desk.layout() == "editor");
    CHECK(desk.active_pane() && desk.active_pane()->kind == "editor");
}

RETRO_TEST(desktop, destruction)
{
    int live = 0;
    int changes = 0;
    {
        Desktop desk(0, 0, 640, 400);
        add_kinds(desk, &live);
        CHECK(desk.open("editor") && desk.open("output") && desk.open("editor"));
        CHECK(live == 3 && desk.count() == 3);
        desk.on_change = [&] { ++changes; };
        desk.on_relayout = [&] { ++changes; };
        // Leaving the block destroys the desktop; callbacks must not run.
        changes = 0;
    }
    CHECK(live == 0);
    CHECK(changes == 0);

    // close_all(), then destroy an empty desktop.
    {
        Desktop desk(0, 0, 640, 400);
        add_kinds(desk, &live);
        desk.open("editor");
        desk.close_all();
        Fl::do_widget_deletion();
        CHECK(live == 0 && desk.count() == 0);
    }
    CHECK(live == 0);
}

RETRO_TEST(desktop, shown_panes)
{
    // Open panes in a shown frame, then next, zoom, and close through the API.
    CHECK(FLTKRetro::init_theme("classic"));
    FLTKRetro::Main_Window win(800, 500, "Test");
    FLTKRetro::Desktop *desk = win.desktop();
    int live = 0;
    add_kinds(*desk, &live);
    REQUIRE(desk->open("editor"));
    REQUIRE(desk->open("output"));
    retro_test::show_and_pump(win);
    CHECK(win.shown());
    REQUIRE_EQ(desk->count(), 2);
    const std::vector<FLTKRetro::Pane *> panes = desk->panes();
    CHECK(panes[0]->visible() && panes[1]->visible());
    CHECK(panes[0]->x() + panes[0]->w() <= panes[1]->x());   // side by side, no overlap
    CHECK(desk->active_pane() == panes[1]);

    desk->next();
    retro_test::pump();
    CHECK(desk->active_pane() == panes[0]);

    desk->zoom();
    retro_test::pump();
    CHECK(desk->zoomed());
    CHECK_EQ(panes[0]->w(), desk->w());
    CHECK_EQ(panes[0]->h(), desk->h());
    desk->zoom();
    retro_test::pump();
    CHECK(!desk->zoomed());
    CHECK(panes[0]->w() < desk->w());

    CHECK(desk->close_active());
    retro_test::pump();
    Fl::do_widget_deletion();
    CHECK_EQ(desk->count(), 1);
    CHECK_EQ(live, 1);
    CHECK_EQ(desk->panes()[0]->w(), desk->w());   // the remaining pane takes the space

    win.hide();
    retro_test::pump();
    CHECK(!win.shown());
}

} // namespace

RETRO_TEST(desktop, swap_previous)
{
    int live = 0;
    Desktop desk(0, 0, 800, 600);
    add_kinds(desk, &live);
    desk.add_kind("gallery", "Gallery", [&live](const std::string &) { return make(&live, "Gallery"); });
    CHECK(desk.open("editor") && desk.open("output") && desk.open("gallery"));

    auto kinds = [&] {
        std::vector<std::string> k;
        for (const Pane *p : desk.panes()) {
            k.push_back(p->kind);
        }
        return k;
    };

    CHECK(kinds() == std::vector<std::string>({"editor", "output", "gallery"}));
    CHECK(desk.active_pane() && desk.active_pane()->kind == "gallery");

    // Shift+F7: swap the active pane with the previous one; it stays active.
    CHECK(desk.swap_previous());
    CHECK(kinds() == std::vector<std::string>({"editor", "gallery", "output"}));
    CHECK(desk.active_pane()->kind == "gallery");

    // F7: swap with the next pane, the reverse of the previous swap.
    CHECK(desk.swap_next());
    CHECK(kinds() == std::vector<std::string>({"editor", "output", "gallery"}));
    CHECK(desk.active_pane()->kind == "gallery");
}
