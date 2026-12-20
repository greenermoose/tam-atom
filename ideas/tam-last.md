# tam-last (internal source)

Read from source: `~/Code/tamlinux/tam-last` 0.2.5 (the version the
code below was taken at; tam-last itself is at 0.3.18 on 2026-12-20).
tam-last is our own Wayland terminal. Its lower layers are the proof
that a graphical Tamlinux program can link only libc, libm and libtam.

Refreshed 2026-12-20: all P01 verdicts below are built in tam-atom
(PH01–PH04 at 0.6.3). Two drifts since the lift are now recorded in
`UPSTREAM.md`: Compose matching moved to libtam-keymap (0.6.x), and
`src/loop/` was replaced by libtam's `tam_loop`. The "two copies"
warning below is live until P09 moves tam-last onto these layers.

## What it is

- **Language:** C17, same author and license as tam-atom (GPL-3.0-or-
  later).
- **Size:** about 2,500 lines of reusable lower-layer code in
  `src/wl/`, `src/shm.c`, `src/window.c`, `src/font/` and `src/keys/`.
- **Scope:** a terminal; the lower layers are general.

## Ideas worth taking

- **Our own Wayland wire client** (adopt, P01; code taken). No
  libwayland and no wayland-scanner: `src/wl/conn.c` frames messages
  and passes fds, `src/wl/proto.c` has hand-written requests checked
  against the XML in `protocols/`. tam-atom takes it as `atom_wl`.
- **The display and window layer** (adopt, P01; code taken).
  `src/window.c`: registry, seat, keyboard and pointer, xdg toplevel,
  frame callbacks, fractional scale through wp_viewporter, cursor
  shapes, clipboard and primary selection, text-input-v3. tam-atom
  takes it whole; widgets sit on top.
- **Shared-memory double buffers** (adopt, P01; code taken).
  `src/shm.c`.
- **TrueType parsing and an antialiased rasterizer** (adopt, P01; code
  taken). `src/font/ttf.c` (bounds-checked glyf, loca, hmtx, cmap 4
  and 12, composites) and `src/font/raster.c`. tam-atom's proportional
  text layer is new, because tam-last's `font.c` is built around a
  monospace cell grid.
- **Keyboard state and compiled layouts** (adopt, P01; code taken).
  `src/keys/keymap.c`, `compose.c`, `tools/gen-layouts.c` and
  `layouts/`: evdev codes to characters with no xkbcommon. tam-atom
  adds keysym names in P02 so tam-keys can drop xkbcommon.
- **Fuzzed, bounded input from outside** (adopt, principle).
- **Headless check under tam-pane** (adopt, P01). `tests/headless.sh`
  runs the program in a headless tam-pane, so tests never touch the
  running desktop.

## Things to avoid

- **Two copies for ever.** The lifted code now has two homes. P09 moves
  tam-last onto tam-atom's lower layers so there is one copy; until
  then a fix in either is checked against the other (UPSTREAM.md).
- **Cell-grid assumptions** in `font.c` and `box.c` (procedural box
  drawing), which are terminal-specific and stay in tam-last.

## Where to look

- `tam-last/include/tam-last/{wire,proto,window,shm,ttf,raster,keys}.h`
- `tam-last/arch/dependencies.md`, `arch/principles.md`
