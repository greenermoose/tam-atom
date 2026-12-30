# How an app uses tam-atom

`include/atom/ui.h` is the widget API; `atom/atom.h` includes everything.
`playpen/atom-demo.c` is a complete app and the template for new ones.

## The shape of an app

```c
#include <atom/atom.h>

int main(void)
{
	atom_init();                       /* theme, main loop */
	atom_widget *win = atom_win_add("Title", "org.tamlinux.app", 0, 0);
	if (win == NULL) {                 /* no display */
		fprintf(stderr, "app: %s\n", atom_error());
		return 1;
	}
	build(win);                        /* make widgets */
	int code = atom_run();             /* until atom_quit or last close */
	atom_shutdown();
	return code;
}
```

Keep the app's model (data, parsing, I/O) in its own files with no
tam-atom calls, as tam-keys keeps `model.c` apart from `ui.c`; then the
model is tested without a display.

## Widgets

- **Created inside their parent, visible at once.** `atom_button_add(box,
  "Save")` makes a button and appends it to the box. There is no
  separate pack or show step (EFL needs three calls; GTK two).
- **Owned by their parent.** `atom_del(w)` deletes w and everything in
  it; deleting a window deletes the whole tree. Deletion is safe inside
  a callback, including the widget's own: the widget is unhooked at once
  and freed after the event.
- **Opaque handles.** Apps reach widgets only through functions; the
  struct is private to `src/ui`.
- **Windows are roots.** Every other widget needs a parent; a window
  lays its children out as a column with the theme's padding.

## Layer surfaces

A layer surface is a window anchored to an output, not managed as a
toplevel: the base for panels, bars and desktop widgets. The compositor
must offer `zwlr_layer_shell_v1` (tam-pane does, to same-uid clients);
`atom_layer_add()` returns NULL with a message in `atom_error()` when it
does not.

```c
struct atom_output_info outs[4];
size_t n = atom_outputs(outs, 4);            /* NULL for just the count */
atom_widget *bar = atom_layer_add("org.tamlinux.bar", n ? outs[0].id : 0,
	ATOM_LAYER_TOP, ATOM_ANCHOR_TOP | ATOM_ANCHOR_LEFT |
	ATOM_ANCHOR_RIGHT, 0, 36);
atom_layer_exclusive_zone_set(bar, 32);      /* reserve 32 px from the
                                               anchored edges */
atom_layer_margin_set(bar, 0, 0, 8, 0);
atom_layer_anchor_set(bar, ATOM_ANCHOR_BOTTOM); /* move an open bar; the
                                               reserved space follows */
```

`ATOM_LAYER_BACKGROUND`, `BOTTOM`, `TOP` and `OVERLAY` set the stacking
layer; `ATOM_ANCHOR_TOP`, `BOTTOM`, `LEFT` and `RIGHT` are bit flags.
A width or height of 0 lets the compositor size that axis and adds the
opposite anchors, so a `0, 36` bar spans the output. Output id 0 lets
the compositor choose; `atom_outputs()` gives the ids, names, scales
and pixel sizes of the connected monitors. An exclusive zone of 0
follows other panels, while -1 reserves nothing.

Layer surfaces default to no keyboard focus. A transient overlay can
request exclusive keyboard focus with `atom_layer_keyboard_set()`.
`atom_win_click_set()` observes unmodified left and right clicks and
reports the hit widget with logical coordinates. A caller that needs to
change the widget tree defers that work until the callback returns.
`playpen/layer-smoke.c` shows a non-focusing layer surface.

A popup needs its parent in the same program. `atom_layer_panel_add()` opens
a panel beside a bar that belongs to another program, as tam-dock's applets
do. It fits its content, only grows, and stays on its output. It takes the
keyboard when it opens, then asks for it on demand, so a press elsewhere
takes it back; `lost` is then called once. This needs tam-pane 0.9.7: an
older one takes the keyboard back at the first pointer movement when focus
follows the pointer.

## Layout

Layout follows GTK 4's protocol with EFL's arithmetic (`ideas/gtk.md`,
`ideas/efl.md`):

1. Each widget reports a **minimum** and a **natural** size, across and
   then down for the width it will get (so wrapped text knows its
   height).
2. A box gives every child its minimum, then shares what is left
   towards natural sizes evenly (smallest gap first, so one more pixel
   never makes a jump), then gives the rest by **expand weight**.
3. Inside its share a child **fills**, or takes its natural size placed
   by its **alignment**.

```c
atom_expand(w, 1, 0);                      /* take spare width */
atom_align(w, ATOM_END, ATOM_CENTER);      /* right, middle */
atom_min_size(w, 200, 0);                  /* at least 200 px wide */
atom_box_spacing_set(box, 12);             /* -1 for the theme's */
```

Defaults: every widget fills; labels start at the left and sit in the
middle vertically. An empty box with `atom_expand(gap, 1, 0)` pushes
the widgets after it to the far end of a row.

## Scrolling, lists, and tables

A scroller owns one child. Set the axis policies with
`atom_scroller_policy_set()` and use `atom_scroller_region_show()` to reveal a
rectangle in logical content coordinates. Put a box or table inside the
scroller when several widgets share its viewport.

A list builds enough fixed-height rows for its viewport. Its build callback
adds each row's widgets once and its fill callback updates them for a model
index. Store row widget handles with `atom_data_set()`. After a change to the
backing model, call `atom_list_count_set()` even if the count is the same.
Selection is an index. Set it after reordering if it should follow a
particular item. Read the current index in the `ATOM_SELECTED` handler.

A table uses zero-based row and column coordinates. Create a cell with
`atom_table_cell_add()`, then add widgets to that cell. A cell can span
several tracks. For overlapping cells, add the background first. Use
`atom_table_column_expand_set()` to assign each column a share of extra width.

## A document window

`atom/reader.h` shows a document of any length, and `atom/bars.h` has what
goes around it. `playpen/document.c` puts them together.

- **`atom_reader_add`** takes a model of callbacks that give out the text by
  byte offset. Pass the styles, links and blocks from libtam-render's reader
  forms to `atom_reader_tables_set` for wrapped prose; without blocks it is
  plain text in a fixed-width font. The program links `-ltam-render` itself.
- **A place is the byte a row starts at.** `atom_reader_next`, `_back`,
  `_page_back` and `_align` move by rows, so a program's own commands work
  the same in a window as in a terminal, where rows are different.
- **Keys go to the model first,** Tab and repeats too. What it does not use
  scrolls the view.
- **`atom_status_add`** is one line of small text, **`atom_find_bar_add`** a
  field that also asks for a line number or a name, and
  **`atom_commands_open`** a menu of commands with their keys. Put the find
  bar in the same box as the reader: closing it gives the reader the focus.
- Give the window the style `flush` so that the document reaches its edge.

## A list the program drives

Both bars can take a whole line as well. Set `edit` in the find bar's model
for Tab (complete) and Up and Down (earlier lines), and open the menu with
**`atom_commands_open_line`** when a program's commands have arguments.

`atom_grid_add` (`atom/grid.h`) shows character cells, for a program that lays
out its own text in cells, such as an editor or a hex view. It is not a
terminal: there are no escape sequences.

- The program paints every cell in its `paint` callback, and the grid draws
  only those that changed. Call **`atom_grid_refresh`** after any change.
- Styles have the numbers of libtam-tui's `tam_tui_style_t`, so one painter
  can serve a terminal and a window.
- Rows and columns in `atom_grid_put` start at 0. In mouse events they start
  at 1, as terminals report them, and lie outside the grid when a drag does.
- **`atom_grid_bar_set`** tells the scrollbar the line shown first and the
  last line that can be. The program scrolls.
- Input methods (IME) are not supported yet. Dead keys and Compose are.

`atom_rows_add` (`atom/rows.h`) shows a list of any length with columns, as
text the program gives out for the rows on the screen. It decides nothing:
keys, presses, titles and the row under the pointer go to the model, and the
program says which row is current. That lets one core serve a terminal and a
window. `atom_list_add`, by contrast, holds widgets and selects by itself.

- **Columns** are as wide as their sample text, share spare width by weight,
  and leave in the order of `drop` when there is no room.
- **`atom_rows_current_set`** takes `reveal` so that a row chosen by the
  pointer does not scroll away from it.
- **A second press of a double click** says so, even when the first one put
  other rows in the list. A program that opens folders with one press must
  ignore it there.

## Text entry

Use `atom_entry_add()` for one line and `atom_text_view_add()` for a
scrolling field with soft wrapping. Both share the `atom_entry_*` text,
placeholder and editable accessors. Text is plain UTF-8, up to 64 KiB
per field. Set text with `atom_entry_text_set()`, which clears the undo
history and reports failure with -1. Read it with `atom_entry_text_get()`
or listen for `ATOM_CHANGED`. A single-line field emits `ATOM_ACTIVATED`
on Enter. For a search field, use `atom_style(entry, "search")`.

Read-only fields support selection and copy. `atom_clipboard_set(w, text)`
queues a Wayland clipboard request using the window's most recent input
serial. Use it in a key or button action. Editable fields handle system
clipboard and primary-selection paste, Compose and text-input-v3.

## Signals

```c
atom_on(button, ATOM_CLICKED, on_save, app);
```

A callback is `void cb(atom_widget *w, void *data)`. Several may watch
one signal; they run in the order added. `atom_emit()` sends a signal as
if it happened. Window close: with no `ATOM_CLOSE` handler the window is
deleted, and deleting the last window quits `atom_run()` (EFL's
quit-on-last-window policy).

## Keyboard

- **Tab** and **Shift+Tab** move focus through focusable widgets in the
  order they were made. Text fields also take focus on click.
- Arrow keys move focus in the direction pressed when the focused widget
  leaves them unused. Tab and navigation repeat at the compositor's rate.
- A focused button presses once with **Space** or **Enter**.
- **Window keys** run before the focused widget sees the key, wherever
  focus is: `atom_win_key(win, ATOM_MOD_CTRL, ATOM_KEY_Q, on_quit, app)`.
  Keys are evdev codes (`ATOM_KEY_*` from `atom/evdev.h`) with exact
  modifiers (`ATOM_MOD_*`).
- `atom_scope_key(widget, mods, key, cb, data)` binds a key while focus
  is in that widget's subtree. The nearest scope handles the key first,
  then the window can provide a fallback. Scope deletion removes the
  binding. Use this to handle Escape inside a panel before a window-wide
  dismiss action.
- `atom_kbd_keysym_name()` names a key by its US position, whatever
  the session layout, including the names sent by the tam-pane shortcut catalog.
  A caller can use the physical code when no name is mapped.
- `atom_win_key_filter_set()` sees physical presses and releases, with
  modifiers and a keysym when one is mapped. Return true to consume the
  event before accelerators or focused widgets. Menus and modal dialogs
  take precedence.
- `atom_win_inhibit_shortcuts()` requests compositor shortcut inhibition
  for a toplevel. Use `atom_win_shortcuts_inhibit_available()` to check
  support and `atom_win_shortcuts_inhibit_active()` for the effective
  state. Listen for `ATOM_SHORTCUTS_INHIBIT_CHANGED` to refresh capture
  status. A queued request becomes active only with compositor
  confirmation and keyboard focus.
- `keys/keybindings.md` lists the bindings tam-atom gives every app.

## Styles

```c
atom_style(button, "accent");     /* the main action */
atom_style(label, "muted");       /* secondary text */
```

A style names intent; the theme decides the look (`arch/look.md`).
Label styles: `muted`, `small`, `title`, `heading`, `accent`, `danger`,
`info`, `badge`, `pill`, `keycap`. Labels take plain UTF-8. Use
`atom_style(box, "card")` for a card background around a group. Button
styles include `accent`, `danger`, and `flat`.

## Testing an app's UI

`atom_win_offscreen(w, h, scale120)` makes a window that draws into
memory; `atom_win_render(win)` lays out and draws now and returns the
pixels. `atom_geometry(w)` gives each widget's rectangle. `tests/test_ui.c`
shows input fed to an offscreen window.
