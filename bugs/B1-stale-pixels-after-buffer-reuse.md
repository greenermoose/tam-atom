# B1: Stale pixels after the compositor reuses one buffer

- **Status:** Fix available
- **Severity:** medium
- **Affected versions:** 0.1.0 to 0.3.1
- **Fixed in:** 0.3.2
- **Reported:** 2026-11-28, by Claude, reading the code while chasing B2
- **Found by:** code reading; not what Fred saw

## What happens

A buffer can be presented with parts of frames it missed. This was first
blamed for the leftover rows Fred saw in atom-demo on the Dell, but a
frame log of that run showed every frame going into one buffer, so that
was B2. B1 needs the compositor to hand back the first buffer for several
frames and then keep it for one, which the Dell run never did.

## What should happen

Every presented buffer shows the current frame.

## Steps to reproduce

Depends on timing: the compositor must hand back the first buffer for
several frames in a row and then keep it for one frame. Not yet seen on a
desktop. `tests/test_frames.c` (`test_reused_buffer`) replays the buffer
order exactly: A, B, A (relayout), A, A, B. It was not seen in the
2026-11-28 desktop trial (W13); the replay test remains the evidence.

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

Fixed in 0.3.2 (ed2e947). It cannot be checked by eye until a run
reuses the second buffer; the test is the evidence for now.
