# tam-atom keybindings

`tam-atom` follows the
[Tamlinux keybinding standard](https://github.com/greenermoose/tam-idol/blob/dev/keys/keybindings.md).
These are the bindings every tam-atom app gets from the toolkit. Apps
add their own with `atom_win_key()` and document them in their own
`keys/keybindings.md`. tam-atom never binds `Meta`, which belongs to
tam-pane, or `Meta+Alt`, which is for text macros.

## Every window

- `Tab` moves focus to the next focusable widget, in the order the
  widgets were made, wrapping at the end. Click a text field to focus it.
- `Shift+Tab` moves focus to the previous one.
- Arrow keys move focus geometrically if the focused widget leaves the key
  unused. Holding a navigation key repeats at the compositor’s rate.
- `Space` or `Enter` (and keypad `Enter`) presses a focused button.

## Lists

- `Up`, `Down`, `PageUp`, `PageDown`, `Home`, and `End` select and
  reveal rows in a focused list.

## Text fields

- Left and Right move by code point. Ctrl+Left and Ctrl+Right move by word.
  Ctrl+Backspace and Ctrl+Delete delete by word.
- Home and End move within the current hard line. Add Ctrl to go to the
  start or end of the field. Up, Down, PageUp and PageDown navigate
  wrapped rows in the multiline view.
- Hold Shift to extend a selection. Ctrl+A selects all. Drag to select, or
  extend from the current anchor with Shift+click.
- Ctrl+C and Ctrl+X copy or cut the selection or current line. Ctrl+V
  pastes from the clipboard. Middle-click pastes the primary selection.
- Ctrl+Z and Ctrl+Y undo and redo. Enter activates a single-line entry or
  inserts a line break in a multiline view. Alt+Enter also inserts a line
  break in a multiline view.
- Alt+, and Alt+. move by word. Add Shift to jump to the start or end.
  Alt+Backspace and Alt+D delete by word. Alt+M toggles the selection mark.

## The demo (`sandbox/atom-demo.c`)

- `Escape` closes the demo window (dismiss).
- `Ctrl+R` resets the count when a demo button has focus.
- `Ctrl+Q` quits (`quit`, as in every Tamlinux program).

## Planned

- Popups and dialogs close with `Escape`, one layer at a time (P02).
- `Ctrl+Q` (quit) and `Ctrl+G` (guidance) as toolkit defaults an app can
  replace (P02, with Fred's review of the defaults).
