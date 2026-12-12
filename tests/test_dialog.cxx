// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Dialog buttons: child (focus) order and placement. Button widths are
// measured in the application font. shown_run shows a modal dialog and
// closes it from a timer.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Application.H>
#include <FLTKRetro/FLTKRetro_Dialog.H>

#include <FL/Fl_Button.H>

#include <cstdlib>
#include <filesystem>
#include <string>

RETRO_TEST(dialog, buttons)
{
    const std::string config = retro_test::make_temp_dir("FLTKRetro-dialog");
    setenv("XDG_CONFIG_HOME", config.c_str(), 1);
    {
        FLTKRetro::Application app({"tool", "Tool", "1.0", "test"});
        char name[] = "tool";
        char *argv[] = {name, nullptr};
        REQUIRE_EQ(app.start(1, argv), -1);   // loads the fonts
        FLTKRetro::Dialog d(600, 200, "Test");
        Fl_Button *first = d.add_buttons({"&Yes", "&No", "Cancel"});
        d.end();
        REQUIRE(first != nullptr);
        REQUIRE_EQ(d.children(), 3);

        // Children run left to right in label order: Tab follows the row, and
        // the default button is the first to get the focus.
        CHECK(d.child(0) == first);
        CHECK_EQ(std::string(d.child(1)->label()), std::string("&No"));
        CHECK_EQ(std::string(d.child(2)->label()), std::string("Cancel"));
        CHECK(d.child(0)->x() < d.child(1)->x() && d.child(1)->x() < d.child(2)->x());
    }
    std::filesystem::remove_all(config);
}

RETRO_TEST(dialog, shown_run)
{
    // Show a modal dialog and close it from a timer, as Esc would.
    const std::string config = retro_test::make_temp_dir("FLTKRetro-dialog-shown");
    setenv("XDG_CONFIG_HOME", config.c_str(), 1);
    {
        FLTKRetro::Application app({"tool", "Tool", "1.0", "test"});
        char name[] = "tool";
        char *argv[] = {name, nullptr};
        REQUIRE_EQ(app.start(1, argv), -1);

        FLTKRetro::Dialog d(360, 160, "Shown");
        d.add_buttons({"&OK", "Cancel"});
        d.end();
        retro_test::cancel_modal_soon();
        CHECK_EQ(d.run(), -1);
        CHECK(!d.shown());
        CHECK_EQ(d.result(), -1);
    }
    std::filesystem::remove_all(config);
}
