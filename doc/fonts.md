# Fonts and the character grid

The interface is drawn in one fixed-width font, on a grid of character cells:
every height and width (menu bar, rows, fields, buttons, shadows, frames, the
minimum pane size) is derived from the cell by `FLTKRetro::metrics::make_grid()`
and read through `FLTKRetro::metrics::row_h()`, `cell_w()`, ... So a bigger or
smaller font scales the whole interface.

The fonts are the IBM VGA ROM fonts from VileR's
[Ultimate Oldschool PC Font Pack](https://int10h.org/oldschool-pc-fonts/), in
`fonts/` (see `fonts/README.md`) (CC BY-SA 4.0):

| id | face | cell | sizes |
|---|---|---|---|
| `vga8x16` | IBM VGA 8x16 (the default) | 8 x 16 | 16, 32, 48, 64 |
| `vga9x16` | IBM VGA 9x16 | 9 x 16 | 16, 32, 48, 64 |
| `vga8x14` | IBM VGA 8x14 | 8 x 14 | 16, 32, 48, 64 |
| `vga9x14` | IBM VGA 9x14 | 9 x 14 | 16, 32, 48, 64 |
| `vga9x8` | IBM VGA 9x8 | 9 x 8 | 8, 16, 24 ... 64 |
| `courier` | FLTK's Courier (no file) | | any, 6..64 |

The size is FLTK's font size in pixels; the default is the face's own size
(16 for 8x16), where every glyph is pixel exact. The IBM faces take only
whole multiples of it, so a font pixel is always a square of screen pixels and
never blurred: `set_font()` refuses other sizes, `--font-size` reports them as
a usage error with the allowed sizes, and the font dialog's size spinner steps
through the allowed sizes only (`font_size_ok()`, `font_sizes()`). Courier
takes any size. Frame lines stay 1 px at every size.

```cpp
FLTKRetro::set_font("vga9x16", 16);   // or font_faces(), font_face(), font_size()
win.refresh();                    // bars, panes and views on the new grid
```

`Application::start()` handles `--font NAME` and `--font-size N`, and
`FLTKRetro::choose_font()` is a modal font dialog with a sample (Options > Font in
the demo). After a font change `Main_Window::refresh()` makes every view again
on the new grid; a view keeps its contents through `Themed::take_over()` (the
message log keeps its lines, an editor its cursor and scroll position). The fonts are loaded at runtime with FLTK's own means: fontconfig's
application fonts on X11 (`FcConfigAppFontAddFile`), private font resources on
Windows. `font_dirs()` searches, in order:

1. `$RETRO_FONT_DIR`, if set
2. `fonts/` next to the program
3. `../share/<vendor>/fonts` relative to the program, using
   `App_Info::vendor` of the `Application` (omitted if none)
4. The source tree's `fonts/`, so a program run from a build tree works
   without being installed

An application installs itself and those fonts with one call, `retro_install`
(`bin/<app>` and `share/<vendor>/fonts`). See
[Using from another project](../README.md#using-from-another-project).

## Platform notes

- **Linux / X11:** the bundled fonts are loaded through fontconfig, so FLTK must
  be built with Xft (the default); the build links fontconfig.
- **Windows:** the bundled fonts are loaded as private font resources.
- **macOS:** not supported for now. The bundled fonts are not loaded there; the
  interface falls back to FLTK's Courier.
