// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// hello: the smallest FLTKRetro application (the README's example): an
// editor over a message pane, a File and a Window menu, a status line.

#include <FLTKRetro/FLTKRetro.H>

int main(const int argc, char **argv)
{
    FLTKRetro::Application app({
        .name = "hello",
        .title = "Hello FLTKRetro",
        .version = "1.0",
        .about = "A FLTKRetro editor."
    });
    if (const int rc = app.start(argc, argv); rc >= 0) {   // --help, --version, usage errors
        return rc;
    }

    const FLTKRetro::Args &a = app.args();            // the command line, else the saved settings
    FLTKRetro::Main_Window win(a.width ? a.width : 800, a.height ? a.height : 600, "Hello FLTKRetro");

    // Views the desktop can open, by kind.
    win.desktop()->add_kind("editor", "Editor", [](const std::string &) {
        return FLTKRetro::View{new FLTKRetro::Code_Editor(0, 0, 10, 10), "NONAME00.CPP", FLTKRetro::Surface::Window};
    });
    win.desktop()->add_kind("output", "Output", [](const std::string &) {
        return FLTKRetro::View{new FLTKRetro::Log_View(0, 0, 10, 10), "Message", FLTKRetro::Surface::Window};
    });

    // Menus: plain Fl_Menu_Bar items; "&" marks the hotkey letter.
    auto *mb = win.menu_bar();
    mb->add("&File/E&xit", FL_ALT + 'x', [](Fl_Widget *w, void *) { w->window()->hide(); });
    win.add_window_menu();                         // the Window menu: split, zoom, next, close...

    // The status line: hints with ~hotkeys~ that can be clicked.
    win.status_line()->add("~F10~ Menu", 0, [&win]() { win.menu_bar()->open(); });
    win.add_window_hints();                        // window keys from Window_Keys
    win.status_line()->add("~Alt+X~ Exit", 0, [&win]() { win.hide(); });

    if (a.layout.empty() || !win.desktop()->layout(a.layout)) {
        win.desktop()->layout("rows(editor, output, 0.75)");
    }
    app.track(&win);                               // its saved place; saved again at exit
    win.show();
    return app.run();
}
