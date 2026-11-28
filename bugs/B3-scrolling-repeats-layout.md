# B3: Thumb drags remeasure content

- **Status:** Verified
- **Severity:** medium
- **Affected versions:** 0.2.1 to 0.3.3
- **Fixed in:** 0.3.4
- **Reported:** 2026-11-28, by Fred in tam-keys

## What happens

Dragging the Availability table's scrollbar feels unresponsive.
With 209 bindings at 1.25×, an offscreen drag through the table spent
about 56 ms per pointer motion before painting.

## Cause and fix

Each new scroll offset remeasured and allocated the whole table, including
wrapping the text of offscreen cells. On a scroll-only change, translate
the existing child geometry and any nested viewport and scrollbar
coordinates. Resizing or changing content still runs layout.

The same offscreen drag took less than 0.1 ms per motion after the fix.
The [UI tests](../tests/test_ui.c) check intermediate and final offsets,
no remeasurement during a drag, and nested scrollbar geometry.

Verified 2026-11-28. Fred reported “Works.” after retrying the tam-keys
0.2.0 desktop trial rebuilt with tam-atom 0.3.4 (`9c96cb1`).
