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
