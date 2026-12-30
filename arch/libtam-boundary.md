# tam-atom and libtam

libtam is the Tamlinux system library: what every Tamlinux program
needs, graphical or not. tam-atom is the graphical stack on top of it.
The rule is simple: **low-level code goes in libtam; windows, text
layout, themes and widgets go in tam-atom.** Low-level code is what a
command-line program could want, and also the Wayland wire, TrueType and
filling, and keymaps, which the terminals need as well (Fred, 2026-12-25).
Those are in optional libtam archives. [P09](../plans/P09-one-stack.md) and
libtam's P11 have the slices that move them.

## What tam-atom takes from libtam

| libtam | Used for |
|---|---|
| `tam_ini_parse_file`, `tam_ini_parse_string` | theme files |
| `tam_xdg_path` | the user's theme (`$XDG_CONFIG_HOME/tamlinux/atom/theme.ini`) |
| `tam_utf8_decode` (`tam_uni.h`) | every string tam-atom measures or draws |
| `tam_kbd_*` (`tam_kbd.h`) | keys held, modifiers, layouts, what a key types |
| `tam_ttf_*`, `tam_raster*` (`tam_font.h`) | glyph outlines, kerning, filling |
| `tam_wire_*` (`tam_wire.h`) | Wayland messages, object ids, descriptors, protocol tables |
| `tam_log_warn`, `tam_log_error` | messages about themes and the display |
| types in `tam_render.h` | styles, links and blocks for the document view; nothing is linked |
| `tam_key_event_t`, `tam_kbd_event` | keys given to a document's model |

Apps built on tam-atom use the rest of libtam directly: `tam_str_*`,
`tam_fs_*`, `tam_exec`, `tam_sock_*`, `tam_which` and the others. tam-atom
never duplicates them.

## What stays in tam-atom

Drawing, choosing fonts, laying out text, themes, windows and widgets.
The names of keys in shortcuts (`src/keys/names.c`) stay too, and so do
the Wayland requests by name (`src/wl/proto.c`).

## Loop and wire ownership

The API in `include/atom/loop.h` wraps libtam's `tam_loop`. The window
owns its redraw job and cancels it before freeing the root. The loop owns
dispatch and cancellation, including jobs in the running batch.

libtam-wire owns the socket, the object ids and the queued descriptors.
A descriptor in an event is closed after its handler returns, unless the
handler takes it. An object we destroy keeps its id until the compositor
confirms, and its late events are dropped. `src/wl/window.c` has one
handler for each interface.

## Linking

```
cc app.c -I$HOME/.local/include $HOME/.local/lib/libatom.a \
    $HOME/.local/lib/libtam.a -lm
```

or `pkg-config --cflags --libs tam-atom libtam-keymap libtam`. Order matters for
static archives: `libatom.a`, `libtam-keymap.a`, `libtam.a`, `-lm` last.
`libatom.a` carries the libtam-font and libtam-wire objects, so those
archives are not named.

## Compose and widget editing

An entry widget knows whether Backspace deletes a selection, whether
Enter submits a form and where committed text belongs. Ta therefore
needs keyboard events even with a desktop input method. Each entry
keeps its own pending sequence in `src/ui/entry.c`.

The rules and the matcher are in libtam-keymap (`tam_compose(3)`).
An entry passes them the symbols its keyboard gives, with
`tam_kbd_compose_feed()`.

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
