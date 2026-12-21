// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Dialog buttons: child (focus) order and placement. Button widths are
// measured in the application font. shown_run shows a modal dialog and
// closes it from a timer.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Application.H>
#include <FLTKRetro/FLTKRetro_Dialog.H>

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Input.H>

#include <functional>

#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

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

namespace {

using Steps = std::vector<std::function<void(FLTKRetro::Dialog *)>>;

// A modal dialog run driven from a timer: steps run one per tick.
struct Drive {
    Steps steps;
    std::size_t next = 0;
    Fl_Widget *focus_at_start = nullptr;
};

void drive_cb(void *data)
{
    auto *d = static_cast<Drive *>(data);
    auto *dlg = dynamic_cast<FLTKRetro::Dialog *>(Fl::modal());
    if (!dlg) {
        Fl::repeat_timeout(0.02, drive_cb, data);
        return;
    }
    if (d->next == 0) {
        if (!Fl::focus()) {
            dlg->take_focus();   // no window manager gives the dialog the keyboard focus
        }
        d->focus_at_start = Fl::focus();
    }
    if (d->next < d->steps.size()) {
        d->steps[d->next++](dlg);
        Fl::repeat_timeout(0.02, drive_cb, data);
        return;
    }
    if (dlg->shown()) {
        dlg->done(-1);   // no step closed it
    }
}

void key(const int k)
{
    Fl::e_keysym = k;
    Fl::e_state = 0;
    Fl::e_text = const_cast<char *>("");
    Fl::e_length = 0;
    Fl::handle(FL_KEYBOARD, Fl::modal());
}

void press_enter(FLTKRetro::Dialog *) { key(FL_Enter); }
void press_tab(FLTKRetro::Dialog *) { key(FL_Tab); }

// Run @p dlg while the steps drive it; returns the dialog result.
int drive(FLTKRetro::Dialog &dlg, Drive &d, Fl_Widget *initial = nullptr)
{
    d.next = 0;
    if (initial) {
        initial->take_focus();
    }
    Fl::add_timeout(0.02, drive_cb, &d);
    const int rc = dlg.run();
    Fl::remove_timeout(drive_cb, &d);
    return rc;
}

} // namespace

RETRO_TEST(dialog, enter_on_focused_button)
{
    // Enter presses the focused button; from a text field it presses the
    // default button (the first one).
    const std::string config = retro_test::make_temp_dir("FLTKRetro-dialog-enter");
    setenv("XDG_CONFIG_HOME", config.c_str(), 1);
    {
        FLTKRetro::Application app({"tool", "Tool", "1.0", "test"});
        char name[] = "tool";
        char *argv[] = {name, nullptr};
        REQUIRE_EQ(app.start(1, argv), -1);

        // (a) Initial focus on button 0, Enter activates button 0.
        {
            FLTKRetro::Dialog d(360, 160, "Ask");
            Fl_Button *no = d.add_buttons({"&No", "&Yes"});
            d.end();
            Drive run;
            run.steps = Steps{press_enter};
            CHECK_EQ(drive(d, run), 0);
            CHECK(run.focus_at_start == no);
        }

        // (b) Tab to button 1, Enter activates button 1.
        {
            FLTKRetro::Dialog d(360, 160, "Ask");
            d.add_buttons({"&No", "&Yes"});
            d.end();
            Fl_Widget *focused = nullptr;
            Drive run;
            run.steps = {press_tab, [&](FLTKRetro::Dialog *dlg) {
                             focused = Fl::focus();
                             CHECK(focused == dlg->child(1));
                         },
                         press_enter};
            CHECK_EQ(drive(d, run), 1);
        }

        // Keypad Enter on the focused button 1 too.
        {
            FLTKRetro::Dialog d(360, 160, "Ask");
            d.add_buttons({"&No", "&Yes"});
            d.end();
            Drive run;
            run.steps = Steps{press_tab, [](FLTKRetro::Dialog *) { key(FL_KP_Enter); }};
            CHECK_EQ(drive(d, run), 1);
        }

        // (c) Enter from a text input activates the default button.
        {
            FLTKRetro::Dialog d(360, 160, "Input");
            auto *in = new Fl_Input(20, 30, 200, 24);
            d.add_buttons({"&OK", "Cancel"});
            d.end();
            Drive run;
            run.steps = Steps{press_enter};
            CHECK_EQ(drive(d, run, in), 0);
            CHECK(run.focus_at_start == in);
        }

        // Tab from the text input to Cancel, then Enter presses Cancel.
        {
            FLTKRetro::Dialog d(360, 160, "Input");
            auto *in = new Fl_Input(20, 30, 200, 24);
            d.add_buttons({"&OK", "Cancel"});
            d.end();
            Drive run;
            run.steps = {press_tab, press_tab, [](FLTKRetro::Dialog *dlg) { CHECK(Fl::focus() == dlg->child(2)); },
                         press_enter};
            CHECK_EQ(drive(d, run, in), 1);
        }
    }
    std::filesystem::remove_all(config);
}
