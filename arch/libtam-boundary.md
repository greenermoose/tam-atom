# tam-atom and libtam

libtam is the Tamlinux system library: what every Tamlinux program
needs, graphical or not. tam-atom is the graphical stack on top of it.
The rule is simple: **anything a command-line program could want goes
in libtam; anything about pixels, fonts, windows or widgets goes in
tam-atom.**

## What tam-atom takes from libtam

| libtam | Used for |
|---|---|
| `tam_ini_parse_file`, `tam_ini_parse_string` | theme files |
| `tam_xdg_path` | the user's theme (`$XDG_CONFIG_HOME/tamlinux/atom/theme.ini`) |
| `tam_utf8_decode` (`tam_uni.h`) | every string tam-atom measures or draws |
| `tam_log_warn`, `tam_log_error` | messages about themes and the display |

Apps built on tam-atom use the rest of libtam directly: `tam_str_*`,
`tam_fs_*`, `tam_exec`, `tam_sock_*`, `tam_which` and the others. tam-atom
never duplicates them.

## What stays in tam-atom

Drawing, fonts and text, themes, the keyboard layer, the
Wayland client and the widgets. None of these is useful to a terminal
program (the terminal key decoder is libtam's `tam_key`, a different
job from tam-atom's evdev keyboard layer).

## Loop and wire ownership

The API in `include/atom/loop.h` wraps libtam's `tam_loop`. The window
owns its redraw job and cancels it before freeing the root. The loop owns
dispatch and cancellation, including jobs in the running batch.

The toolkit still uses its own client codec in `src/wl/conn.c`. The
experimental libtam-wire archive now exists. Migrating clients needs
equivalent tests for descriptor ownership, id reuse and buffer release.

## Linking

```
cc app.c -I$HOME/.local/include $HOME/.local/lib/libatom.a \
    $HOME/.local/lib/libtam.a -lm
```

or `pkg-config --cflags --libs tam-atom libtam`. Order matters for
static archives: `libatom.a` before `libtam.a`, `-lm` last.

## Compose and widget editing

Design proposal, 2026-12-19.

An entry widget knows whether Backspace deletes a selection, whether
Enter submits a form and where committed text belongs. Ta therefore
needs keyboard events even with a desktop input method. Each entry
already has local Compose state in `src/ui/entry.c`. This lets an entry
type accents when the application handles its own keyboard input.

The calculation that turns a sequence into a character has no graphical
dependency. The table in `layouts/compose` matches tam-last's copy.
Move the common calculation to libtam-keymap and keep the atom_compose
entry points as adapters while callers migrate. This narrows the keyboard
layer described above without changing widget behavior.

Insert text from the Wayland input method once. Only feed locally handled
key symbols into the local matcher. Reset the pending sequence on focus
loss. Test two entries, one pending accent and a focus change, then repeat
with the session input method enabled. Neither entry should receive a
duplicate character or inherit the other's pending accent.
