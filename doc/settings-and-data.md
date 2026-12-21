# Settings and application data

`FLTKRetro::Application` keeps the scheme, the font face and size, the form
hotkeys switch, the main window's place and size and the split layout between
runs, with FLTK's `Fl_Preferences` (user scope) through `FLTKRetro::Settings`
(`FLTKRetro/FLTKRetro_Settings.H`). The folder is named by `App_Info::vendor`
(`FLTKRetro` unless the application sets another) and the file by
`App_Info::name`:

| Platform | Settings file | Data folder (`Settings::data_path()`) |
|---|---|---|
| Linux / X11 | `$XDG_CONFIG_HOME/<vendor>/<app>.prefs`, or `~/.config/<vendor>/<app>.prefs` when `XDG_CONFIG_HOME` is not set | `.../<vendor>/<app>/` |
| Windows | `%APPDATA%\<vendor>\<app>.prefs` | `%APPDATA%\<vendor>\<app>\` |
| macOS | `~/Library/Preferences/<vendor>/<app>.prefs` | `.../<vendor>/<app>/` |

(FLTK 1.4 still uses an existing FLTK 1.3 folder, `~/.fltk/FLTKRetro/`, if
there is one.) retro-demo's file is `~/.config/FLTKRetro/FLTKRetro-demo.prefs`.

- `start()` reads the file. A value that is not valid is left out, so the
  default is used: an unknown scheme or font, a font size that is not sharp
  for the font, a window size out of range, a layout that does not parse.
  The application checks the layout's view names when it applies it (the
  demo falls back to its default layout).
- The command line wins: an option given there is used for that run and is
  not saved, unless it is changed in the program (a `--size` or `--layout`
  run does not save the window's size or the layout). See
  [Command-line arguments](args.md).
- `save_settings()` writes them; `run()` calls it when the event loop ends,
  and the demo also calls it after each change in Options.
- `--no-settings` neither reads nor saves the framework settings;
  `--reset-settings` forgets them and starts with the defaults. Neither
  touches the application data store (below).
- Application-owned data lives under `Settings::data_path()` (the folder
  next to the settings file). `data_path()` and `store_path()` only name
  their paths and create nothing on disk; the folder appears when something
  is written into it (the theme files `start()` installs, a flushed store,
  `write_data()`). So `--help` and `--version` leave a fresh settings
  folder empty, even if the application asked for the paths first.
  Use `Application::store("notes")` (or
  `Settings::store`) for key-value groups in `store.prefs`, and
  `Settings::write_data` / `read_data` / `data_file` for files:

```cpp
auto notes = app.store("notes");
notes.set_int("current", 3);
notes.flush();
app.settings().write_data("notes/welcome.txt", "Hello\n");
```

  `Settings::vendor()` and `app()` are the names that built those paths
  (`App_Info::vendor` defaults to `"FLTKRetro"`; set your own so two
  programs do not share a folder). The older
  `Fl_Preferences editor(app.settings().prefs(), "editor")` form still
  works, but those keys live in the framework settings file and are
  cleared by `--reset-settings`.
