// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The text the editor starts with.
#pragma once

inline constexpr auto SAMPLE_CPP = R"(/* DEMO.CPP - a FLTK-Retro application in a few lines.
 * Build: cmake -B build -G Ninja && ninja -C build
 */
#include <FLTKRetro/FLTKRetro.H>
#include <FL/Fl_Input.H>

// One view: an editor. The desktop splits, zooms and closes it.
static retro::View make_editor(const std::string &kind)
{
    auto *e = new retro::Code_Editor(0, 0, 10, 10);
    return {e, "NONAME00.CPP", retro::Surface::Window};
}

int main(int argc, char **argv)
{
    retro::Application app({"hello", "Hello Retro", "1.0", "A tiny IDE."});
    if (int rc = app.start(argc, argv); rc >= 0)
        return rc;                        // --help, --version, bad options

    retro::Main_Window win(800, 600, "Hello Retro");
    win.desktop()->add_kind("editor", "Editor", make_editor);
    win.add_window_menu();
    win.desktop()->open("editor");
    win.status_line()->add("~Alt+X~ Exit");

    const double golden = 1.618;          // numbers, "strings", 'c'
    win.show();
    return turbo ? 0 : app.run();
}
)";
