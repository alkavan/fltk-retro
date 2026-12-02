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
| Swap with the next pane | Ctrl+F6 | |
| Rotate the split (columns ↔ rows) | Window > Rotate Split | |
| Equal sizes | Window > Equal Sizes | |
| Change the view in a pane | Window > Change View | |
| Close the pane | Alt+F3 | the `[■]` box on the frame |
| Close all panes | | Window > Close All |
| Menu bar | F10, Alt+letter | |
| Exit (demo) | Alt+X | |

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
