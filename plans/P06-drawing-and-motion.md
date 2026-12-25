# P06: Drawing and motion (0.6.x)

**Status:** not started as a phase. On 2026-11-30 Fred asked for the
tide curve in tam-dock 0.2.6, so 0.4.11 pulled a subset forward:
`atom_draw_polygon`, `atom_draw_polyline` and `atom_draw_disc` (exact-area
coverage from the glyph rasterizer), and the canvas widget with draw and
input callbacks. Béziers, joins and caps beyond a mitred ribbon, gradients,
the plot widget, transitions and images remain here. See
[W23](../work/W23-canvas). 0.4.13 added wheel scrolls, every pointer
button, typed characters and pointer shapes to it for tam-math's graphs
([W25](../work/W25-canvas-input)).

## Goal

Draw what fred.weather and fred.tides draw today with QML Canvas
(temperature and tide curves with gradients, scrubbing, timelines),
show images, and move things on screen only where motion explains a
change, without timers while idle.

## Versions

- **0.6.0** Paths
  - Antialiased polygon fill (non-zero and even-odd), strokes with
    joins and caps, quadratic and cubic Béziers, Catmull-Rom splines
    through points, linear and vertical gradients. The glyph rasterizer's
    coverage accumulation is the starting point.
- **0.6.1** Canvas and plot
  - Canvas widget with a draw callback in device pixels.
  - Plot widget: series, axes with nice ticks, a scrub cursor that
    follows the pointer and keyboard, horizontal scrolling of long
    timelines.
- **0.6.2** Transitions
  - Short transitions (hover fades, popup open, list reorder) driven by
    the compositor's frame callbacks, only while running; a theme
    switch for reduced motion turns them off.
- **0.6.3** Images
  - Own inflate (zlib) and PNG decoder, bounded and fuzzed; image widget
    with scaling; icons from PNG where a font glyph is not enough.

## Speed slices

Redraw less, draw faster and copy less, with the same pixels and no new
library. Fred, 2026-12-24: the speed slices start first, and KB18 waits for
KB16 in libtam. When KB16 lands, finish the speed slice in hand, do KB18
next, then resume. KB18, SP04, SP05 and SP08 share `src/ui/` or `src/wl/`,
so they never run at the same time.

One prompt does one slice. Take the first `todo` slice whose needs are done.
If other work has taken a version, use the next free one and keep the SP
number. Measure before and after with `make bench` and add the result to
`perf/`. A slice that gains under 10% is not kept.

Targets: SP02 and SP03 together halve the whole-window time, and SP04 halves
a list scroll step again.

### SP01 — Time the drawing (0.6.9)

- **Status:** done (2026-12-24, [W44](../work/W44-drawing-benchmark))
- **Who:** agent
- **Needs:** none
- **Claim:** tests/bench.c, Makefile, perf/
- **Do:** Add `make bench`: whole window, list, scroll step, text and the
  drawing calls, at 1, 1.25 and 2 times scale. Record a baseline.
- **Done when:** The baseline for a Ryzen 7 5700U is in `perf/`.
- **Left over:** The MacBook5,1 was off that day. When it is next on, build
  the 0.6.9 commit there and run `make bench` for its baseline.

### SP02 — Skip pixels that need no work (0.6.10)

- **Status:** done (2026-12-24, 0.6.10, [W45](../work/W45-skip-pixels))
- **Who:** agent
- **Needs:** SP01
- **Claim:** src/draw/, tests/, perf/, arch/rendering.md
- **Do:** `atom_draw_rrect_border` tests every pixel inside the border, and
  `atom_draw_rrect` blends pixels that are plain fill. Draw edges, corners
  and solid spans separately.
- **Check:** make test and make sanitize. Compare with the old loops, kept
  in the test, over random sizes, radii, widths, clips and colours.
- **Done when:** Every pixel matches and the gain is recorded.
- **Result:** A whole window draws 30 to 32% faster
  ([PR02](../perf/PR02-skip-pixels.md)). SP03 has to cut the rest by
  about a quarter to reach the halving target.

### SP03 — Draw several pixels at once (0.6.12)

- **Status:** done (2026-12-24, 0.6.12, [W47](../work/W47-several-pixels))
- **Who:** agent
- **Needs:** SP02
- **Claim:** src/draw/, tests/, perf/, arch/
- **Do:** Use SSE2 for fills, blends and glyph masks; every x86-64
  processor has it. Keep the plain C version for other processors and as
  the test reference.
- **Check:** make test and make sanitize, with every coverage and alpha
  value, both pixel formats and unaligned row starts. Build and test the
  plain C version too.
- **Done when:** Both versions give the same pixels and the gain is
  recorded.
- **Result:** A whole window draws 24 to 27% faster than 0.6.11
  ([PR03](../perf/PR03-several-pixels.md)). Against 0.6.9 it takes 47 to
  49% less time, just short of the halving target.

### SP04 — Scroll a list by moving its pixels (0.6.13)

- **Status:** done (2026-12-24, 0.6.13, [W48](../work/W48-scroll-shift))
- **Who:** agent
- **Needs:** SP03
- **Claim:** src/ui/, tests/, perf/, arch/rendering.md
- **Do:** Move the visible rows inside the buffer, then draw only the
  uncovered strip, the scrollbar and changed rows. Start from the newest of
  the two buffers (B1). Redraw everything if the jump exceeds the view, the
  layout changed or other damage is waiting. A scroll step also costs more
  than a plain redraw of the list, so look at what `place` repeats.
- **Check:** make test and make sanitize. After random scrolls, both
  buffers match a full redraw.
- **Done when:** The pixels match and the gain is recorded.
- **Result:** A list scroll step takes 86 to 94% less time
  ([PR04](../perf/PR04-scroll-shift.md)). SP05 can use `atom__win_shift`;
  its rules are in [rendering](../arch/rendering.md).

### SP05 — Scroll any scroller by moving its pixels (0.6.14, 0.6.16)

- **Status:** done (2026-12-25, 0.6.16, [W49](../work/W49-scroller-shift));
  Fred's trial is open
- **Who:** agent
- **Needs:** SP04
- **Claim:** src/ui/, tests/, perf/, arch/rendering.md
- **Do:** Do the same for general and nested scrollers. Keep the full
  redraw where the background is not one plain colour.
- **Check:** As SP04, with nested scrollers, both axes and rounded cards.
- **Done when:** The pixels match and the gain is recorded. Then Fred tries
  scrolling in tam-keys and the dock menus.
- **Result:** An up and down step takes 79 to 94% less time, a sideways step
  16 to 29% less ([PR05](../perf/PR05-scroller-shift.md)).

### SP07 — Try buffers shared with the compositor (no version)

- **Status:** todo
- **Who:** agent
- **Needs:** SP05, and SP06 in tam-pane
- **Claim:** a trial branch; src/wl/, tests/, perf/
- **Do:** Turn the window memory into a DMA-BUF through `/dev/udmabuf`,
  which tam-pane can import without copying. Rows need padding, and the
  compositor holds a buffer longer. Measure processor time, frame time and
  power against SP06.
- **Done when:** The result is in `perf/` with a clear yes or no.

### SP08 — Share buffers where it helps (0.6.17)

- **Status:** todo
- **Who:** agent
- **Needs:** SP07 with a yes; after a no, close this slice
- **Claim:** src/wl/, src/ui/, tests/, perf/, arch/
- **Do:** Fall back to shared memory whenever the device, permission, format
  or import is missing.
- **Check:** make test and make sanitize, with each fallback forced.
- **Done when:** Windows look the same either way. Then Fred tries it.

## Acceptance

- Pixel tests for paths against reference images in `tests/`.
- Fuzz tests for inflate and PNG; `make sanitize` clean.
- An idle window with a finished transition makes no wakeups.

## Dependencies

None: inflate and PNG are our own (no zlib, no libpng).

## Risks

- **Decoder security.** PNG is untrusted input. Mitigation: limits on
  size, chunk counts and memory; fuzzing in `make test`.

## Open points

- SVG icons: a tiny subset renderer, or convert icons to our own path
  format at build time?
