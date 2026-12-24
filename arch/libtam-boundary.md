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

or `pkg-config --cflags --libs tam-atom libtam-keymap libtam`. Order matters for
static archives: `libatom.a`, `libtam-keymap.a`, `libtam.a`, `-lm` last.

## Compose and widget editing

An entry widget knows whether Backspace deletes a selection, whether
Enter submits a form and where committed text belongs. Ta therefore
needs keyboard events even with a desktop input method. Each entry
keeps its own pending sequence in `src/ui/entry.c`.

The rules and the matcher are in libtam-keymap (`tam_compose(3)`).
`src/keys/compose.c` is an adapter: it turns Ta's layout symbols into
keysyms and keeps the `atom_compose` entry points.

A pending sequence ends on focus loss and on any key or shortcut the
entry receives that types no character. The key then does its usual
work, except Backspace, which only cancels the sequence. When no rule
accepts a letter, the accent is dropped and the letter is typed. Another
dead key starts over.

Text committed by the Wayland input method is inserted once and never
fed to the matcher.

## Session layout

Windows read the compositor's keymap with `tam_keymap_from_xkb_v1()` and
follow its active group, so dead keys and `compose:` keys work without an
input method. The reader accepts only maps libtam wrote; any other keymap
types US and is logged once. Shortcuts and key names stay on the US
positions. A change of layout or group drops a pending accent.
