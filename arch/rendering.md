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
3. **Frames are paced.** If the compositor has not yet asked for a new
   frame (a frame callback is pending), the job waits; the frame event
   re-queues it. At most one frame is drawn per compositor frame, and
   none when nothing changed.
4. **Damage only.** For each damage rectangle, the clip is set to it and
   the tree is painted: a widget outside the rectangle is skipped,
   children after parents.
5. **Present.** The buffer is attached with the same rectangles as
   buffer damage, so the compositor also redraws only those.

## Two buffers, kept current

Each window has two buffers (from tam-last's window layer). While the
compositor reads one, tam-atom draws into the other, which holds the
frame before last. Before drawing this frame's damage into it, the
rectangles drawn into the other buffer last frame are copied across
(copy-forward), so the buffer is current. A buffer made new (first
frame, new size) is drawn whole. Each buffer carries a generation
number (`struct atom_buffer.gen`) so a reused id or address is never
mistaken for a buffer with a frame in it.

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
  (`/proc/<pid>/stat` and `status`), 2026-11-28, 0.1.0. On the desktop
  with a real output this is still to be confirmed (P01 0.1.1).

## Not done (yet)

- Partial relayout: any size change lays out the whole window. Cheap
  for small trees; revisit when lists arrive (P02).
- Scroll offsets reallocate the affected scroller and damage its viewport.
  The list reuses its visible rows. Consider copying pixels if profiling
  shows viewport redraws are expensive.
