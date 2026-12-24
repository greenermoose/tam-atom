# Layers

tam-atom keeps EFL's idea of small libraries stacked on each other
(Eina, Ecore, Evas, Edje, Elementary; `ideas/efl.md`), but in one
repository and one archive. Each layer is a folder under `src/` with its
own header under `include/atom/`. A layer uses only the layers below it.

```
  ui      widgets, layout, focus, windows        atom/ui.h
  ├── wl      Wayland wire, requests, shm, windows  atom/wl.h, wire.h, proto.h, shm.h
  ├── theme   palette, metrics, style keys          atom/theme.h
  ├── font    TrueType, rasterizer, text            atom/font.h, ttf.h, raster.h
  ├── keys    keyboard state, layouts, compose      atom/keys.h, evdev.h
  ├── draw    surfaces, shapes, masks, damage       atom/draw.h
  └── loop    poll loop, timers, deferred jobs      atom/loop.h
  libtam  strings, files, XDG paths, INI, UTF-8, logging
  libc, libm
```

| Layer | EFL analogue | Job | Lines (0.1.0) |
|---|---|---|---|
| `loop` | Ecore main loop | one `poll()` over fds, monotonic timers, deferred jobs (Ecore's idle enterer: layout and drawing run once after events) | about 200 |
| `draw` | Evas software engine | XRGB8888 surfaces; fills, antialiased rounded rectangles and borders, coverage-mask blits, a clip rectangle; the damage list (LVGL's merging area list) | about 330 |
| `font` | Evas text | TrueType parsing and rasterizing (lifted from tam-last); proportional text with quarter-pixel positions; measure, fit, ellipsis, line breaking; fallback faces; font lookup without fontconfig | about 1,100 |
| `theme` | Edje (much smaller) | INI theme read with `tam_ini`: palette, metrics, style keys with fallback; the built-in Tamarack dark theme | about 280 |
| `keys` | ecore_input | evdev codes to characters with Shift, Caps Lock and AltGr; the session's layout from libtam-keymap; dead keys and compose (lifted) | about 290 |
| `wl` | ecore_wl2 | the Wayland wire protocol, hand-written requests, shared-memory buffers, toplevel and layer surfaces with fractional scale, cursor shapes, clipboard, text input (lifted) | about 2,260 |
| `ui` | Elementary | the widget tree, measure and allocate, signals, focus and window keys, frame-paced damage-only drawing, offscreen windows; window, box, label, button, separator | about 2,100 |

## One archive, not two

The plan was a non-Wayland archive and a Wayland one. In practice the
widget layer calls the window layer directly, so a split would only
force a link order on every app. `libatom.a` holds every layer; because
it is a static archive, the linker takes only the objects a program
uses. A program that draws into memory with `atom_draw` and `atom_font`
gets no Wayland code.

## Rules between layers

- A lower layer never includes a higher one's header.
- `loop`, `draw`, `font`, `theme` and `keys` work without a display and
  are tested that way.
- `wl` knows nothing of widgets; `ui` is the only layer that knows both.
- Everything a command-line program could also want belongs in libtam,
  not here (`arch/libtam-boundary.md`).

## Naming

- Public functions and types: `atom_` (`atom_box_add`, `struct
  atom_rect`). Wayland-window types: `atom_wl_` (`struct
  atom_wl_window`), so they do not collide with widgets.
- Internal functions shared between `src/ui` files: `atom__` (two
  underscores), declared in `src/ui/internal.h`, never installed.
