// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// message() wraps its text at about 44 columns; with preformatted = true it
// keeps the lines and the dialog is as wide as the longest one.
// message_layout() is that sizing, without a dialog. shown_cancel shows
// message() and ask() and closes them from a timer.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Application.H>
#include <FLTKRetro/FLTKRetro_Dialog.H>
#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/fltkr_metrics.H>

#include <FL/fl_draw.H>

#include <cstdlib>
#include <filesystem>
#include <string>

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
        const auto wrapped = FLTKRetro::message_layout(words);
        CHECK_EQ(wrapped.width, 44 * m::cell_w() + margins);
        CHECK(wrapped.wrap);
        fl_font(FLTKRetro::font(), FLTKRetro::font_size());
        CHECK_EQ(wrapped.text_height, 2 * fl_height());

        // Preformatted: as wide as the longest line, one row per line.
        const auto pre = FLTKRetro::message_layout(table, {"&OK"}, true);
        CHECK(pre.width >= 80 * m::cell_w() + margins);
        CHECK(pre.width <= 81 * m::cell_w() + margins);   // the text box's own inset
        CHECK(!pre.wrap);
        CHECK_EQ(pre.text_height, 3 * fl_height());

        // A short preformatted text is still wide enough for the buttons.
        const auto small = FLTKRetro::message_layout("a\nb", {"&OK"}, true);
        CHECK(small.width >= 10 * m::cell_w() + margins);
        CHECK_EQ(small.text_height, 2 * fl_height());
    }
    std::filesystem::remove_all(dir);
}

RETRO_TEST(message, shown_cancel)
{
    // message() and ask() are modal; a timer closes them, as Esc would.
    const std::string dir = retro_test::make_temp_dir("FLTKRetro-message-shown");
    setenv("XDG_CONFIG_HOME", dir.c_str(), 1);
    {
        FLTKRetro::Application app({.name = "tool", .title = "Tool", .version = "1.0", .about = "test"});
        char name[] = "tool";
        char *argv[] = {name, nullptr};
        REQUIRE_EQ(app.start(1, argv), -1);

        retro_test::cancel_modal_soon();
        FLTKRetro::message("Message", "Shown and closed by the test.");
        CHECK(Fl::modal() == nullptr);

        retro_test::cancel_modal_soon();
        CHECK_EQ(FLTKRetro::ask("Ask", "Continue?"), -1);
        CHECK(Fl::modal() == nullptr);
    }
    std::filesystem::remove_all(dir);
}
