// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include "gallery.h"

#include <FLTKRetro/FLTKRetro.H>

#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Counter.H>
#include <FL/Fl_Float_Input.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Light_Button.H>
#include <FL/Fl_Multi_Browser.H>
#include <FL/Fl_Output.H>
#include <FL/Fl_Progress.H>
#include <FL/Fl_Repeat_Button.H>
#include <FL/Fl_Round_Button.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/Fl_Secret_Input.H>
#include <FL/Fl_Slider.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Toggle_Button.H>
#include <FL/Fl_Tree.H>
#include <FL/Fl_Value_Input.H>
#include <FL/Fl_Value_Slider.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cstdio>
#include <string>

namespace m = FLTKRetro::metrics;

// ---- PaletteStrip ------------------------------------------------------------

PaletteStrip::PaletteStrip(const int x, const int y, const int w, const int h)
    : Fl_Widget(x, y, w, h) {}

void PaletteStrip::draw()
{
    // COLS x ROWS swatches with 1 px black lines between them.
    const int cw = (w() - 1) / COLS, ch = (h() - 1) / ROWS;
    fl_color(FLTKRetro::fl(FLTKRetro::Color::Black));
    fl_rectf(x(), y(), cw * COLS + 1, ch * ROWS + 1);
    fl_font(FLTKRetro::font(), FLTKRetro::font_size());
    // The RGB values show only when they fit in every cell.
    const bool show_hex = fl_width("13 LightMagenta #FFFFFF") + 6 <= cw;
    for (int i = 0; i < FLTKRetro::PALETTE_SIZE; ++i) {
        const FLTKRetro::Color c = FLTKRetro::color_at(i);
        const int cx = x() + 1 + (i % COLS) * cw, cy = y() + 1 + (i / COLS) * ch;
        fl_color(FLTKRetro::fl(c));
        fl_rectf(cx, cy, cw - 1, ch - 1);
        fl_color(FLTKRetro::contrast_ink(FLTKRetro::rgb(c)));
        // The number and name on the left, the RGB value on the right.
        char label[24], hex[12];
        std::snprintf(label, sizeof label, "%2d %s", i, FLTKRetro::name(c));
        std::snprintf(hex, sizeof hex, "#%06X", FLTKRetro::rgb(c));
        fl_draw(label, cx + 4, cy, cw - 6, ch - 1, FL_ALIGN_LEFT | FL_ALIGN_CLIP);
        if (show_hex) {
            fl_draw(hex, cx + 4, cy, cw - 8, ch - 1, FL_ALIGN_RIGHT | FL_ALIGN_CLIP);
        }
    }
}

// ---- Gallery -----------------------------------------------------------------

namespace {

void show_message(Fl_Widget *, void *)
{
    FLTKRetro::message("Information", "This is FLTKRetro::message().\n"
                                      "Text can have several lines,\n"
                                      "and long lines wrap at about forty-four columns of text.");
}

void show_ask(Fl_Widget *, void *)
{
    FLTKRetro::ask("Confirm", "Save changes to DEMO.CPP before closing?", {"Yes", "No", "Cancel"});
}

void show_input(Fl_Widget *, void *)
{
    std::string v = "FLTKRetro";
    FLTKRetro::input("Input", "Company name", v);
}

void show_open(Fl_Widget *, void *)
{
    std::string path;
    FLTKRetro::choose_file("Open a File", "*", path);
}

int col_gap() { return 3 * m::cell_w(); }

} // namespace

int Gallery::col_w() { return 27 * m::cell_w(); }
int Gallery::page_w() { return 2 * m::margin() + 3 * col_w() + 2 * col_gap(); }

Gallery::Gallery(int x, int y, int w, int h) : Fl_Scroll(x, y, w, h)
{
    box(FL_FLAT_BOX);
    type(VERTICAL);
    const int ox = x + m::margin(), oy = y + m::gap();   // page origin
    const int col_w = Gallery::col_w(), col_gap = ::col_gap();
    const int c1 = ox, c2 = ox + col_w + col_gap, c3 = ox + 2 * (col_w + col_gap);

    int bottom = oy;   // the lowest column end

    // Column 1: buttons and clusters.
    {
        int cy = oy;
        FLTKRetro::label(c1, cy, col_w, "Buttons");
        cy += m::label_h();
        const int bw = (col_w - m::gap()) / 2;
        auto *ok = new FLTKRetro::Default_Button(c1, cy, bw, m::button_h(), "&OK");
        ok->tooltip("FLTKRetro::Default_Button: Enter presses it");
        new Fl_Button(c1 + bw + m::gap(), cy, bw, m::button_h(), "&Cancel");
        cy += m::button_h() + m::gap();
        auto *help = new Fl_Button(c1, cy, bw, m::button_h(), "&Help");
        help->deactivate();
        help->tooltip("An inactive button");
        auto *toggle = new Fl_Toggle_Button(c1 + bw + m::gap(), cy, bw, m::button_h(), "&Toggle");
        toggle->value(1);
        cy += m::button_h() + m::gap();
        new Fl_Repeat_Button(c1, cy, bw, m::button_h(), "Re&peat");
        auto *lamp = new Fl_Light_Button(c1 + bw + m::gap(), cy, bw, m::button_h(), "&Lamp");
        lamp->value(1);
        cy += m::button_h() + m::gap() + m::gap();

        FLTKRetro::Form f(c1, cy, col_w);
        f.heading("Check boxes");
        f.row<Fl_Check_Button>("&Wrap long lines")->value(1);
        f.row<Fl_Check_Button>("&Auto indent")->value(1);
        f.row<Fl_Check_Button>("Create &backups");
        f.row<Fl_Check_Button>("Inactive option")->deactivate();
        f.gap(2 * m::gap());
        f.heading("Radio buttons");
        auto *r1 = f.row<Fl_Round_Button>("&Small model");
        auto *r2 = f.row<Fl_Round_Button>("&Medium model");
        for (auto *r3 = f.row<Fl_Round_Button>("&Large model");
            Fl_Round_Button *r : {r1, r2, r3}) {
            r->type(FL_RADIO_BUTTON);
        }
        r2->value(1);
        f.gap(2 * m::gap());
        auto *counter = f.field<Fl_Counter>("C&ounter");
        counter->value(42);
        counter->step(1);
        counter->lstep(10);
        counter->tooltip("Fl_Counter: single and double arrows");
        bottom = std::max(bottom, f.y());
    }

    // Column 2: text fields and choices.
    {
        FLTKRetro::Form f(c2, oy, col_w);
        f.field<Fl_Input>("&Name")->value("Turbo Vision");
        f.field<Fl_Int_Input>("&Count")->value("1990");
        f.field<Fl_Float_Input>("&Ratio")->value("0.618");
        f.field<Fl_Secret_Input>("Pass&word")->value("borland");
        auto *mode = f.field<Fl_Choice>("Mo&de");
        mode->add("Debug");
        mode->add("Release");
        mode->add("Release with symbols");
        mode->value(1);
        mode->tooltip("Fl_Choice");
        auto *ic = f.field<Fl_Input_Choice>("&Font");
        ic->add("Courier");
        ic->add("Terminal");
        ic->add("System");
        ic->value(0);
        ic->tooltip("Fl_Input_Choice: type or pick");
        auto *sp = f.field<Fl_Spinner>("&Spinner");
        sp->range(1, 99);
        sp->value(16);
        auto *vi = f.field<Fl_Value_Input>("&Value input");
        vi->range(0, 100);
        vi->value(12.5);
        auto *out = f.field<Fl_Output>("Output (read only)");
        out->value("C:\\BORLANDC\\BIN");
        bottom = std::max(bottom, f.y());
    }

    // Column 3: valuators, lists in tabs, dialogs.
    {
        FLTKRetro::Form f(c3, oy, col_w);
        auto *sl = f.field<Fl_Slider>("Slider", m::field_h() - 6);
        sl->type(FL_HOR_SLIDER);
        sl->value(0.35);
        sl->slider_size(0.08);
        auto *vs = f.field<Fl_Value_Slider>("Value slider", m::field_h() - 2);
        vs->type(FL_HOR_SLIDER);
        vs->bounds(0, 100);
        vs->step(1);
        vs->value(64);
        f.heading("Scrollbar");   // its label color draws the arrows: no label
        auto *sb = new Fl_Scrollbar(c3, f.y(), col_w, m::scrollbar());
        f.skip(m::scrollbar() + m::gap());
        sb->type(FL_HORIZONTAL);
        sb->value(30, 20, 0, 100);
        f.heading("Progress");    // its label is the text inside the bar
        auto *pr = new Fl_Progress(c3, f.y(), col_w, m::field_h() - 4, "62%");
        f.skip(m::field_h() - 4 + 2 * m::gap());
        pr->minimum(0);
        pr->maximum(100);
        pr->value(62);

        const int tabs_h = 9 * m::row_h() + 10;
        auto *tabs = new FLTKRetro::Tabs(c3, f.y(), col_w, tabs_h);
        const int th = FLTKRetro::Tabs::bar_h(), px = c3, py = f.y() + th, pw = col_w, ph = tabs_h - th;
        auto *p1 = new Fl_Group(px, py, pw, ph, "&Lists");
        p1->box(FL_FLAT_BOX);
        auto *hb = new Fl_Hold_Browser(px + m::gap(), py + m::gap(), pw - 2 * m::gap(), ph - 2 * m::gap());
        for (const char *s : {"MAIN.CXX", "THEME.CXX", "PANE.CXX", "DESKTOP.CXX", "SPLIT.CXX", "DIALOG.CXX",
                              "EDITOR.CXX", "LOGVIEW.CXX", "APP.CXX"}) {
            hb->add(s);
        }
        hb->value(2);
        p1->end();
        auto *p2 = new Fl_Group(px, py, pw, ph, "&Multi");
        p2->box(FL_FLAT_BOX);
        auto *mb = new Fl_Multi_Browser(px + m::gap(), py + m::gap(), pw - 2 * m::gap(), ph - 2 * m::gap());
        for (const char *s : {"Black", "Blue", "Green", "Cyan", "Red", "Magenta", "Brown", "LightGray"}) {
            mb->add(s);
        }
        mb->select(2);
        mb->select(4);
        p2->end();
        auto *p3 = new Fl_Group(px, py, pw, ph, "T&ree");
        p3->box(FL_FLAT_BOX);
        auto *tree = new Fl_Tree(px + m::gap(), py + m::gap(), pw - 2 * m::gap(), ph - 2 * m::gap());
        tree->showroot(0);
        for (const char *s : {
            "src/fltkr_palette.cxx",
            "src/fltkr_theme.cxx",
            "include/FLTKRetro/fltkr_theme.H",
            "demo/main.cxx"
        }) { tree->add(s); }

        p3->end();
        tabs->end();
        tabs->value(p1);
        f.skip(tabs_h + 2 * m::gap());

        f.heading("Dialogs");
        const int bw = (col_w - m::gap()) / 2;
        FLTKRetro::button(c3, f.y(), "&Message...", show_message, nullptr, bw);
        FLTKRetro::button(c3 + bw + m::gap(), f.y(), "&Ask...", show_ask, nullptr, bw);
        f.skip(m::button_h() + m::gap());
        FLTKRetro::button(c3, f.y(), "&Input...", show_input, nullptr, bw);
        FLTKRetro::button(c3 + bw + m::gap(), f.y(), "&Open...", show_open, nullptr, bw);
        f.skip(m::button_h() + m::gap());
        bottom = std::max(bottom, f.y());
    }

    // The palette across the bottom.
    const int strip_w = 3 * col_w + 2 * col_gap;
    FLTKRetro::label(ox, bottom + m::gap(), strip_w, "Palette (FLTKRetro::Color)");
    auto *strip = new PaletteStrip(ox, bottom + m::gap() + m::label_h(), strip_w, PaletteStrip::ROWS * m::row_h() + 1);

    // An empty box at the far corner gives the page its scroll size.
    auto *end_box = new Fl_Box(x + page_w() - 1, strip->y() + strip->h() + m::margin() - 1, 1, 1);
    end_box->box(FL_NO_BOX);
    end();
}
