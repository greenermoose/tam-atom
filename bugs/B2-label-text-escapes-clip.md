# B2: Label text draws outside its scroller and the damage area

- **Status:** Verified
- **Severity:** medium
- **Affected versions:** 0.1.0 to 0.3.2
- **Fixed in:** 0.3.3
- **Reported:** 2026-11-28, by Fred (atom-demo on the Dell)
- **Found by:** Fred, using atom-demo

## What happens

Text of rows cut by a scroller's edge is drawn beyond it, and stays
there. In atom-demo, "F7 Available" and "F10 Available" appeared below
the Key availability card, "F2" over its heading, and "Open a terminal"
below the Shortcuts list. Only the text escapes; the badge and pill
backgrounds are clipped.

## What should happen

Nothing a widget draws leaves its scroller's viewport, or the damage
rectangle being painted.

## Steps to reproduce

Run atom-demo and scroll the Key availability table or the Shortcuts
list so that a row is cut by the edge. `tests/test_ui.c`
(`test_label_clip`) does the same offscreen at 1x and 1.25x.

## Cause

`label_draw` (`src/ui/label.c`) set its text clip with
`atom_draw_clip(s, inner)`. `atom_draw_clip` replaces the clip, so the
label threw away the clip its parents had set: the scroller viewport and
the damage rectangle. Text was drawn wherever the label lay, and outside
the damage area nothing ever painted over it, so it stayed. `entry.c`
already intersected with the current clip.

## Fix and verification

The label now narrows the clip:
`atom_draw_clip(s, atom_rect_intersect(s->clip, inner))`.
`test_label_clip` checks that no pixel outside the scroller changes,
after a full frame and after scrolled frames that damage only the
scroller. It failed before the fix (6 checks) and passes now.

Verified 2026-11-28: Fred ran atom-demo 0.3.3 (commit 3c3e54b,
build/atom-demo from the tam-atom checkout) on the Dell and reported
"Looks fixed on the Dell now".
