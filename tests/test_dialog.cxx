// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Dialog buttons: child (focus) order and placement. Button widths are
// measured in the application font.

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
