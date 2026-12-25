# Design principles

tam-atom is the toolkit Tamlinux apps are built with. It learns from EFL,
Qt, GTK, LVGL and microui (`ideas/`), and takes tam-last's lower layers,
but it inherits no one's structure. These rules decide how code is
written here.

## Own the stack

- The only dependencies are the C library (libc, libm) and libtam,
  linked statically. `tests/deps.sh` checks that a tam-atom program
  needs nothing else at run time.
- No libwayland, no wayland-scanner, no FreeType, no fontconfig, no
  xkbcommon, no cairo, no GL. Each was replaced by code we can read in
  an afternoon (`arch/dependencies.md`).
- When something is wrong anywhere in the stack, we fix it here, not
  work around it.

## Energy is a feature

- An idle program sleeps in `poll()` with no timeout. No timer runs
  unless something is due: no cursor blink, no animation clock, no
  polling.
- Drawing happens only for damaged rectangles, at most once per frame
  the compositor asks for, into a buffer that already holds the
  previous frame (`arch/rendering.md`).
- Motion runs only while something moves, from frame callbacks.

## Untrusted input stays harmless

- **Compositor messages:** checked by libtam-wire against the protocol tables; a
  malformed message ends the connection with a clear error.
- **Font files:** every table offset checked; glyph size, outline size
  and cache size limited; fuzzed in the tests.
- **Theme files:** keys and values have length limits; names that refer
  to names stop after a few steps; bad lines are reported and skipped.

## Correct before clever

- No undefined behaviour: `make sanitize` runs the tests under ASan and
  UBSan, with the leak checker.
- One thread. A widget tree is touched only from the main loop.
- Fixed-size tables where a bound is natural (loop slots, damage list,
  window keys), so the hot paths do not allocate.
- A parent owns its children. Deleting a widget unhooks it at once and
  frees it after the current event, so a callback may delete the widget
  that called it.

## Beautiful by default

- Spacing, padding, radii, fonts and colours come from the theme, so an
  app that never sets a pixel still looks right (`arch/look.md`).
- Sizes an app gives are logical pixels; tam-atom draws at the output's
  real resolution, so text is sharp at 1.25x.
- Restraint over decoration: flat surfaces, thin borders, one accent,
  one focus colour, no gradients or shadows on controls.

## Small parts, one job each

- One layer per folder, one widget per file (`arch/layers.md`).
- A widget is added only when a planned app needs it.
- Pure logic (layout, text, theme, drawing, keys, wire format) runs
  without a display and is unit tested; offscreen windows test whole
  widget trees.
- Plain Make. There is no other build system.
