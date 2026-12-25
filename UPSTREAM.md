# Code taken from other projects

This file lists every piece of code tam-atom takes from another project.
An idea taken without its code goes in `ideas/`, not here.

## Wayland client: wire protocol, requests, shared memory, windows

- **Project:** tam-last, the Tamlinux terminal,
  https://github.com/greenermoose/tam-last
- **License:** GPL-3.0-or-later (same author as tam-atom)
- **Source:** `src/wl/conn.c`, `src/wl/proto.c`, `src/shm.c`,
  `src/window.c`, `include/tam-last/{wire,proto,shm,window}.h` and
  `protocols/*.xml`, at tam-last 0.2.5 (commit 673777d)
- **Here:** `src/wl/conn.c`, `src/wl/proto.c`, `src/wl/shm.c`,
  `src/wl/window.c`, `include/atom/{wire,proto,shm,wl}.h`, `protocols/`
- **Changes:** the `tl_` prefix became `atom_` (`atom_wl_` for the
  display, window and rectangle types, so they do not collide with
  widgets); `struct tl_event` became `struct atom_wire_event`; the
  default cursor is the arrow, not the text beam; `struct atom_buffer`
  gained a generation number so the widget layer can tell a new buffer
  from a reused one (`arch/rendering.md`).
- **Taken:** 2026-11-28

## TrueType parsing and the rasterizer

- **Project:** tam-last, as above
- **License:** GPL-3.0-or-later
- **Source:** `src/font/ttf.c`, `src/font/raster.c`,
  `include/tam-last/{ttf,raster}.h`, and the tests `tests/test_ttf.c`
  and `tests/ttf_fixture.h`, at tam-last 0.2.5 (commit 673777d)
- **Here:** `src/font/ttf.c`, `src/font/raster.c`,
  `include/atom/{ttf,raster}.h`, `tests/test_ttf.c`,
  `tests/ttf_fixture.h`
- **Changes:** renamed as above. tam-last's `font.c` (monospace cells,
  box drawing) was not taken; `src/font/font.c` and `src/font/text.c`
  here are new and proportional. The cell-font part of `test_ttf.c` was
  removed (`tests/test_text.c` covers the new layer).
- **Taken:** 2026-11-28
- **Moved:** 2026-12-25, to libtam 0.41.0 (`libtam-font.a`). Only
  `tests/ttf_fixture.h` remains here.

## Keyboard state, layouts and compose

- **Project:** tam-last, as above
- **License:** GPL-3.0-or-later
- **Source:** `src/keys/keymap.c`, `src/keys/compose.c`,
  `tools/gen-layouts.c`, `layouts/`, `include/tam-last/{keys,evdev}.h`,
  at tam-last 0.2.5 (commit 673777d)
- **Here:** `src/keys/keymap.c`, `src/keys/compose.c`,
  `include/atom/{keys,evdev}.h`
- **Changes:** renamed as above; the xterm and kitty key encoders and
  the key trace (terminal-specific) were left out, and their
  declarations removed from `keys.h`; `atom_kbd_char()` was added. The
  tests were rewritten (`tests/test_keys.c`), since tam-last's test the
  encoders. The Compose matcher and table moved to libtam in 0.6.x;
  `compose.c` is now an adapter. In 0.6.11 the
  generator and layout files were removed: libtam-keymap holds the
  layouts.
- **Taken:** 2026-11-28
- **Moved:** 2026-12-25, to libtam 0.42.0 (`tam_kbd.h`). The key names
  in `src/keys/names.c` and `evdev.h` remain here.

## The test harness

- **Project:** tam-last, as above
- **License:** GPL-3.0-or-later
- **Source:** `tests/check.h`, `tests/test_wire.c`, `tests/headless.sh`
  (the model for ours), at tam-last 0.2.5 (commit 673777d)
- **Here:** `tests/check.h`, `tests/test_wire.c`; `tests/headless.sh`
  was rewritten for atom-demo
- **Changes:** renamed as above.
- **Taken:** 2026-11-28

## wlroots layer-shell protocol file

- **Project:** tam-pane, the Tamlinux compositor,
  https://github.com/greenermoose/tam-pane
- **License:** the permissive notice in the file's `<copyright>` block
  (Copyright © 2017 Drew DeVault), not GPL
- **Source:** `protocols/wlr-layer-shell-unstable-v1.xml` at commit
  `d840afb9`; tam-pane took it unchanged from MangoWM `protocols/`
  commit `5ba74a95`, which took it from upstream `wlr-protocols`
- **Here:** `protocols/wlr-layer-shell-unstable-v1.xml`
- **Changes:** copied unchanged. It documents the opcodes and argument
  order checked by `tests/test_wire.c`; no generated code is used.
- **Taken:** 2026-11-28

Until P09 leaves one copy of these layers, a fix in either copy is
checked against the other, and the check is recorded in `bugs/`.

## How to record a piece

One section per piece, newest last:

    ## <what it is>

    - **Project:** name and URL
    - **License:** the project's license
    - **Source:** file path in the project, and the commit it came from
    - **Here:** the file or files it now lives in
    - **Changes:** how it was rewritten or reshaped, and why
    - **Taken:** YYYY-MM-DD

Add the project's copyright notice to `COPYRIGHT` in the same commit.
When upstream fixes a bug in code we took, check whether our copy has
the same bug, and record what we did in `bugs/`.
