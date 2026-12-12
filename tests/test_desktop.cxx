// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Desktop pane cleanup: close_all(), Fl_Group::clear() (not virtual in FLTK
// 1.4), destruction, and opening again afterward; panes that are not closable.
// shown_panes and shown_not_closable show the desktop in a main window and
// close it by themselves.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Desktop.H>
#include <FLTKRetro/FLTKRetro_Main_Window.H>
#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Window.H>

using FLTKRetro::Desktop;
using FLTKRetro::Pane;
using FLTKRetro::View;

namespace {

// Counts how many probe widgets are still alive (pane content).
struct Probe : Fl_Box {
    int *live;
    explicit Probe(int *n) : Fl_Box(0, 0, 10, 10), live(n) { ++*live; }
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

RETRO_TEST(desktop, not_closable)
{
    int live = 0;
    Desktop desk(0, 0, 800, 600);
    add_kinds(desk, &live);
    std::vector<std::string> messages;
    desk.on_message = [&](const std::string &m) { messages.push_back(m); };

    Pane *center = desk.open("editor");
    REQUIRE(center);
    CHECK(center->closable());   // closable unless the application says otherwise
    center->closable(false);
    CHECK(!center->closable());

    // Closing the only pane does nothing.
    CHECK(!desk.close_active());
    CHECK(desk.count() == 1 && desk.active_pane() == center && live == 1);
    CHECK(messages.size() == 1 && !messages[0].empty());

    // The close box calls on_close; it ends up in close_active() too.
    center->on_close(center);
    CHECK(desk.count() == 1 && messages.size() == 2);

    // Split, next, swap, zoom, and rotate work on it. A split is closable.
    const Pane *side = desk.split(FLTKRetro::Split_Dir::Columns);
    REQUIRE(side);
    CHECK(side->closable() && desk.active_pane() == side);
    CHECK(desk.count() == 2);
    desk.next();
    CHECK(desk.active_pane() == center);
    CHECK(!desk.close_active() && desk.count() == 2);
    CHECK(desk.swap_next());
    CHECK(desk.panes()[1] == center && desk.active_pane() == center);
    CHECK(!center->closable());   // the flag stays with the pane
    CHECK(desk.rotate());
    desk.zoom();
    CHECK(desk.zoomed());
    CHECK(!desk.close_active() && desk.zoomed() && desk.count() == 2);
    desk.zoom();

    // The other pane closes as usual; the center pane takes the space.
    desk.next();
    CHECK(desk.active_pane() == side);
    CHECK(desk.close_active());
    Fl::do_widget_deletion();
    CHECK(desk.count() == 1 && desk.active_pane() == center && live == 1);
    CHECK(messages.size() == 4);   // the four refusals above, none for this close
}

RETRO_TEST(desktop, not_closable_close_all)
{
    int live = 0;
    Desktop desk(0, 0, 800, 600);
    add_kinds(desk, &live);
    std::vector<std::string> messages;
    desk.on_message = [&](const std::string &m) { messages.push_back(m); };

    REQUIRE(desk.open("editor") && desk.open("output") && desk.open("editor"));
    Pane *keep = desk.pane(2);
    keep->closable(false);
    desk.zoom();
    desk.activate_number(1);

    int changes = 0;
    desk.on_change = [&] { ++changes; };
    desk.close_all();
    Fl::do_widget_deletion();

    // Only the pane that cannot be closed is left, and it is active.
    CHECK(desk.count() == 1 && live == 1 && desk.children() == 1);
    CHECK(desk.pane(2) == keep && desk.active_pane() == keep && keep->selected());
    CHECK(desk.layout() == "output");
    CHECK(changes >= 1);
    CHECK(messages.empty());

    // Opening again splits the pane that stayed; it can then be closed.
    const Pane *extra = desk.open("editor");
    REQUIRE(extra);
    CHECK(desk.count() == 2 && desk.active_pane() == extra);
    CHECK(desk.close_active());
    Fl::do_widget_deletion();
    CHECK(desk.count() == 1 && desk.active_pane() == keep);

    // Everything closable: close_all() empties the desktop as before.
    keep->closable(true);
    desk.close_all();
    Fl::do_widget_deletion();
    CHECK(desk.count() == 0 && live == 0 && desk.active_pane() == nullptr);
}

RETRO_TEST(desktop, not_closable_kept_by_views)
{
    int live = 0;
    Desktop desk(0, 0, 800, 600);
    add_kinds(desk, &live);
    REQUIRE(desk.open("editor") && desk.open("output"));
    desk.pane(1)->closable(false);

    // A new view in the pane (Window > Change View) and a rebuild (after a
    // font change) keep the flag.
    desk.activate_number(1);
    CHECK(desk.change_kind("output"));
    Fl::do_widget_deletion();
    REQUIRE(desk.pane(1));
    CHECK(desk.pane(1)->kind == "output" && !desk.pane(1)->closable());
    CHECK(desk.pane(2)->closable());

    desk.rebuild();
    Fl::do_widget_deletion();
    CHECK(!desk.pane(1)->closable() && desk.pane(2)->closable());
    CHECK(live == 2);

    // A new layout replaces every pane, closable or not; the new ones are closable.
    CHECK(desk.layout("cols(editor, output)"));
    Fl::do_widget_deletion();
    CHECK(desk.count() == 2 && desk.pane(1)->closable() && desk.pane(2)->closable());
}

RETRO_TEST(desktop, divider_cursor)
{
    // The desktop sets the resize cursor over a divider and the default one
    // elsewhere, and only when that changes: a view sets its own cursor (the
    // text cursor) on every move, which the desktop must not undo each time.
    int live = 0;
    Desktop desk(0, 0, 800, 600);
    add_kinds(desk, &live);
    REQUIRE(desk.open("editor") && desk.open("output"));
    const Pane *left = desk.panes()[0];
    const Pane *right = desk.panes()[1];
    CHECK(desk.cursor() == FL_CURSOR_DEFAULT);

    auto move = [&](const int x, const int y) {
        Fl::e_x = x;
        Fl::e_y = y;
        desk.handle(FL_MOVE);
        return desk.cursor();
    };
    const int y = desk.y() + desk.h() / 2;
    CHECK(move(left->x() + left->w() / 2, y) == FL_CURSOR_DEFAULT);

    // The divider is somewhere between the two panes.
    Fl_Cursor over = FL_CURSOR_DEFAULT;
    for (int x = left->x() + left->w() - 4; x <= right->x() + 4 && over == FL_CURSOR_DEFAULT; ++x) {
        over = move(x, y);
    }
    CHECK(over == FL_CURSOR_WE);

    // Back over a pane: the default cursor, once; moving on changes nothing.
    CHECK(move(right->x() + right->w() / 2, y) == FL_CURSOR_DEFAULT);
    CHECK(move(right->x() + right->w() / 2 + 1, y) == FL_CURSOR_DEFAULT);

    // Stacked panes have a horizontal divider: the north-south cursor.
    CHECK(desk.close_active());
    Fl::do_widget_deletion();
    REQUIRE(desk.open("output", FLTKRetro::Split_Dir::Rows));
    const Pane *top = desk.panes()[0];
    const Pane *bottom = desk.panes()[1];
    const int x = desk.x() + desk.w() / 2;
    over = FL_CURSOR_DEFAULT;
    for (int yy = top->y() + top->h() - 4; yy <= bottom->y() + 4 && over == FL_CURSOR_DEFAULT; ++yy) {
        over = move(x, yy);
    }
    CHECK(over == FL_CURSOR_NS);

    desk.handle(FL_LEAVE);
    CHECK(desk.cursor() == FL_CURSOR_DEFAULT);
}

RETRO_TEST(desktop, shown_panes)
{
    // Open panes in a shown frame, then next, zoom, and close through the API.
    CHECK(FLTKRetro::init_theme("classic"));
    FLTKRetro::Main_Window win(800, 500, "Test");
    Desktop *desk = win.desktop();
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

RETRO_TEST(desktop, shown_not_closable)
{
    // Alt+F3, close_active(), and a click on the close box leave a pane that is
    // not closable open; the same click closes one that is.
    CHECK(FLTKRetro::init_theme("classic"));
    FLTKRetro::Main_Window win(800, 500, "Test");
    Desktop *desk = win.desktop();
    int live = 0;
    add_kinds(*desk, &live);
    win.add_window_menu("&Window", {});
    REQUIRE(desk->open("editor"));
    Pane *center = desk->open("output");
    REQUIRE(center);
    center->closable(false);
    retro_test::show_and_pump(win);
    CHECK(win.shown());
    REQUIRE_EQ(desk->count(), 2);
    CHECK(desk->active_pane() == center);

    std::string message;
    desk->on_message = [&](const std::string &m) { message = m; };

    // Alt+F3 goes through the Window menu's shortcut.
    Fl::e_keysym = FL_F + 3;
    Fl::e_state = FL_ALT;
    Fl::e_text = const_cast<char *>("");
    Fl::e_length = 0;
    Fl::handle(FL_SHORTCUT, &win);
    retro_test::pump();
    Fl::do_widget_deletion();
    CHECK_EQ(desk->count(), 2);
    CHECK(desk->active_pane() == center && center->visible());
    CHECK(!message.empty());

    CHECK(!desk->close_active());
    retro_test::pump();
    CHECK_EQ(desk->count(), 2);

    // A click on the close box is ignored. Pane::handle() needs the event position.
    namespace m = FLTKRetro::metrics;
    auto click_close_box = [&](Pane *p) {
        Fl::e_x = p->x() + 3 * m::cell_w();
        Fl::e_y = p->y() + m::content_y() / 2;
        Fl::e_keysym = FL_Button + FL_LEFT_MOUSE;
        return p->handle(FL_PUSH);
    };
    click_close_box(center);
    retro_test::pump();
    Fl::do_widget_deletion();
    CHECK_EQ(desk->count(), 2);

    // The pane that can be closed does close from its box (so the position is right).
    desk->next();
    Pane *other = desk->active_pane();
    REQUIRE(other && other != center);
    click_close_box(other);
    retro_test::pump();
    Fl::do_widget_deletion();
    CHECK_EQ(desk->count(), 1);
    CHECK(desk->active_pane() == center);
    CHECK_EQ(live, 1);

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
