# FLTK Retro

A small C++20 framework for building Borland C++ 2.0 / Turbo Vision style
applications with [FLTK 1.4](https://www.fltk.org/): the 16-color text-mode
palette, color schemes, themed FLTK widgets, and an IDE-like desktop of panes
that can be split, dragged, zoomed and closed at runtime.

`retro_demo` is an IDE built with it: a project tree, a C++ editor with
syntax highlighting, a widget gallery, a message log, dialogs, six color
schemes and the IBM VGA fonts.

The framework uses only FLTK. It does not draw text-mode characters: everything
is real FLTK widgets, drawn with box types and label types that look like the
text-mode originals.

## Features

- A 16-color palette, color roles, six built-in schemes, theme files, and a
  theme editor ([Themes](doc/themes.md))
- IBM VGA fonts on a character-cell metrics grid ([Fonts](doc/fonts.md))
- Themed standard FLTK widgets, dialogs, and forms ([Widgets](doc/widgets.md))
- A desktop of split, zoomable panes ([Desktop](doc/desktop.md))
- Saved settings, an application data store, and a standard command line
  ([Settings](doc/settings-and-data.md), [Arguments](doc/args.md))

## Requirements

CMake 3.16+, Ninja, and a C++20 compiler. On Linux, the X11 development
packages FLTK needs (and the OpenGL ones for OpenGL rendering support).
OpenGL rendering support is enabled when OpenGL (and GLU) is found on the
system and disabled otherwise; `-DRETRO_WITH_GL=ON` or `OFF` overrides that
(see [Building](doc/building.md)). Dependencies are source trees in `deps/`
(git-ignored) and are built statically with the project.

Platforms: tested on Linux with X11. The Windows and macOS code paths exist
but are untested.

## Themes

<table>
  <tr>
    <td align="center" width="33%"><img src="doc/theme-borland-classic.png" width="100%" alt="Borland Classic"><br>Borland Classic</td>
    <td align="center" width="33%"><img src="doc/theme-turbo-pascal.png" width="100%" alt="Turbo Pascal"><br>Turbo Pascal</td>
    <td align="center" width="33%"><img src="doc/theme-monochrome.png" width="100%" alt="Monochrome"><br>Monochrome</td>
  </tr>
  <tr>
    <td align="center" width="33%"><img src="doc/theme-synthwave-84.png" width="100%" alt="Synthwave '84"><br>Synthwave '84</td>
    <td align="center" width="33%"><img src="doc/theme-phosphor-night.png" width="100%" alt="Phosphor Night"><br>Phosphor Night</td>
    <td align="center" width="33%"><img src="doc/theme-pink-kitty.png" width="100%" alt="Pink Kitty"><br>Pink Kitty</td>
  </tr>
</table>

## Quick start

```sh
git clone --branch release-1.4.5 --depth 1 https://github.com/fltk/fltk.git deps/fltk

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja -C build
ctest --test-dir build
./build/demo/retro_demo
```

CMake options, install, and using a system FLTK are in
[Building](doc/building.md). Running the tests is in
[Testing](doc/testing.md). The change history is the git history: the
commits and tags on GitHub.

## Using from another project

**Installed package** (after `cmake --install ... --prefix <prefix>`; see
[Installing](doc/building.md#installing) for which prefix to use):

```cmake
find_package(FLTKRetro 1.1 REQUIRED)
add_executable(myapp ...)
target_link_libraries(myapp PRIVATE FLTKRetro::FLTKRetro)
retro_install(myapp VENDOR Acme)   # bin/myapp and share/Acme/fonts
```

Set `CMAKE_PREFIX_PATH` to the prefix if it is not a default path.
`FLTKRetro::FLTKRetro` links `fltk::fltk`. When this project is built with the
bundled `deps/fltk` (the default), that FLTK is installed into the same prefix
and `find_package(FLTKRetro)` finds it there. When it is built with
`-DRETRO_SYSTEM_FLTK=ON`, the consumer needs the same installed FLTK 1.4
CONFIG package on the search path.

**Source tree** with `add_subdirectory`:

```cmake
set(FLTK_RETRO_ROOT /path/to/fltk-retro)
add_subdirectory(${FLTK_RETRO_ROOT} ${CMAKE_BINARY_DIR}/fltk-retro)
add_executable(myapp ...)
target_link_libraries(myapp PRIVATE FLTKRetro::FLTKRetro)
retro_install(myapp VENDOR Acme)
```

When FLTK Retro is not the top-level project, `RETRO_BUILD_DEMO`,
`RETRO_BUILD_TESTS`, `RETRO_INSTALL_DEMO`, and `RETRO_INSTALL` default to
OFF, so installing your project installs only your program and its fonts.
You can still turn any of them on explicitly. The library itself always
builds.

A walk-through of a small program is in
[Making an application](doc/application.md).

## Modules and naming

File names follow FLTK's split between class headers and function headers,
adapted to this project. FLTK uses `FL/Fl_Widget.H` for the class `Fl_Widget`
and lowercase `FL/fl_draw.H` for a set of functions. All of our types and
functions live in `namespace FLTKRetro` (nothing is added to the global
namespace with an `Fl_` / `fl_` / `FL_` prefix). The two header groups are
told apart by prefix, so they sort as two runs in `include/FLTKRetro/`:

- A class header is `FLTKRetro/FLTKRetro_<Class>.H` and declares
  `FLTKRetro::<Class>`. Class names join words with an underscore, as FLTK's
  do: `FLTKRetro::Main_Window` is in `FLTKRetro/FLTKRetro_Main_Window.H`, as
  `Fl_Double_Window` is in `FL/Fl_Double_Window.H`.
- A function module (free functions, enums, constants, and small data
  structs) is `FLTKRetro/fltkr_<topic>.H`.

`FLTKRetro/FLTKRetro.H` is the umbrella header; it includes every public
header. So `FLTKRetro::Pane` is always `<FLTKRetro/FLTKRetro_Pane.H>`, and
`FLTKRetro::set_font` is in `<FLTKRetro/fltkr_fonts.H>`.

### Class headers

| Header | What |
|---|---|
| `FLTKRetro/FLTKRetro_Rect.H` | `Rect` and `Size`, plain rectangles in pixels (header-only) |
| `FLTKRetro/FLTKRetro_Split_Tree.H` | `Split_Tree`, the split layout as data (no FLTK) |
| `FLTKRetro/FLTKRetro_Pane.H` | `Pane`, a framed view on the desktop |
| `FLTKRetro/FLTKRetro_Desktop.H` | `Desktop`, the panes in their splits |
| `FLTKRetro/FLTKRetro_Menu_Bar.H` | `Menu_Bar` (F10, hotkeys, check marks) and `menu_escape()` |
| `FLTKRetro/FLTKRetro_Status_Line.H` | `Status_Line`, the clickable key hints |
| `FLTKRetro/FLTKRetro_Main_Window.H` | `Main_Window`: menu bar, desktop, and status line; `Window_Keys`, `add_window_hints()`, `keys_help()` |
| `FLTKRetro/FLTKRetro_Form.H` | `Form`, top-to-bottom dialog layout, and `button()`, `label()`, `text_width()`, `ellipsize()` |
| `FLTKRetro/FLTKRetro_Default_Button.H` | `Default_Button` (Enter presses it; no return arrow; header-only) |
| `FLTKRetro/FLTKRetro_Tabs.H` | `Tabs`, text-mode tabs |
| `FLTKRetro/FLTKRetro_Dialog.H` | `Dialog` and the standard dialogs (`message`, `ask`, `choose_font`, ...) |
| `FLTKRetro/FLTKRetro_Code_Editor.H` | `Code_Editor` (C/C++ highlighting) and its shared `Document` |
| `FLTKRetro/FLTKRetro_Log_View.H` | `Log_View`, the message log |
| `FLTKRetro/FLTKRetro_List_View.H` | `List_View`, a themed list with optional dimmed items |
| `FLTKRetro/FLTKRetro_Memo_View.H` | `Memo_View`, a plain-text editor that owns its buffer |
| `FLTKRetro/FLTKRetro_Settings.H` | `Settings`, kept between runs, and the application data store |
| `FLTKRetro/FLTKRetro_Application.H` | `Application` and the high-level `Args` (built-in command line, settings) |

### Function modules

| Header | What |
|---|---|
| `FLTKRetro/fltkr_palette.H` | The 16-color CGA / Borland palette |
| `FLTKRetro/fltkr_theme.H` | Roles, schemes, box and label types, `style()`, `form_hotkeys()` |
| `FLTKRetro/fltkr_theme_file.H` | Theme files: parse, write, and the themes folder |
| `FLTKRetro/fltkr_theme_editor.H` | `edit_themes()`, the theme editor dialog |
| `FLTKRetro/fltkr_fonts.H` | Interface fonts: faces, `set_font()`, `add_font()`, `load_font()`, search path, loading |
| `FLTKRetro/fltkr_metrics.H` | The character-cell grid: bar and field heights, frames, minimum pane size |
| `FLTKRetro/fltkr_art.H` | The About box logo (OpenGL or software) |
| `FLTKRetro/fltkr_args.H` | Low-level command-line parser (`ProgramCmd`, `FLTKR_*` enumerators) |
| `FLTKRetro/fltkr_version.H` | Version macros (`FLTKRETRO_VERSION_*`) and `version()`; generated by CMake |

## Documentation

- [Documentation index](doc/index.md)
- [Building](doc/building.md)
- [Testing](doc/testing.md)
- [Themes and the palette](doc/themes.md)
- [Fonts and the character grid](doc/fonts.md)
- [Themed widgets](doc/widgets.md)
- [The desktop](doc/desktop.md)
- [Command-line arguments](doc/args.md)
- [Settings and application data](doc/settings-and-data.md)
- [Making an application](doc/application.md)

### Generating API docs

Public headers document the API with Javadoc-style Doxygen comments:
`/** ... */` for one-line and multi-line blocks. Trailing member notes use
`///<`. Ordinary remarks stay as `//` comments.

From the source root, with [Doxygen](https://www.doxygen.nl/) installed:

```sh
doxygen doc/Doxyfile
```

HTML is written to `doc/html/` (`doc/html/index.html`) and XML to `doc/xml/`
(`doc/xml/index.xml`). Neither directory is in the repository. If Doxygen was
found at configure time, the same command is the optional CMake target, which
also shows the version number:

```sh
cmake --build build --target doc
```

`fltkr_version.H` is generated by CMake; Doxygen reads its template,
`include/FLTKRetro/fltkr_version.H.in`.

## License

BSD-2-Clause. Copyright (c) 2026 Igal Alkon. See [LICENSE](LICENSE).

The fonts in `fonts/` are not ours: they are (c) 2016-2020 VileR, under
CC BY-SA 4.0; see `fonts/README.md`.

The colors of the `synthwave84` scheme are inspired by SynthWave '84 by Robb
Owen (MIT License, (c) 2019 Robb Owen;
[robb0wen/synthwave-vscode](https://github.com/robb0wen/synthwave-vscode)).
