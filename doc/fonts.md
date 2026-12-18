# Fonts and the character grid

The interface is drawn in one fixed-width font, on a grid of character cells: every height and width (menu bar, rows, fields, buttons, shadows, frames, the minimum pane size) is derived from the cell by `FLTKRetro::metrics::make_grid()` and read through `FLTKRetro::metrics::row_h()`, `cell_w()`, ... So a bigger or smaller font scales the whole interface.

The fonts are the IBM VGA ROM fonts from VileR's [Ultimate Oldschool PC Font Pack](https://int10h.org/oldschool-pc-fonts/), in `fonts/` (see `fonts/README.md`):

| id | face | cell | sizes |
|---|---|---|---|
| `vga8x16` | IBM VGA 8x16 (the default) | 8 x 16 | 16, 32, 48, 64 |
| `vga9x16` | IBM VGA 9x16 | 9 x 16 | 16, 32, 48, 64 |
| `vga8x14` | IBM VGA 8x14 | 8 x 14 | 16, 32, 48, 64 |
| `vga9x14` | IBM VGA 9x14 | 9 x 14 | 16, 32, 48, 64 |
| `vga9x8` | IBM VGA 9x8 | 9 x 8 | 8, 16, 24 ... 64 |
| `courier` | FLTK's Courier (no file) | | any, 6..64 |

The size is FLTK's font size in pixels; the default is the face's own size (16 for 8x16), where every glyph is pixel exact. The IBM faces take only whole multiples of it, so a font pixel is always a square of screen pixels and never blurred: `set_font()` refuses other sizes, `--font-size` reports them as a usage error with the allowed sizes, and the font dialog's size spinner steps through the allowed sizes only (`font_size_ok()`, `font_sizes()`). Courier takes any size. Frame lines stay 1 px at every size.

```cpp
FLTKRetro::set_font("vga9x16", 16);   // or font_faces(), font_face(), font_size()
win.refresh();                        // bars, panes and views on the new grid
```

A widget can use any face in `font_faces()` without changing the interface font. `load_font(id)` is that face's `Fl_Font` (the file is loaded if needed); `find_font(id)->size` is its pixel-exact size, which `font_size_ok()` also accepts:

```cpp
const FLTKRetro::Font_Face *face = FLTKRetro::find_font("vga9x8");
if (face) {
    label->labelfont(FLTKRetro::load_font(face->id));
    label->labelsize(face->size);   // 8
}
```

`Application::start()` handles `--font NAME` and `--font-size N`, and `FLTKRetro::choose_font()` is a modal font dialog with a sample (Options > Font in the demo). After a font change `Main_Window::refresh()` makes every view again on the new grid; a view keeps its contents through `Themed::take_over()` (the message log keeps its lines, an editor its cursor and scroll position). The fonts are loaded at runtime with FLTK's own means: fontconfig's application fonts on X11 and Wayland (`FcConfigAppFontAddFile`), private font resources on Windows, and CoreText registration for the process on macOS (`CTFontManagerRegisterFontsForURL`).

`font_dirs()` searches, in order:

1. `$RETRO_FONT_DIR`, if set
2. `fonts/` next to the program
3. `../share/<vendor>/fonts` relative to the program, using `App_Info::vendor` of the `Application` (omitted if none)
4. The source tree's `fonts/`, so a program run from a build tree works without being installed

An application installs itself and those fonts with one call, `retro_install` (`bin/<app>` and `share/<vendor>/fonts`). See [Using from another project](../README.md#using-from-another-project).


## Your own faces

An application adds a TrueType face with `add_font()`. The file is looked up in the same directories as the bundled ones (`font_dirs()`), so ship it next to the program (`fonts/`), in `share/<vendor>/fonts`, or point `$RETRO_FONT_DIR` at its folder.

```cpp
FLTKRetro::Application app({.name = "myapp", .title = "My App", .version = "1.0", .vendor = "Acme"});
std::string error;
if (!FLTKRetro::add_font({.id = "anonymous-pro", .name = "Anonymous Pro",
                          .family = "Anonymous Pro", .file = "anonymous-pro.regular.ttf", .size = 14},
                         &error)) {
    std::fprintf(stderr, "myapp: %s\n", error.c_str());   // the face is simply not available
}
if (const int rc = app.start(argc, argv); rc >= 0) {
    return rc;
}
```

Call it after constructing the `Application` and before `start()`, so `--font`, the saved settings and the font dialogs can name the face. The `family` is the family name inside the file, as `fc-scan` prints it. A registered face takes every size from 6 to 64, unlike the bundled VGA bitmap faces (set `sharp_only` for a bitmap font that must stay on whole multiples of `size`). It appears in `font_faces()` and in the font dialog. `add_font()` returns false, with the reason in `error`, for a duplicate or malformed id, a missing or unloadable file, or a size out of range; nothing is registered then.

A face that is not meant as the interface font (an editor's or a document's font) is added with `add_font_file(file, family)` instead: it is registered for the process but stays out of `font_faces()` and the font dialog. A relative `file` is looked up in `font_dirs()`, which `add_font_dir()` can extend (for example with the application's source tree); an absolute one is used as it is.
With `fontconfig`, `family` renames the file's family for the process, so FLTK opens exactly that file even when a font of the same name is installed. Windows and macOS cannot rename a font: there `family` is ignored and the file's own family name applies. Give it an FLTK number with `Fl::set_font(n, " Family")` (style letter, then the family: `' '`, `'B'`, `'I'` or `'P'`); on macOS use the family name itself, without the style letter.

The framework bundles only the IBM VGA fonts. A font an application adds keeps its own license, which the application ships with it.

## Platform notes

- **Linux / X11 and Wayland:** the bundled fonts are loaded through `fontconfig`, so FLTK must be built with Xft (the default); the build links `fontconfig`.
- **Windows:** the bundled fonts are loaded as private font resources.
- **macOS:** the bundled fonts are registered for the process with CoreText; the build links the `CoreText` and `CoreFoundation` frameworks. CoreText cannot rename a font, so `add_font_file()` ignores `family` there. FLTK on macOS takes font names without the style letter, so pass the family name itself to `Fl::set_font()`.
