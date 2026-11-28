# tam-atom keybindings

`tam-atom` follows the
[Tamlinux keybinding standard](https://github.com/greenermoose/tam-idol/blob/dev/keys/keybindings.md).
These are the bindings every tam-atom app gets from the toolkit. Apps
add their own with `atom_win_key()` and document them in their own
`keys/keybindings.md`. tam-atom never binds `Meta`, which belongs to
tam-pane, or `Meta+Alt`, which is for text macros.

## Every window

- `Tab` moves focus to the next focusable widget, in the order the
  widgets were made, wrapping at the end.
- `Shift+Tab` moves focus to the previous one.
- Arrow keys move focus geometrically if the focused widget leaves the key
  unused. Holding a navigation key repeats at the compositor’s rate.
- `Space` or `Enter` (and keypad `Enter`) presses a focused button.

## Lists

- `Up`, `Down`, `PageUp`, `PageDown`, `Home`, and `End` select and
  reveal rows in a focused list.

## The demo (`sandbox/atom-demo.c`)

- `Escape` closes the demo window (dismiss).
- `Ctrl+R` resets the count when a demo button has focus.
- `Ctrl+Q` quits (`quit`, as in every Tamlinux program).

## Planned

- Entries follow the standard's editing keys: `Ctrl+Z/X/C/V`,
  `Ctrl+Left/Right` by word, `Shift`+navigation to select, with the
  `Alt` fallbacks the standard lists (P02).
- Popups and dialogs close with `Escape`, one layer at a time (P02).
- `Ctrl+Q` (quit) and `Ctrl+G` (guidance) as toolkit defaults an app can
  replace (P02, with Fred's review of the defaults).
