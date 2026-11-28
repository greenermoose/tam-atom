# P01: Foundation (0.1.x)

**Status:** Done (2026-11-28). Fred completed the desktop visual review
and the desktop idle check passed on tam-pane.

## Goal

Create the tam-atom repository to the tam-idol 1.5.0 standard, survey
EFL, Qt and GTK (plus LVGL and microui as foils) for ideas, set the
layered architecture, and build the smallest useful toolkit: a window
that draws text and buttons on tam-pane, with focus, keys, scaling and
a theme, tested with and without a display.

## Decided

Fred decided on 2026-11-28 (W1):

- tam-atom is our own toolkit in C17, depending only on the C library and
  libtam; it looks like EFL, keeps EFL's modularity and speed, and blends
  in good Qt and GTK UI/UX ideas, with no gaudy eye candy.
- The repository lives at `~/Code/tamlinux/tam-atom` on `dev`, public
  as greenermoose/tam-atom.
- tam-last's Wayland, font and keymap code is lifted, not shared yet.
- The first work is the repository, the survey, the plans and this
  phase's code; the tam-keys port is PH03.

## Versions

- **0.1.0** (done 2026-11-28)
  - Repository: the tam-idol standard set, `ideas/sources` with the
    reference clones, `tools/pull-references`, `keys/`.
  - Survey: `ideas/efl.md`, `qt.md`, `gtk.md`, `lvgl.md`, `microui.md`,
    `tam-last.md` and `synthesis.md`, read from source.
  - Architecture: `arch/principles.md`, `layers.md`, `api.md`,
    `rendering.md`, `look.md`, `libtam-boundary.md`, `dependencies.md`.
  - Code:
    - `atom_loop` (poll loop, timers, deferred jobs);
    - `atom_draw` (fills, antialiased rounded rectangles and borders,
      mask blits, clip, damage list);
    - `atom_font` (lifted ttf/raster; new proportional text with
      quarter-pixel positions, fit, ellipsis, wrapping, fallbacks, font
      lookup without fontconfig);
    - `atom_theme` (INI palette, metrics, style keys; built-in
      Tamarack dark);
    - `atom_keys` (lifted keyboard state and layouts);
    - `atom_wl` (lifted wire, requests, shm and windows);
    - `atom_ui` (widget tree, measure and allocate, signals, focus,
      window keys, damage-only frame-paced drawing with copy-forward
      double buffers, offscreen windows; window, box, label, button,
      separator).
  - `sandbox/atom-demo.c`: the demo and app template, with
    `--screenshot`.
  - Tests: loop, draw, ttf, text, theme, keys, wire, ui; deps check
    (libc and libm only); headless check under tam-pane.
- **0.1.1** (done 2026-11-28)
  - Fred tried `build/atom-demo` on MSI, Dell, and HP displays at 1×
    and at the configured scales on MSI and Dell. He said it looked
    great everywhere.
  - Confirmed on the live `tam-pane` desktop (`0.3.4`): 0 CPU ticks and
    0 voluntary context switches in 4 idle seconds, blocked in `poll`
    (`arch/rendering.md`).

## Acceptance

- `tam-idol/tools/idol-check .` passes.
- `make test` and `make sanitize` pass; `tests/deps.sh` shows only libc
  and libm; the headless check maps the demo window and it exits 0.
- `atom-demo --screenshot` at 1x and 1.5x draws the same layout, scaled.
- Fred completed the visual review on MSI, Dell, and HP (2026-11-28).
- Desktop idle check on live `tam-pane` passed: 0 CPU ticks and 0
  voluntary context switches in 4 idle seconds (2026-11-28).

## Dependencies

Adds none: libc, libm and libtam (static). See `arch/dependencies.md`.

## Risks

- **Two copies of the lifted code.** A fix in tam-last may not reach
  tam-atom. Mitigation: UPSTREAM.md names the tam-last version taken;
  PH09 removes the second copy.
- **No kerning yet.** Noto Sans keeps its kerning in GPOS, which 0.1.0
  does not read; pairs like "AV" sit slightly loose. GPOS pair
  adjustment is the first item of PH02.
- **No key repeat.** Holding Tab moves focus once. PH02.

## Open points

None.
