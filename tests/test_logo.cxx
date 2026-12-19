// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// make_logo() draws its text in stroke glyphs, on one line or several.
// The logo is drawn with FLTK's own drawing into an offscreen surface, so
// the checks do not depend on OpenGL.

#include "retro_test.h"

#include <FLTKRetro/fltkr_art.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Image_Surface.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/Fl_Widget.H>

#include <memory>
#include <vector>

namespace {

constexpr int W = 560, H = 200;

struct Picture {
    std::vector<unsigned char> px;
    int d = 3;
};

// The logo drawn offscreen into a shown window.
Picture render(const char *word)
{
    Fl_Double_Window win(W, H);
    Fl_Widget *logo = FLTKRetro::make_logo(0, 0, W, H, word, false);
    win.end();
    retro_test::show_and_pump(win);
    Fl_Image_Surface surface(W, H);
    surface.draw(logo);
    const std::unique_ptr<Fl_RGB_Image> img(surface.image());
    Picture p;
    p.d = img->d();
    const auto *data = reinterpret_cast<const unsigned char *>(img->data()[0]);
    p.px.assign(data, data + W * H * p.d);
    win.hide();
    return p;
}

bool lit(const Picture &p, const int x, const int y)
{
    const size_t i = (static_cast<size_t>(y) * W + x) * p.d;
    // The front face is yellow and the back face cyan; stars are white or gray.
    const int r = p.px[i], g = p.px[i + 1], b = p.px[i + 2];
    const bool yellow = r > 120 && g > 120 && b < 90;
    const bool cyan = g > 120 && b > 120 && r < 90;
    return yellow || cyan;
}

// Horizontal bands of rows with lit pixels in the middle half of the width.
// Scan lines blank every third row, so lit rows up to 3 apart are one band.
int band_count(const Picture &p)
{
    int bands = 0;
    int gap = 100;
    for (int y = 0; y < H; ++y) {
        bool row = false;
        for (int x = W / 4; x < 3 * W / 4 && !row; ++x) {
            row = lit(p, x, y);
        }
        if (row) {
            if (gap > 3) {
                ++bands;
            }
            gap = 0;
        }
        else {
            ++gap;
        }
    }
    return bands;
}

// Lit pixels in the rows [y0, y1).
int lit_rows(const Picture &p, const int y0, const int y1)
{
    int n = 0;
    for (int y = y0; y < y1; ++y) {
        for (int x = 0; x < W; ++x) {
            n += lit(p, x, y) ? 1 : 0;
        }
    }
    return n;
}

// The leftmost and rightmost lit columns; -1 when nothing is lit.
int left_edge(const Picture &p)
{
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            if (lit(p, x, y)) {
                return x;
            }
        }
    }
    return -1;
}

int right_edge(const Picture &p)
{
    for (int x = W - 1; x >= 0; --x) {
        for (int y = 0; y < H; ++y) {
            if (lit(p, x, y)) {
                return x;
            }
        }
    }
    return -1;
}

} // namespace

RETRO_TEST(logo, glyphs)
{
    FLTKRetro::set_scheme("classic");
    // Every supported glyph draws something that the missing ones do not.
    const Picture blank = render("");
    const Picture all = render("ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789 -.,:/+!?_&'()");
    CHECK(lit_rows(all, 0, H) > lit_rows(blank, 0, H) + 200);
    // Glyphs that were missing before: each one adds strokes.
    for (const char *word : {"B", "D", "S", "Q", "&", "?", "5", "8"}) {
        CHECK(lit_rows(render(word), 0, H) > lit_rows(blank, 0, H) + 20);
    }
    // Lowercase is drawn as capitals: both draw about the same strokes.
    const int lower = lit_rows(render("retro"), 0, H), upper = lit_rows(render("RETRO"), 0, H);
    CHECK(lower > 100 && std::abs(lower - upper) < upper / 4);
}

RETRO_TEST(logo, lines)
{
    FLTKRetro::set_scheme("classic");
    const Picture one = render("FLTK RETRO");
    const Picture two = render("FLTK\nRETRO");
    CHECK(band_count(one) == 1);
    CHECK(band_count(two) == 2);
    // '\r' is ignored: the same two bands.
    CHECK(band_count(render("FLTK\r\nRETRO")) == 2);

    // Each line is centered: the two-line logo is narrower and stays in the middle.
    const int l1 = left_edge(one), r1 = right_edge(one);
    const int l2 = left_edge(two), r2 = right_edge(two);
    REQUIRE(l1 >= 0 && l2 >= 0);
    CHECK(r2 - l2 < r1 - l1);
    CHECK(std::abs((l2 + r2) - W) <= 8);
    CHECK(std::abs((l1 + r1) - W) <= 8);

    // Both lines are drawn, above and below the middle.
    CHECK(lit_rows(two, 0, H / 2) > 50);
    CHECK(lit_rows(two, H / 2, H) > 50);

    // Several lines fit a short widget: nothing is drawn on the first or last rows.
    Fl_Double_Window win(300, 90);
    Fl_Widget *logo = FLTKRetro::make_logo(0, 0, 300, 90, "ONE\nTWO\nTHREE\nFOUR", false);
    win.end();
    retro_test::show_and_pump(win);
    Fl_Image_Surface surface(300, 90);
    surface.draw(logo);
    const std::unique_ptr<Fl_RGB_Image> img(surface.image());
    const auto *data = reinterpret_cast<const unsigned char *>(img->data()[0]);
    int edge = 0;
    for (int x = 0; x < 300; ++x) {
        for (const int y : {0, 1, 88, 89}) {
            const int i = (y * 300 + x) * img->d();
            const int r = data[i], g = data[i + 1], b = data[i + 2];
            const bool yellow = r > 120 && g > 120 && b < 90;
            const bool cyan = g > 120 && b > 120 && r < 90;
            edge += yellow || cyan ? 1 : 0;
        }
    }
    CHECK(edge == 0);
    win.hide();
}
