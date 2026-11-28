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

The main loop, drawing, fonts and text, themes, the keyboard layer, the
Wayland client and the widgets. None of these is useful to a terminal
program (the terminal key decoder is libtam's `tam_key`, a different
job from tam-atom's evdev keyboard layer).

## Possible moves later

- **The main loop.** libtam has no event loop today. If command-line
  programs start wanting one (tam-clam, tam-file), `atom_loop` can move
  into libtam unchanged; it uses nothing graphical.
- **The Wayland wire layer.** tam-pane's own-the-stack plan (its P6,
  after Tamlinux 0.7.0) puts a Wayland wire implementation in libtam.
  When that starts, `src/wl/conn.c` is the natural seed, and tam-atom
  would then use libtam's. P09 records the decision.

## Linking

```
cc app.c -I$HOME/.local/include $HOME/.local/lib/libatom.a \
    $HOME/.local/lib/libtam.a -lm
```

or `pkg-config --cflags --libs tam-atom libtam`. Order matters for
static archives: `libatom.a` before `libtam.a`, `-lm` last.
