// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The widget gallery view: every themed FLTK widget on one scrolling page,
// and PaletteStrip, the 16 colors with their index and name.
#pragma once
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Widget.H>

class PaletteStrip : public Fl_Widget {
public:
    PaletteStrip(int x, int y, int w, int h);
    static constexpr int COLS = 4, ROWS = 4;
    void draw() override;
};

// The page scrolls up and down only. It is never narrower than page_w() plus
// a scroll bar: the desktop is told so through View::min (see demo_app.cxx).
class Gallery : public Fl_Scroll {
public:
    Gallery(int x, int y, int w, int h);
    static int col_w();    // one column of widgets: 27 character cells
    static int page_w();   // three columns and the margins
};
