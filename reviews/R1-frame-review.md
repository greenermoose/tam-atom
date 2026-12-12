# R1 — Window scheduling and frame repair

Codex 0.177.3, gpt-6.3-astra, 2026-12-12. Reviewed 2bd913d.
Repository inventory covered 35 source and private header files, 14
public headers, 13 test sources and scripts, the layout generator,
examples, playpen, documentation and build rules. Detailed tracing
followed the display connection, buffers, loop, windows and widgets.

## Findings addressed in 0.5.1

* High. A timer in `src/ui/win.c` retained an unowned widget after both
  buffers became busy. A redraw could also follow deletion in one batch.
  The tests in `tests/test_ui.c` exercise both release order and closing
  two windows while redraws are pending. Use one release notification and
  cancel queued work in the destructor.
* High. The headless popup probe stalled before its first menu. Configure
  and frame completion waited on each other. A configure now bypasses
  pacing once, while the current callback continues to pace normal work.
* Medium. `src/ui/frame.c` copied even when every destination pixel
  would be replaced. With two valid 1920×1080 buffers and full missing
  damage, two runs each of 11 rounds of 100 preparations at -O2 measured
  medians of 1.284 and 1.313 ms before, 11.2 ns both times after.
  This measures preparation only. Full rendering still writes every pixel.
  The randomized two-buffer reference and explicit sentinel test passed.

## Other findings and limits

The visible-row pool in `ui/list.c` limits widgets to the viewport.
Keep it. It grows to exact demand and deletes excess rows on shrink,
so repeated resize could churn. Measure before changing retention.
The glyph cache and bounded damage rectangles keep the hot draw path
simple. Font fallback, theme parsing, compose and generated key tables
are separate from window dispatch. Preserve that boundary.

The three source files over 800 lines are window protocol dispatch,
window UI and text entry. Split protocol families from routing when
adding another role. The separate client codec still compacts its
output on short writes. Compare against libtam-wire before migrating.
These are open maintenance observations. Unit and sanitizer runs with
a headless compositor do not establish desktop appearance, physical
input behavior or performance for every app.
