# Rendering

tam-atom draws in software into shared-memory buffers. Speed comes from
drawing little, not from a GPU: a retained widget tree, damage-only
redraws, and frames paced by the compositor (the Evas idea,
`ideas/efl.md`).

## From a change to pixels

1. **A change marks work.** Changing a label's text calls
   `atom__relayout`; hovering a button calls `atom__damage` with its
   rectangle (a few pixels larger, for the focus ring). Either queues
   one deferred job per window on the main loop.
2. **The job runs once, after the events.** `atom__win_update` lays out
   the tree if needed (and then damages everything), and returns at once
   if nothing is damaged.
3. **Frame pacing.** Ordinary redraws wait for the outstanding callback.
   A configure must be answered even if the compositor is waiting for the
   new size before showing the window. That reply reuses the pending
   callback. If both buffers are busy, the first release clears both
   hooks and queues one redraw. Teardown clears the hooks and cancels the
   job, including one already copied into the loop's current batch.
4. **Damage only.** For each damage rectangle, the clip is set to it and
   the tree is painted: a widget outside the rectangle is skipped,
   children after parents.
5. **Present.** The buffer is attached with the same rectangles as
   buffer damage, so the compositor also redraws only those.

## Two buffers, kept current

Each window has two buffers (from tam-last's window layer). While the
compositor reads one, tam-atom draws into the other. The buffers need not
alternate: tam-pane often hands the same one back many frames in a row,
so the other can fall many frames behind. Each buffer therefore keeps the
damage of every frame drawn since it was last drawn
(`struct atom_frames.missing`, `src/ui/frame.c`). A full repaint skips all repair. Before a partial frame's
damage is drawn into a buffer, those rectangles are copied across from the
other buffer, which holds the newest frame (copy-forward, the buffer-age
idea), so the buffer is current. When that list overflows, the whole
buffer is copied. A buffer made new (first frame, new size), or one whose
partner cannot be trusted, is drawn whole. Each buffer carries a
generation number (`struct atom_buffer.gen`) so a reused id or address is
never mistaken for a buffer with a frame in it. Copying only one frame's
damage, the assumption that the buffers alternate, was bug B1.

Drawing code narrows the clip and never widens it: a widget that sets
its own clip intersects it with the current one, so the damage
rectangle and any scroller viewport still apply (B2).

Shapes do per-pixel work only where coverage can vary. A rounded
rectangle's rows are solid spans apart from its corner squares, and a
border never visits the inside that it leaves uncoloured
(`src/draw/draw.c`).

On x86-64, the long runs of fills, blends and glyph masks are drawn four
pixels at a time with SSE2 (`src/draw/simd.h`). The plain loops finish
each row and do all of it on other processors. Both give the same
pixels; `make plain` builds and tests without SSE2.

## Scrolling

A scroll step moves the pixels already drawn and paints only the strip it
uncovers, the scrollbar and what stays put over the content.
`atom__win_shift` records the move, up and down or sideways, and the next
frame makes it: within its buffer when that holds the newest frame,
otherwise while copying from the other one. The compositor is told the
whole view changed.

The whole view is redrawn instead when the steps before a frame reach its
size, reverse direction or change axis, when one step moves both ways,
when other damage in the view is already waiting, when a second view
moves in the same frame, or when a popup, dialog, later widget or another
widget's focus ring reaches into it.

A list paints its own background, which must be opaque. Its focus corners
stay put. A row that stays in view moves without its text being measured
again.

A scroller paints nothing behind its content, so it looks at its
ancestors: what they paint under the view must be even and reach an
opaque colour. Boxes and windows qualify. An outer scroller is looked
past: it paints only its tracks. Rounded card corners inside the view
stay put, as do the sides of the scroller's focus ring that lie
across the move; they are painted again where they are and where the
move took their old pixels. An earlier sibling under the view, or more
than four corners, means a full redraw.

`tests/test_scroll.c` compares each frame with a full redraw, at four
scales. It plays the compositor for the window's two buffers, and shows
only what the window reports as damaged. Each named case covers one rule
above; short random runs look for the rest. A new rule needs a named case
that fails without it. `make soak` makes the random runs ten times longer:
run it before accepting a change to scrolling or `src/ui/frame.c`.

## Damage list

`struct atom_damage` holds up to 16 rectangles. A new rectangle merges
with an existing one when the union is at most a quarter larger than
the two together; when the list is full it becomes "everything"
(LVGL's area list, `ideas/lvgl.md`). It never allocates.

## Scale

The compositor's preferred scale arrives in 120ths
(wp_fractional_scale_v1). Layout and drawing work in **device pixels**:
theme metrics and app sizes are multiplied by the scale, fonts are
opened at the device size, and the buffer is the device size. The
viewport (wp_viewporter) maps it to the logical size. Without
fractional scaling, the integer buffer scale applies. Text is
therefore rasterized at the real resolution, never scaled.

## Opaque windows

Windows are borderless and opaque (XRGB8888); tam-pane draws the frame.
Translucent surfaces (popups with rounded corners, bars) arrive in P04
with ARGB buffers and opaque regions computed from the tree.

## Measured

- **Idle:** atom-demo mapped under the headless tam-pane, then left
  alone for 4 seconds: 0 CPU ticks and 0 voluntary context switches
  (`/proc/<pid>/stat` and `status`), 2026-11-28, 0.1.0. Confirmed on the
  live tam-pane desktop (2026-11-28, 0.3.4, P01 0.1.1): 0 CPU ticks, 0
  voluntary context switches, and 0 non-voluntary context switches over
  4 idle seconds while blocked in `poll`.
- **Drawing:** `make bench` times it; results are in `perf/`.

## Not done (yet)

- Partial relayout: any size change lays out the whole window. Cheap
  for small trees; revisit when lists arrive (P02).
