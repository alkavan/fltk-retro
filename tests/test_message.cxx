// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// message() wraps its text at about 44 columns; with preformatted = true it
// keeps the lines and the dialog is as wide as the longest one. The test reads
// the dialog from a timer, since it runs its own event loop.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Application.H>
#include <FLTKRetro/FLTKRetro_Dialog.H>
#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/fltkr_metrics.H>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/fl_draw.H>

#include <cstdlib>
#include <filesystem>
#include <string>

namespace {
struct Seen {
    int dialog_w = 0;
    int text_h = 0;
    Fl_Align align = 0;
};

// Records the open dialog's size and its text box, then presses OK.
void look_cb(void *data)
{
    auto *seen = static_cast<Seen *>(data);
    const Fl_Window *w = Fl::modal();
    if (!w) {
        return;
    }
    seen->dialog_w = w->w();
    for (int i = 0; i < w->children(); ++i) {
        if (const auto *box = dynamic_cast<Fl_Box *>(w->child(i))) {
            seen->text_h = box->h();
            seen->align = box->align();
        }
    }
    for (int i = 0; i < w->children(); ++i) {
        if (auto *b = dynamic_cast<Fl_Button *>(w->child(i))) {
            b->do_callback();
            return;
        }
    }
}

void give_up_cb(void *)
{
    while (Fl::modal()) {
        Fl::modal()->hide();
    }
}

Seen show(const std::string &text, const bool preformatted)
{
    Seen seen;
    Fl::add_timeout(0.2, look_cb, &seen);
    Fl::add_timeout(5.0, give_up_cb);
    FLTKRetro::message("Test", text, preformatted);
    Fl::remove_timeout(look_cb, &seen);
    Fl::remove_timeout(give_up_cb);
    return seen;
}
} // namespace

RETRO_TEST(message, preformatted)
{
    const std::string dir = retro_test::make_temp_dir("FLTKRetro-message");
    setenv("XDG_CONFIG_HOME", dir.c_str(), 1);
    {
        FLTKRetro::Application app({.name = "tool", .title = "Tool", .version = "1.0", .about = "test"});
        char name[] = "tool";
        char *argv[] = {name, nullptr};
        REQUIRE_EQ(app.start(1, argv), -1);   // loads the fonts

        namespace m = FLTKRetro::metrics;
        const std::string wide(80, 'x');
        std::string words;   // 16 words of 4 letters: 79 columns, breakable
        for (int i = 0; i < 16; ++i) {
            words += i ? " word" : "word";
        }
        const std::string table = wide + "\nshort\n" + wide;
        const int margins = 2 * m::dialog_x();

        // Wrapped: the width stays at 44 columns and the long line takes two rows.
        const Seen wrapped = show(words, false);
        CHECK_EQ(wrapped.dialog_w, 44 * m::cell_w() + margins);
        CHECK(wrapped.align & FL_ALIGN_WRAP);
        fl_font(FLTKRetro::font(), FLTKRetro::font_size());
        CHECK_EQ(wrapped.text_h, 2 * fl_height());

        // Preformatted: as wide as the longest line, one row per line.
        const Seen pre = show(table, true);
        CHECK(pre.dialog_w >= 80 * m::cell_w() + margins);
        CHECK(pre.dialog_w <= 81 * m::cell_w() + margins);   // the text box's own inset
        CHECK(!(pre.align & FL_ALIGN_WRAP));
        CHECK_EQ(pre.text_h, 3 * fl_height());

        // A short preformatted text is still wide enough for the buttons.
        const Seen small = show("a\nb", true);
        CHECK(small.dialog_w >= 10 * m::cell_w() + margins);
        CHECK_EQ(small.text_h, 2 * fl_height());
    }
    std::filesystem::remove_all(dir);
}
