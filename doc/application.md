# Making an application

This is `examples/hello.cxx` (built with the demo as `build/examples/hello`):

```cpp
#include <FLTKRetro/FLTKRetro.H>

int main(int argc, char **argv)
{
    FLTKRetro::Application app({"hello", "Hello Retro", "1.0", "A retro editor."});
    if (int rc = app.start(argc, argv); rc >= 0)   // --help, --version, usage errors
        return rc;

    const FLTKRetro::Args &a = app.args();            // the command line, else the saved settings
    FLTKRetro::Main_Window win(a.width ? a.width : 800, a.height ? a.height : 600, "Hello Retro");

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

    if (a.layout.empty() || !win.desktop()->layout(a.layout))
        win.desktop()->layout("rows(editor, output, 0.75)");
    app.track(&win);                               // its saved place; saved again at exit
    win.show();
    return app.run();
}
```

`win.set_toolbar(bar)` puts a widget of your own (a row of buttons) between the menu
bar and the desktop, across the full width; the window owns it. Make it a
`Themed` widget that sizes itself in `apply_theme()` if its height follows the
font: `Main_Window::refresh()` restyles and then lays the window out again.
A toolbar does not have to be there: the same kind of group can live inside
any group. The demo's toolbar (`demo/demo_app.cxx`) sits at the top of the
gallery view, so only that pane gives up the height.

`status_line()->message(text)` shows a message after the hints for a few
seconds. A message has priority over the right-hand `info()` text: if it does
not fit before it, the info text is hidden until the message clears, and a
message that is still too long ends in `...`.

How the program is wired up in CMake, including `retro_install(... VENDOR ...)`,
is in the [root README](../README.md#using-from-another-project).

Dialogs are ordinary FLTK widgets on a `FLTKRetro::Dialog`, laid out with
`FLTKRetro::Form`:

```cpp
FLTKRetro::Dialog d(360, 200, "Find");
FLTKRetro::Form f(FLTKRetro::Dialog::client_x(), FLTKRetro::Dialog::client_y(), 320);
auto *text = f.field<Fl_Input>("Text to find");
auto *ci = f.row<Fl_Check_Button>("Case sensitive");
d.add_buttons({"OK", "Cancel"});                   // the first is the default (Enter)
d.end();
if (d.run() == 0) { /* OK: text->value(), ci->value() */ }
```

Ready-made: `FLTKRetro::message`, `FLTKRetro::ask`, `FLTKRetro::input`,
`FLTKRetro::choose_file`, `FLTKRetro::choose_folder`, `FLTKRetro::choose_font`.

`message()` and `ask()` wrap their text at about 44 columns. Pass `true` as
the last argument to show the text as it is (a table of keys): the lines keep
their breaks and spacing, and the dialog is as wide as the longest line.

`choose_file(title, pattern, path, true)` is a save dialog. It asks "Replace
it?" before it accepts a file that exists; the default button is "No". An
application that asks on its own passes `false` as the last argument.

## retro_demo

```
retro_demo [--scheme classic|turbo|mono|synthwave84|phosphor-night|ID] [--font NAME]
           [--font-size N] [--size WxH] [--layout SPEC] [--no-settings]
           [--reset-settings] [--reset-themes] [--help] [--version]
```

Views for `--layout`: `editor`, `gallery`, `project`, `output`. For example
`retro_demo --scheme turbo --layout "rows(editor, output, 0.7)"`. The options
are documented in [Command-line arguments](args.md).
