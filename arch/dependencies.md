# Dependency ledger

Every library tam-atom uses is listed here, with why it is needed. The
goal is the C library and libtam, and nothing else
(`arch/principles.md`). Update this file in the same change as any
dependency change.

## Direct dependencies (0.1.0)

`readelf -d build/atom-demo` lists only `libc.so.6` and `libm.so.6` as
NEEDED; `tests/deps.sh` checks it on every `make test`.

- **The C library** (glibc on Arch and Gentoo, musl on Alpine and Void)
  - **Why:** system calls and standard C, with X/Open 7 interfaces
    (`-D_XOPEN_SOURCE=700`: `shm_open`, `strdup`, `mmap`).
  - **Planned exit:** none; it is the goal.
- **libm**
  - **Why:** `roundf`, `floorf`, `ceilf`, `sqrtf` in the font
    metrics, drawing and libtam-font.
  - **Planned exit:** none; it is part of standard C.
- **libtam** (static, `$(LIBTAM_PREFIX)/lib/libtam.a`)
  - **Why:** `tam_ini` (themes), `tam_xdg_path` (the user theme),
    `tam_utf8_decode` (text), `tam_log_*` (messages). See
    `arch/libtam-boundary.md`. From 0.6.0, `libtam-keymap.a` (libtam
    0.31.0 or later) matches Compose and dead-key sequences. From 0.6.11
    it also holds the layouts and reads the compositor's keymap, which
    needs libtam 0.34.0 or later. From 0.6.17, `libtam-font.a` (libtam
    0.41.0 or later) parses and fills TrueType; `libatom.a` carries it. From 0.6.18 the
    keyboard state is libtam's `tam_kbd` (libtam 0.42.0 or later). From
    0.6.19 `libtam-wire.a` (libtam 0.43.1 or later) speaks the Wayland
    protocol; `libatom.a` carries it too. From
    0.6.32 the document view uses the types in `tam_render.h` (libtam 0.60.0
    or later) and links nothing from libtam-render.
  - **Planned exit:** none; it is the goal.

## Build-time only

- **make and a C17 compiler.** Plain Make.
- **ASan and UBSan** from the compiler, for `make sanitize`.
- **A POSIX sh and readelf** for `tests/deps.sh` and `tests/headless.sh`;
  **tam-pane** (optional) is the compositor the headless check runs.

## Run time, not linked

- **A Wayland compositor** with `wl_compositor` 4 or later, `wl_shm`,
  `xdg_wm_base` and a seat. With `wp_viewporter` and
  `wp_fractional_scale_manager_v1`, text is sharp at fractional scales.
- **TrueType fonts** with glyf outlines (see `arch/look.md`). Fonts with
  CFF outlines (`.otf`) are not read yet.

## What other toolkits use that we do not

| They use | tam-atom has instead |
|---|---|
| libwayland-client, wayland-scanner | `src/wl/` and libtam-wire |
| FreeType, fontconfig | `src/font/` and a short font list |
| HarfBuzz, FriBidi | simple left-to-right text; horizontal pair kerning; complex scripts are an open point (P07) |
| xkbcommon | `src/keys/` and libtam-keymap |
| cairo, pixman, GL/EGL | `src/draw/` (software) |
| glib, GObject, Eo | plain C structs and callbacks |
| D-Bus | nothing yet; accessibility is decided in P07 |
