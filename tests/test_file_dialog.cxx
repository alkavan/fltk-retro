// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// needs_overwrite_confirm() is the save-dialog decision: ask only when this
// is a save, confirmation is on, and the path already exists. choose_folder()
// is driven from a timer; the other dialogs are checked by hand.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Application.H>
#include <FLTKRetro/FLTKRetro_Default_Button.H>
#include <FLTKRetro/FLTKRetro_Dialog.H>

#include <FL/Fl.H>
#include <FL/Fl_Hold_Browser.H>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

RETRO_TEST(file_dialog, needs_overwrite_confirm)
{
    using FLTKRetro::needs_overwrite_confirm;

    // An existing file in a save dialog, with confirmation on.
    CHECK(needs_overwrite_confirm(true, true, true));

    // A new name, or confirmation turned off, is accepted without a question.
    CHECK(!needs_overwrite_confirm(true, true, false));
    CHECK(!needs_overwrite_confirm(true, false, true));
    CHECK(!needs_overwrite_confirm(true, false, false));

    // An open dialog never asks, whether the path exists or not.
    CHECK(!needs_overwrite_confirm(false, true, true));
    CHECK(!needs_overwrite_confirm(false, true, false));
    CHECK(!needs_overwrite_confirm(false, false, true));
    CHECK(!needs_overwrite_confirm(false, false, false));
}

namespace {

// Find a child widget of a type, depth first.
template <class T> T *find_child(Fl_Group *g)
{
    for (int i = 0; i < g->children(); ++i) {
        if (auto *t = dynamic_cast<T *>(g->child(i))) {
            return t;
        }
        if (auto *sub = g->child(i)->as_group()) {
            if (T *t = find_child<T>(sub)) {
                return t;
            }
        }
    }
    return nullptr;
}

struct Folder_Run {
    std::vector<std::string> listed;
    bool pressed = false;
};

// While choose_folder() runs: read the list, click "a/", then press Select.
void drive_folder_dialog(void *data)
{
    auto *run = static_cast<Folder_Run *>(data);
    Fl_Window *w = Fl::modal();
    if (!w) {
        Fl::repeat_timeout(0.05, drive_folder_dialog, data);
        return;
    }
    auto *files = find_child<Fl_Hold_Browser>(w);
    auto *select = find_child<FLTKRetro::Default_Button>(w);
    if (!files || !select) {
        dynamic_cast<FLTKRetro::Dialog *>(w)->done(-1);
        return;
    }
    for (int i = 1; i <= files->size(); ++i) {
        run->listed.push_back(files->text(i));
        if (std::string(files->text(i)) == "a/") {
            files->value(i);
            files->do_callback();
        }
    }
    run->pressed = true;
    select->do_callback();
}

} // namespace

RETRO_TEST(file_dialog, choose_folder)
{
    namespace fs = std::filesystem;
    const std::string config = retro_test::make_temp_dir("FLTKRetro-folder-config");
    const std::string root = retro_test::make_temp_dir("FLTKRetro-folder");
    setenv("XDG_CONFIG_HOME", config.c_str(), 1);
    fs::create_directory(fs::path(root) / "a");
    fs::create_directory(fs::path(root) / "b");
    std::ofstream(fs::path(root) / "file.txt") << "x";
    {
        FLTKRetro::Application app({"tool", "Tool", "1.0", "test"});
        char name[] = "tool";
        char *argv[] = {name, nullptr};
        REQUIRE_EQ(app.start(1, argv), -1);

        Folder_Run run;
        std::string path = root;
        Fl::add_timeout(0.05, drive_folder_dialog, &run);
        CHECK(FLTKRetro::choose_folder("Choose a Folder", path));
        CHECK(run.pressed);
        // Folders only, and the clicked one is chosen.
        CHECK(std::find(run.listed.begin(), run.listed.end(), "a/") != run.listed.end());
        CHECK(std::find(run.listed.begin(), run.listed.end(), "b/") != run.listed.end());
        CHECK(std::find(run.listed.begin(), run.listed.end(), "file.txt") == run.listed.end());
        CHECK(fs::equivalent(path, fs::path(root) / "a"));
    }
    fs::remove_all(root);
    fs::remove_all(config);
}
