# Themed widgets

`FLTKRetro::style(widget, surface)` themes a widget tree; `Dialog::run()` and the
desktop do it for you. Themed:

- Buttons: `Fl_Button`, `Fl_Repeat_Button`, `Fl_Toggle_Button`,
  `Fl_Light_Button` (a square lamp, half a cell from the face's edges, in every state), and `FLTKRetro::Default_Button` (Enter presses it, its label is
  centered in the default-button color, no ↵ mark): green face, black drop shadow.
  A held mouse press moves the face and its label onto the shadow, leaving the
  parent color in the hole it vacates. A toggle button is down when on and
  raised when off. A light button keeps a raised face (the lamp shows its
  state) unless the mouse is held.
- Clusters: `Fl_Check_Button` `[X]`, `Fl_Round_Button` `(•)` on a cyan cluster.
- Text: `Fl_Input` and its kinds (`Int`, `Float`, `Secret`, `Output`),
  `Fl_Value_Input`, `Fl_Text_Display` / `Fl_Text_Editor`.
- Choices: `Fl_Choice`, `Fl_Input_Choice`, `Fl_Spinner`, `Fl_Counter`.
- Ranges: `Fl_Scrollbar` (shaded track, ■ knob, ◄ ► arrows), `Fl_Slider`,
  `Fl_Value_Slider`, `Fl_Progress`.
- Lists: `Fl_Hold_Browser`, `Fl_Multi_Browser` (any `Fl_Browser_`), `Fl_Tree`
  with `[+]` / `[-]` icons, `Fl_Scroll`, and `FLTKRetro::Tabs` (the chosen tab is a
  box open into the page frame; plain `Fl_Tabs` is themed too).
  `FLTKRetro::List_View` is a first-class list (optional dimmed rows, a stored
  pointer per item, and keyboard navigation) and `FLTKRetro::Memo_View` is a
  plain-text editor that owns its buffer. Both are `Themed`, so a font or
  scheme change restyles them, and `Desktop::rebuild` keeps their contents
  through `take_over()`.
- Menus: `Fl_Menu_Bar` (F10, Alt+letter), pull-downs with a frame and shadow,
  toggle and radio items checked with `√`, `Fl_Menu_Button`, tooltips, and
  FLTK's own `fl_message` / `fl_choice`.

A `&x` in a menu item marks its hotkey, drawn in the scheme's hotkey color;
the status line marks its keys with `~F10~`. Unmodified menu shortcuts
(Ins, Del, Space, letters) do not run while a text field or editor has
focus, so they are not stolen from typing; Ctrl, Alt, Meta, and function
keys still run. `FLTKRetro::menu_shortcuts_when_typing(true)` restores
FLTK's usual global shortcuts. Hotkeys are for the menus and the
status line only: in form widgets (buttons, check and radio buttons, field
labels, choices, tabs) a `&` is left out and Alt+letter does not jump to them.
An application can opt in with `FLTKRetro::form_hotkeys(true)` (then
`FLTKRetro::restyle_all()` for widgets that exist already); retro-demo has it as
*Options > Form hotkeys*, off by default. Plain `Fl_Tabs` finds a tab's letter
in the label text itself, so while form hotkeys are off `style()` takes the `&`
out of its page labels (`"&Lists"` reads back as `"Lists"`) and puts it back
when they are turned on.

In the monochrome scheme the check and radio rows are white with black text,
like the light button face, so the red hotkeys stay readable.

Dialogs, `Form`, and the ready-made `message` / `ask` / `input` /
`choose_file` / `choose_folder` / `choose_font` helpers are in
[Making an application](application.md).

## OpenGL text

FLTK Retro draws no text with OpenGL: the About box logo (`make_logo`) uses
only points and lines, so the framework has no GL text cache to look after.
An application that draws text in its own `Fl_Gl_Window` with `gl_draw()` should
know that FLTK keeps the rendered strings as textures, and that they belong to
the GL context that made them. When the window gets a new context (it is
hidden and shown again, or recreated), call `gl_texture_reset()` from
`<FL/gl.h>` once the new context is current, for example at the start of
`draw()` when `valid()` is false. Otherwise, the old textures are used and the
labels are missing.
