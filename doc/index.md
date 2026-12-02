# FLTK Retro documentation

The [root README](../README.md) is the short overview: what the framework is,
how to build it, how to use it from CMake, and the list of public modules.
The pages here cover the rest.

| Page | What |
|---|---|
| [Building](building.md) | Requirements, CMake options, install, and a system FLTK |
| [Testing](testing.md) | `ctest` and the `retro_tests` binary |
| [Themes and the palette](themes.md) | Colors, roles, schemes, theme files, and the theme editor |
| [Fonts and the character grid](fonts.md) | Interface fonts, the metrics grid, and platform notes |
| [Themed widgets](widgets.md) | `style()`, forms, menus, and shortcut policy |
| [The desktop](desktop.md) | Panes, splits, zoom, and layout text |
| [Command-line arguments](args.md) | Built-in options and the low-level `FLTKR_*` parser |
| [Settings and application data](settings-and-data.md) | Saved settings, paths, and the data store |
| [Making an application](application.md) | A small program, dialogs, and `retro_demo` |

API documentation (HTML and XML) is generated with Doxygen; see
[Generating API docs](../README.md#generating-api-docs) in the root README.
Public headers use `/** ... */` (and `///<` for trailing member notes).
