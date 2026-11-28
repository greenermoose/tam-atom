# B1: Stale pixels after the compositor reuses one buffer

- **Status:** Fix available
- **Severity:** medium
- **Affected versions:** 0.1.0 to 0.3.1
- **Fixed in:** 0.3.2
- **Reported:** 2026-11-28, by Fred (atom-demo on the Dell)
- **Found by:** Fred, using atom-demo

## What happens

Parts of an older frame show in the window. In atom-demo, a second,
half-clipped "F7 Available" row appeared below F8, outside the Key
availability scroller, and a gold line appeared under the card heading.

## What should happen

Every presented buffer shows the current frame.

## Steps to reproduce

Depends on timing: the compositor must hand back the first buffer for
several frames in a row and then keep it for one frame. On the Dell this
happened while scrolling the Key availability table and dragging the
divider. `tests/test_frames.c` (`test_reused_buffer`) replays the buffer
order exactly: A, B, A (relayout), A, A, B.

## Cause

`atom__win_update` copied into the buffer about to be drawn only the
previous frame's damage, taken from the buffer that frame went into. That
is enough only when the two buffers alternate. `atom_wl_window_buffer`
takes the first buffer whenever it is free, and tam-pane usually releases
it quickly, so frames went A, A, A and B fell many frames behind,
sometimes a whole relayout. When A was busy for one frame, B was presented
with one frame copied in, and everything else it had missed showed
through.

## Fix and verification

Each buffer now keeps the damage of every frame drawn since it was last
drawn, and all of it is copied across before drawing (`src/ui/frame.c`,
buffer age). The regression test `tests/test_frames.c` fails against the
old logic (the B1 order and a 2000-frame random run) and passes with the
fix. `make test` and `make sanitize` pass, including the headless
tam-pane check.

Still to do: Fred checks atom-demo on the Dell. Record the commit and the
build he ran here, then mark this Verified.
