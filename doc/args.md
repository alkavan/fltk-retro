# Command-line arguments

`FLTKRetro::Application` installs a standard set of options and parses them in
`start()`. A value given on the command line is used for that run and is not
saved, unless it is later changed in the program. Options the command line
leaves unset are filled from the [saved settings](settings-and-data.md) (unless
`--no-settings` is given).

| Option | What |
|---|---|
| `-h`, `--help` | Show help (headed by the title and version) and exit |
| `-V`, `--version` | Show the version and exit |
| `-s`, `--scheme NAME` | Color scheme: a built-in id (`classic`, `turbo`, `mono`, `synthwave84`, `phosphor-night`, `pink-kitty`) or a theme of your own |
| `-f`, `--font NAME` | Interface font: `vga8x16`, `vga9x16`, `vga8x14`, `vga9x14`, `vga9x8`, `courier`, or a face added with `add_font()` |
| `--font-size N` | Font size in pixels (default: the font's pixel-exact size). The IBM fonts take only multiples of that size |
| `--size WxH` | Window size in pixels, for example `1280x800` |
| `-l`, `--layout SPEC` | Pane layout of the application's views, for example `cols(project, editor, 0.25)` |
| `--no-settings` | Do not read or save the framework settings |
| `--reset-settings` | Forget the saved settings and start with the defaults |
| `--reset-themes` | Rewrite the default theme files (a changed one is kept as `.bak`) |

`Args` (in `FLTKRetro/FLTKRetro_Application.H`) is the high-level view of that
parse: the resolved scheme, font, size, and layout, plus helpers to add
application options (`flag()`, `option()`, ...) before `start()`.

The help of `--layout` shows `cols(a, b, 0.25)`, which names no real views. An
application sets an example that fits its own views before `start()`:
`app.args().layout_example("cols(project, editor, 0.25)")`.

An option that may be given more than once is added with
`repeatable_option()`. `get_all(id)` returns every value in command-line
order, and `get(id)` the last:

```cpp
app.args().repeatable_option("eval", 'e', "eval", "EXPR", "Run an expression");
// ... after start(): `prog -e 1+1 -e x` gives {"1+1", "x"}
for (const std::string &expr : app.args().get_all("eval")) {
    run(expr);
}
```

`retro_demo` uses the same options. Its `--layout` view names are `editor`,
`gallery`, `project`, and `output`. For example:

```
retro_demo --scheme turbo --layout "rows(editor, output, 0.7)"
```

## The low-level parser

`FLTKRetro/fltkr_args.H` is the parser `Application` uses. Schema structs
(`ProgramCmd`, `ProgramArg`) are caller-owned. Match results (`CmdMatches`)
are freed with `args_matches_free()`. Enumerator names use the `FLTKR_`
prefix:

- Actions: `FLTKR_ARG_SET`, `FLTKR_ARG_APPEND`, `FLTKR_ARG_SET_TRUE`,
  `FLTKR_ARG_SET_FALSE`, `FLTKR_ARG_COUNT`, `FLTKR_ARG_HELP`,
  `FLTKR_ARG_VERSION`
- Value kinds: `FLTKR_VALUE_STRING`, `FLTKR_VALUE_BOOL`, `FLTKR_VALUE_I64`,
  `FLTKR_VALUE_U64`, `FLTKR_VALUE_I32`, `FLTKR_VALUE_U32`, `FLTKR_VALUE_U16`,
  `FLTKR_VALUE_F64`
- Status: `FLTKR_ARGS_OK`, `FLTKR_ARGS_HELP`, `FLTKR_ARGS_VERSION`,
  `FLTKR_ARGS_MISSING`, `FLTKR_ARGS_UNKNOWN`, `FLTKR_ARGS_INVALID`,
  `FLTKR_ARGS_CONFLICT`, `FLTKR_ARGS_EXTRA`
