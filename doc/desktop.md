# The desktop

`FLTKRetro::Desktop` holds the panes in a binary split tree
(`FLTKRetro::Split_Tree`, no FLTK inside, unit tested). The application registers
**kinds** of views with a factory; the desktop asks for a new view whenever a
split or a layout needs one. `Desktop::active_pane()` is the selected pane, or
null if the desktop is empty.

| Action | Key | Mouse |
|---|---|---|
| Split vertically (side by side) | Ctrl+\ | |
| Split horizontally (stacked) | Ctrl+- | |
| Resize | | drag the line between two panes |
| Zoom / unzoom the active pane | F5 | the `[↑]` box on the frame |
| Next / previous pane | F6 / Shift+F6 | click a pane |
| Go to pane *n* | Alt+1 .. Alt+9 | |
| Swap with the next pane | F7 | |
| Swap with the previous pane | Shift+F7 | |
| Rotate the split (columns ↔ rows) | Window > Rotate Split | |
| Equal sizes | Window > Equal Sizes | |
| Change the view in a pane | Window > Change View | |
| Close the pane | Alt+F3 | the `[■]` box on the frame |
| Close all panes | | Window > Close All |
| Menu bar | F10, Alt+letter | |
| Exit (demo) | Alt+X | |

The keys are those of `Main_Window::add_window_menu()`. An application that
needs F5 or F6 for itself passes its own `Window_Keys`; a member set to 0 has
no shortcut:

```cpp
FLTKRetro::Window_Keys keys;
keys.zoom = 0;                    // F5 is free for the application
keys.next = FL_F + 8;             // F6 moved to F8
keys.previous = FL_SHIFT + FL_F + 8;
win.add_window_menu("&Window", keys);
win.add_window_hints();            // status line: Zoom, Next, Swap, VSplit, Close, ...
```

`add_window_hints()` appends status-line hints for Zoom, Next, Swap, VSplit,
Close, and Rotate / Equal / CloseAll when they have a shortcut (VSplit
directly after Swap). Previous pane (Shift+F6), Swap with Previous
(Shift+F7), and HSplit stay on the menu and in the F1 help
(`standard_key_help()`), but are left off the status line. A key set to 0 is
omitted, so the footer stays in sync with the menu. Put the call where those
hints should appear among the application's own.

`window_status_hints(keys)` returns the same hints as strings
(`"~F5~ Zoom"`, ...), for an application that builds its status line itself.

`FLTKRetro::keys_help(lines)` shows a keyboard-help dialog with headings and
aligned columns. `standard_key_help(keys)` builds the rows for the window
keys in use (plus the menu, dialogs, editing, navigation, and Esc). An
application prepends its own commands (F1, F2, Exit, ...) and passes the
combined list. `shortcut_text(FL_CTRL + '-')` formats a shortcut as
`Ctrl+-`.

Alt+1 .. Alt+9 are not menu items and stay as they are.

Splitting an editor shows the same document in both panes, like the Borland
IDE. The layout reads and writes as text:

```
cols(project, rows(cols(editor, gallery, 0.3), output, 0.74), 0.2)
```

**Minimum sizes.** A pane is never smaller than its view needs: a view can
pass a minimum size (`FLTKRetro::View{widget, title, surface, {min_w, min_h}}`,
for example a form's full width), and every pane has a minimum of 20 x 5
cells. The split tree clamps a divider where a pane would get too small, the
desktop refuses a split that would not fit, and the main window keeps
`size_range()` at the desktop's minimum (and grows back if the system shrinks
it anyway). A form wider than its pane is never rearranged; the demo's gallery
scrolls vertically only and its pane is always at least as wide as the form.

`cols(a, b, r)` puts `a` and `b` side by side, `rows(a, b, r)` one above the
other; `r` is the first side's share (default 0.5). `Desktop::layout()` returns
the current layout and `Desktop::layout(spec)` builds one (the demo's
`--layout`, or Options > Layout). `Desktop::close_all()` closes every pane
(Window > Close All). `Desktop::close_active()` closes the selected pane.

**Panes that cannot be closed.** A pane the user must keep, such as the main
editor or canvas, is marked with `Pane::closable(false)` (the default is true):

```cpp
desk.open("canvas")->closable(false);
```

Such a pane has no `[■]` box on its frame. Alt+F3, Window > Close, the Close
hint, and `Desktop::close_active()` leave it open, return false, and report
"This window cannot be closed" through `Desktop::on_message` (the status
line). `Desktop::close_all()` closes the other panes and leaves it, without a
message. Zoom, swap, split, rotate, and next work as usual, and a split of the
pane is closable. The flag stays with the pane when its view is changed
(Window > Change View) or rebuilt; `Desktop::layout(spec)` replaces every pane,
so set the flag again afterwards. The Close menu item and the Close hint are
not dimmed: the framework does not track the active pane for them.
