// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Split_Tree: split, close, swap, rotate, next, ratios, layout and the text form.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Split_Tree.H>

#include <map>
#include <ranges>
#include <string>

using FLTKRetro::Rect;
using FLTKRetro::Split_Dir;
using FLTKRetro::Split_Tree;

namespace {
// Pane ids 1, 2, 3 ... named a, b, c ...
std::string name(const int pane) { return std::string(1, static_cast<char>('a' + pane - 1)); }

int from_name(const std::string &n) { return n.size() == 1 && n[0] >= 'a' && n[0] <= 'z' ? n[0] - 'a' + 1 : 0; }

std::string text(const Split_Tree &t) { return t.to_string(name); }

std::map<int, Rect> rects(const Split_Tree &t, const Rect area, const int min_w = 0, const int min_h = 0)
{
    std::vector<Split_Tree::Placement> out;
    t.layout(area, min_w, min_h, out);
    std::map<int, Rect> m;
    for (const auto &[pane_, rect_] : out) {
        m[pane_] = rect_;
    }
    return m;
}

RETRO_TEST(split_tree, edit)
{
    Split_Tree t;
    CHECK(t.empty() && t.count() == 0 && text(t).empty());
    CHECK(t.next(1, 1) == 0);
    t.reset(1);
    CHECK(text(t) == "a" && t.count() == 1 && t.splits() == 0);

    CHECK(t.split(1, Split_Dir::Columns, 2));
    CHECK(text(t) == "cols(a, b)");
    CHECK(t.split(2, Split_Dir::Rows, 3, 0.25));
    CHECK(text(t) == "cols(a, rows(b, c, 0.25))");
    CHECK(t.count() == 3 && t.splits() == 2);
    CHECK((t.panes() == std::vector<int>{1, 2, 3}));
    CHECK(!t.split(9, Split_Dir::Rows, 4));       // no such pane
    CHECK(!t.split(1, Split_Dir::Rows, 2));       // id already used

    CHECK(t.next(1, 1) == 2 && t.next(3, 1) == 1 && t.next(1, -1) == 3);

    CHECK(t.swap(1, 3));
    CHECK(text(t) == "cols(c, rows(b, a, 0.25))");
    CHECK(t.rotate(2));
    CHECK(text(t) == "cols(c, cols(b, a, 0.25))");
    CHECK(t.replace(3, 4));
    CHECK(text(t) == "cols(d, cols(b, a, 0.25))");
    CHECK(!t.contains(3) && t.contains(4));

    CHECK(t.close(2));                            // the sibling takes the space
    CHECK(text(t) == "cols(d, a)");
    CHECK(t.close(4));
    CHECK(text(t) == "a");
    CHECK(t.close(1));
    CHECK(t.empty());
    CHECK(!t.close(1));
}

RETRO_TEST(split_tree, ratios)
{
    Split_Tree t;
    CHECK(t.parse("cols(a, rows(b, c, 0.7), 0.25)", from_name));
    CHECK(t.ratio(0) == 0.25 && t.ratio(1) == 0.7 && t.ratio(2) == -1);
    CHECK(t.set_ratio(1, 0.99) && t.ratio(1) == 0.95);   // clamped
    CHECK(t.set_ratio(1, 0.0) && t.ratio(1) == 0.05);
    CHECK(!t.set_ratio(5, 0.5));
    t.equalize();
    CHECK(text(t) == "cols(a, rows(b, c))");

    // A copy is deep.
    Split_Tree u = t;
    CHECK(u.close(1));
    CHECK(text(t) == "cols(a, rows(b, c))" && text(u) == "rows(b, c)");
}

RETRO_TEST(split_tree, layout)
{
    Split_Tree t;
    CHECK(t.parse("cols(a, rows(b, c), 0.25)", from_name));
    const auto r = rects(t, {.x = 0, .y = 0, .w = 400, .h = 200});
    CHECK(r.size() == 3);
    CHECK(r.at(1).x == 0 && r.at(1).w == 100 && r.at(1).h == 200);
    CHECK(r.at(2).x == 100 && r.at(2).y == 0 && r.at(2).w == 300 && r.at(2).h == 100);
    CHECK(r.at(3).x == 100 && r.at(3).y == 100 && r.at(3).h == 100);

    // The panes tile the area exactly.
    int area = 0;
    for (const auto &val_: r | std::views::values) {
        area += val_.w * val_.h;
    }
    CHECK(area == 400 * 200);

    // A minimum size moves the divider.
    const auto m = rects(t, {.x = 0, .y = 0, .w = 400, .h = 200}, 160, 50);
    CHECK(m.at(1).w == 160 && m.at(2).w == 240);

    // Dividers: one per split, with ids in pre-order.
    std::vector<Split_Tree::Placement> out;
    std::vector<Split_Tree::Divider> div;
    t.layout({.x = 0, .y = 0, .w = 400, .h = 200}, 0, 0, out, &div);
    CHECK(div.size() == 2);
    bool cols = false, rows = false;
    for (const auto &d : div) {
        if (d.split == 0) {
            cols = d.dir == Split_Dir::Columns && d.area.w == 400;
        }
        if (d.split == 1) {
            rows = d.dir == Split_Dir::Rows && d.area.x == 100 && d.area.w == 300;
        }
    }
    CHECK(cols && rows);
}

// Per-pane minimum sizes: a: 150 wide, c: 120 wide and 80 high, others 20 x 10.
FLTKRetro::Size pane_min(const int pane)
{
    if (pane == 1) {
        return {.w = 150, .h = 10};
    }
    if (pane == 3) {
        return {.w = 120, .h = 80};
    }
    return {.w = 20, .h = 10};
}

std::map<int, Rect> min_rects(const Split_Tree &t, const Rect area)
{
    std::vector<Split_Tree::Placement> out;
    t.layout(area, pane_min, out);
    std::map<int, Rect> m;
    for (const auto &[pane_, rect_] : out) {
        m[pane_] = rect_;
    }
    return m;
}

RETRO_TEST(split_tree, min_size)
{
    Split_Tree t;
    CHECK(t.min_size(pane_min) == (FLTKRetro::Size{.w = 0, .h = 0}));
    CHECK(t.parse("cols(a, rows(b, c, 0.5), 0.1)", from_name));
    // Columns add the widths and take the larger height; rows the reverse.
    CHECK(t.min_size(pane_min) == (FLTKRetro::Size{.w = 150 + 120, .h = 10 + 80}));

    // A ratio that would make a too narrow is clamped to a's minimum.
    auto r = min_rects(t, {.x = 0, .y = 0, .w = 400, .h = 200});
    CHECK(r.at(1).w == 150 && r.at(2).x == 150 && r.at(2).w == 250);

    // ... and from the other side: b|c may not get narrower than c needs.
    CHECK(t.parse("cols(a, rows(b, c, 0.5), 0.9)", from_name));
    r = min_rects(t, {.x = 0, .y = 0, .w = 400, .h = 200});
    CHECK(r.at(1).w == 280 && r.at(3).w == 120);

    // Nested rows: c keeps its 80 px height when the ratio says 0.95.
    CHECK(t.parse("cols(a, rows(b, c, 0.95), 0.5)", from_name));
    r = min_rects(t, {.x = 0, .y = 0, .w = 400, .h = 200});
    CHECK(r.at(3).h == 80 && r.at(2).h == 120);

    // Shrinking the area keeps every minimum while it fits ...
    r = min_rects(t, {.x = 0, .y = 0, .w = 270, .h = 90});
    CHECK(r.at(1).w == 150 && r.at(3).w == 120 && r.at(3).h == 80 && r.at(2).h == 10);
    // ... and below min_size() the panes still tile the area.
    r = min_rects(t, {.x = 0, .y = 0, .w = 200, .h = 50});
    int area = 0;
    for (const auto &val_: r | std::views::values) {
        area += val_.w * val_.h;
    }
    CHECK(area == 200 * 50);
    CHECK(r.at(1).w + r.at(2).w == 200);
}

RETRO_TEST(split_tree, parse)
{
    Split_Tree t;
    CHECK(t.parse("  rows( a ,cols(b,c ,0.3) )  ", from_name));
    CHECK(text(t) == "rows(a, cols(b, c, 0.3))");
    CHECK(t.parse("a", from_name) && text(t) == "a");

    // Round trip.
    const std::string spec = "cols(a, rows(cols(b, c, 0.45), d, 0.74), 0.2)";
    CHECK(t.parse(spec, from_name) && text(t) == spec);

    // Errors leave the tree as it was.
    const char *bad[] = {"", "cols(a)", "cols(a, b", "cols(a, b, 2)", "cols(a, b, x)",
                         "rows(a, B)", "a b", "cols(a, b))", "split(a, b)"};
    for (const char *s : bad) {
        std::string error;
        CHECK(!t.parse(s, from_name, &error));
        CHECK(!error.empty());
        CHECK(text(t) == spec);
    }
    std::string error;
    t.parse("rows(a, B)", from_name, &error);
    CHECK(error.find("unknown view 'B'") != std::string::npos);
}
} // namespace

