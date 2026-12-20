# microui

Read from source: `~/Code/cf-toolkits/microui` at 0850aba (2024-08-13),
shallow clone (clone layout fixed in `sources` 2026-12-20, commit
unchanged). A foil: the smallest useful toolkit, immediate mode. The
rejection of immediate mode for desktop apps stands at 0.6.3 —
tam-atom is retained and sleeps in `poll()` when idle — but the
command-list seam is revisited in the synthesis as a possible
debug/overlay mode (proposal, not a decision).

## What it is

- **Language:** C (ANSI), one file (`src/microui.c`, 1,208 lines) and
  one header (296 lines). No dependencies; the app supplies text
  measuring and drawing.
- **License:** MIT.
- **Scope:** immediate-mode widgets (button, checkbox, slider, text
  box, windows, panels) that emit a command list the app renders.

## Ideas worth taking

- **A renderer-agnostic command list** (consider, later). microui
  produces rectangle, text, icon and clip commands; the back end
  draws them. tam-atom's `atom_draw` calls are direct, but recording
  them could give exact draw tests and remote rendering later.
- **Fixed-size pools, no allocation per frame** (adopt, principle).
  Command buffer, layout stack and container pools are fixed arrays
  with asserts. tam-atom's damage list and clip stack do the same.
- **The tiny footprint as a reference point** (adopt, principle). A
  usable button, slider and text box fit in about 1,500 lines. A
  tam-atom widget that grows past a few hundred lines needs a reason.

## Things to avoid

- **Immediate mode for desktop apps.** Rebuilding the UI each frame
  means redrawing (or diffing) everything on every input, which wastes
  CPU and power when idle and makes damage tracking hard. tam-atom is
  retained: nothing runs while nothing changes.
- **No text shaping or proper text input.** Fine for debug panels,
  not for tam-keys' entries.

## Where to look

- `src/microui.c` (`mu_layout_*`, `mu_button_ex`, `mu_textbox_raw`)
- `demo/renderer.c` (a back end in under 200 lines)
