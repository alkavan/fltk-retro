# Themes and the palette

## The palette

The 16 colors are the API. `FLTKRetro::Color` names them,
`FLTKRetro::install_palette()` puts them into FLTK colormap slots, and
`FLTKRetro::fl(Color)` gives the `Fl_Color` to draw with. These are the standard
values; a theme may give some of them other RGB values (see
[Palette overrides](#palette-overrides)), and `FLTKRetro::rgb(Color)` gives the
current one (`standard_rgb()` the table's).

| # | `FLTKRetro::Color` | RGB | # | `FLTKRetro::Color` | RGB |
|---|---|---|---|---|---|
| 0 | `Black` | `#000000` | 8 | `DarkGray` | `#555555` |
| 1 | `Blue` | `#0000AA` | 9 | `LightBlue` | `#5555FF` |
| 2 | `Green` | `#00AA00` | 10 | `LightGreen` | `#55FF55` |
| 3 | `Cyan` | `#00AAAA` | 11 | `LightCyan` | `#55FFFF` |
| 4 | `Red` | `#AA0000` | 12 | `LightRed` | `#FF5555` |
| 5 | `Magenta` | `#AA00AA` | 13 | `LightMagenta` | `#FF55FF` |
| 6 | `Brown` | `#AA5500` | 14 | `Yellow` | `#FFFF55` |
| 7 | `LightGray` | `#AAAAAA` | 15 | `White` | `#FFFFFF` |

## Roles and schemes

Widgets never name a palette color directly. They ask for a **role**
(`FLTKRetro::Role::MenuHotkey`, `Role::WinBg`, `Role::EditorComment`, ...), and
the current **scheme** maps every role to one of the 16 colors. Five schemes
come with the framework:

| id | name | look |
|---|---|---|
| `classic` | Borland Classic (blue) | blue editor windows with yellow text, gray menus with red hotkeys, cyan tool windows |
| `turbo` | Turbo Pascal (black) | a black desktop, cyan menus, white hotkeys |
| `mono` | Monochrome (black and white) | black, two grays and white, as on a monochrome adapter, with red hotkeys |
| `synthwave84` | SynthWave '84 (neon) | a dark neon IDE: indigo editor, plum side bars, pink and cyan accents, yellow hotkeys ([below](#synthwave-84)) |
| `phosphor-night` | Phosphor Night (green) | a near-black terminal look: green highlights, cyan-teal frames, yellow hotkeys ([below](#phosphor-night)) |

Every hotkey has a role of its own (`Hotkey`, `MenuHotkey`, `ButtonHotkey`,
`StatusHotkey`), and the tests check that in every scheme it differs from the
text and the background it is drawn on.

`CodeBg` and `CodeText` (group "Inline code") are the badge of an inline
`code` span in a rendered document: a background a little apart from the tool
window it sits on, with text readable on it. The tests check that pair too,
and that `CodeBg` differs from `ToolBg` (at least 1.35:1).

The tests also check the contrast of text on its background (WCAG AA, 4.5:1)
in every built-in scheme. `synthwave84` and `phosphor-night` pass for every
pair. `classic`, `turbo` and `mono` keep a short list of CGA pairs below
4.5:1 on purpose (Borland red-on-gray hotkeys, yellow-on-green button
hotkeys, the two grays of mono, and a few TV selections); those exceptions
are named in the test with the reason, and are not skipped silently.

`FLTKRetro::set_scheme("turbo")` followed by `FLTKRetro::restyle_all()` switches every
open window at runtime (Options > Themes in the demo, or `--scheme turbo`).
The five are built in, and they are also written out as theme files the
user can change, next to themes of their own (see [Theme files](#theme-files)).

### SynthWave '84

`synthwave84` remaps the 16 palette colors (see
[Palette overrides](#palette-overrides)) to the colors of SynthWave '84 and
maps the roles for a dark, readable neon look: indigo editor windows, plum
tool windows and status line, purple menus and dialogs, neon cyan frames, pink
titles and selections, yellow hotkeys. Every text color has at least 4.5:1
contrast on its background (WCAG AA; the tests check it).

| Color | RGB | used for | Color | RGB | used for |
|---|---|---|---|---|---|
| `Black` | `#171520` | desktop, shadows | `DarkGray` | `#495495` | editor selection |
| `Blue` | `#262335` | editor, inputs, lists | `LightBlue` | `#B893CE` | scroll knobs |
| `Green` | `#241B2F` | tool windows, status line | `LightGreen` | `#72F1B8` | preprocessor, icons |
| `Cyan` | `#463465` | menus, dialogs | `LightCyan` | `#36F9F6` | active frames, default button |
| `Red` | `#FE4450` | (free) | `LightRed` | `#F97E72` | numbers, errors |
| `Magenta` | `#614D85` | buttons | `LightMagenta` | `#FF7EDB` | titles, selections |
| `Brown` | `#FF8B39` | strings | `Yellow` | `#FEDE5D` | keywords, hotkeys |
| `LightGray` | `#848BBD` | comments, frames | `White` | `#F4EEE4` | text |

The colors are inspired by the
[SynthWave '84](https://github.com/robb0wen/synthwave-vscode) theme for
Visual Studio Code by Robb Owen (MIT License); no code or files of it are
used.

### Phosphor Night

`phosphor-night` remaps the 16 palette colors for a darker, calmer look than
SynthWave '84: near-black backgrounds, green highlights (buttons, list
selection, selected menu text), cyan-teal frames and titles, yellow hotkeys,
and soft-blue keywords with green strings in the editor. The default button
is teal, a pressed button a darker green. Checked text-on-background pairs
meet WCAG AA 4.5:1; a form hotkey on a pressed face is momentary and is
not in that list.

| Color | RGB | used for | Color | RGB | used for |
|---|---|---|---|---|---|
| `Black` | `#0D1116` | desktop, editor | `DarkGray` | `#003940` | menu and editor selection |
| `Blue` | `#0F1829` | tool windows, lists | `LightBlue` | `#6AAECC` | keywords |
| `Green` | `#111729` | menus, dialogs, status line | `LightGreen` | `#6CD198` | buttons, list selection |
| `Cyan` | `#5DC2BB` | frames, scroll knobs | `LightCyan` | `#37D3BE` | default buttons, active frames, titles |
| `Red` | `#E06C75` | errors | `LightRed` | `#2F9A5C` | pressed buttons, shadows |
| `Magenta` | `#C792EA` | numbers | `LightMagenta` | `#BBBEC6` | secondary text |
| `Brown` | `#F0A04B` | preprocessor | `Yellow` | `#F2D45C` | warnings, hotkeys |
| `LightGray` | `#868991` | comments, disabled | `White` | `#E1E4EC` | text |

Panes come in the three Turbo Vision window kinds (`FLTKRetro::Surface`):
**Window** (blue: editors, output), **Tool** (cyan: trees, lists) and
**Dialog** (gray: forms).

## Theme files

A theme is a text file, `<id>.theme`, in the application's themes folder
(`Settings::data_path()` + `themes/`; for retro-demo on Linux
`~/.config/FLTKRetro/FLTKRetro-demo/themes/`). The file name is the theme's id:
`--scheme night-shift` and the saved setting use it.

```ini
# Lines starting with # or ; are comments.
name        = Night Shift
description = Made from Borland Classic (blue)
base        = classic

# Desktop
desktop     = DarkGray

# Document windows
win_bg      = Black
win_text    = LightGreen

# Tool windows
tool_bg     = DarkGray
tool_text   = 15
```

- One `role = color` line per role. A role is the snake-case name of a
  `FLTKRetro::Role` (`menu_sel_bg` for `MenuSelBg`; any case, and the CamelCase
  name works too). A color is a palette name in any case (`LightGray`,
  `light gray`, `light_gray`) or its index `0`..`15`.
- `name` is shown in menus (the id when missing), `description` in the theme
  editor, and `base` (`classic`, `turbo`, `mono`, `synthwave84` or
  `phosphor-night`; classic when missing) gives every role and palette color
  the file leaves out.
- Problems do not stop a theme from loading: an unknown role is ignored, a bad
  color keeps the base color, and both are reported with their line numbers
  (`retro-demo: .../oops.theme: line 2: 'Pink' is not a palette color`).
- The first run writes `classic.theme`, `turbo.theme`, `mono.theme`,
  `synthwave84.theme` and `phosphor-night.theme` with every role, grouped and
  commented; a file that exists is never overwritten (one that was removed
  comes back). `--reset-themes` rewrites those five,
  keeping a changed one as `{id}.theme.bak`; themes of one's own are not
  touched, and neither `--reset-settings` nor `--no-settings` touches them.
- The built-in schemes stay compiled in: they are used when the folder
  cannot be written, and a file of the same id replaces them.

### Palette overrides

A theme may also change the RGB value of palette colors, one
`palette.<Color> = #RRGGBB` line each. This one keeps every classic role
but softens the blue of the desktop, the editor windows and the inputs:

```ini
name         = Soft Blue
description  = Made from Borland Classic (blue)
base         = classic

# Palette: the colors that are not the standard ones (`#RRGGBB`)
palette.Blue = #3050A0
palette.LightGray = #B8B8B8
```

- The color is a palette name in any case or its index
  (`palette.lightblue`, `palette.9`); the value is `#` and six hex digits in
  any case. A bad name or value is reported with its line number
  (`line 3: '#12345' is not an RGB value`) and the standard color
  stays.
- Only the colors that are not the standard ones are written (and any the
  theme changes from its base), so `classic.theme`, `turbo.theme` and
  `mono.theme` have no palette lines, and `synthwave84.theme` and
  `phosphor-night.theme` have all 16. A theme with `base = synthwave84` or
  `base = phosphor-night` starts from that palette.
- The palette goes with the theme: applying one sets its colors
  (`Fl::set_color` on the 16 slots), and switching to a theme without
  overrides (classic, say, after synthwave84) brings the standard colors
  back. Roles still name the 16
  colors; an override changes what a color looks like everywhere it is used.

In code: `FLTKRetro::parse_theme()` / `theme_text()` for text,
`read_theme_file()` / `write_theme_file()`, `install_default_themes()` and
`load_themes()` for the folder (`FLTKRetro/fltkr_theme_file.H`).

### The theme editor

`FLTKRetro::edit_themes(app.themes_dir())` (`FLTKRetro/fltkr_theme_editor.H`; Options >
Theme editor... in the demo) is a modal dialog: pick a theme, pick a role in
the grouped list (readable names such as "Menu selected background"), pick its
color from the 4 x 4 palette. Under it is the color's RGB value
(`#RRGGBB`, and red, green and blue 0..255). For a role it is only shown,
with the color's name and value (`Blue = #262335`) and an
**Edit palette color** button that selects that color in the **Palette**
group at the end of the list. With one of the 16 Palette entries selected,
the RGB row can be changed, and the swatches pick which color to edit
(no role changes). A color that differs from the theme's base has a `*` in
the list and on its swatch, and **Reset color** gives it the base value
back (the standard one, or synthwave84's). Every change shows at once in all
windows.
**Save** writes the file, **Save as...** makes a new theme from the name given
(`Night Shift` becomes `night-shift.theme`), **Revert** goes back to the file,
**Delete** removes a theme of one's own, and for the five default themes
**Reset** gives the built-in colors back. Unsaved changes are offered for
saving; the theme picked last is the current one when the dialog closes.
