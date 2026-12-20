# LVGL (Light and Versatile Graphics Library)

Partly read from source: `~/Code/cf-toolkits/lvgl` at 71d59e8
(2026-11-27), shallow clone (clone layout fixed in `sources`
2026-12-20, commit unchanged). A foil: it shows how far a C toolkit
with no dependencies can go. The damage-list and style-state verdicts
below are built (P01, `src/ui/frame.c`); flex/grid remains a P05
consider.

## What it is

- **Language:** C (C99), no dependencies; built for microcontrollers
  and also runs on Linux framebuffer, DRM, SDL and Wayland.
- **License:** MIT.
- **Size:** about 200k lines with all widgets, drivers and image
  decoders.
- **Scope:** widgets, styles, flex and grid layouts, a software
  renderer with optional GPU back ends, its own fonts and images.

## Ideas worth taking

- **Invalidated-area list with merging** (adopt, P01).
  `src/core/lv_refr.c` (`lv_refr_join_area`) and
  `src/display/lv_display_private.h` (`LV_INV_BUF_SIZE` 32): dirty
  rectangles go in a fixed array; overlapping ones are merged when
  the merged area is not much larger; when the array is full the
  whole screen is redrawn. tam-atom's damage list works the same
  way, so damage tracking never allocates.
- **Styles with states and parts** (adopt, P01). A style value can
  differ for pressed, focused, checked or disabled, and for parts of
  a widget (main, scrollbar, indicator, knob). tam-atom's theme keys
  are `class.part:state` (for example `button:hover.bg`), with a
  fallback chain to the base class and then the core tokens.
- **Flex and grid as layouts any container can use** (consider, P05).
  `src/layouts/flex`, `src/layouts/grid`. Our box and table may be
  enough until fred.* forms show otherwise.
- **Everything bounded and allocation-light** (adopt, principle).
  Designed for kilobytes of RAM; it shows that a full widget set does
  not need large buffers.

## Things to avoid

- **Its own stdlib, OS abstraction and drivers.** We have libc,
  libtam and one target (Wayland on Linux).
- **Pre-converted bitmap fonts as the norm.** LVGL ships fonts
  converted offline at fixed sizes. We rasterize TrueType at the
  output's real scale.
- **Global display and theme singletons.** Fine on a device, awkward
  for testing. tam-atom keeps state in structs passed by pointer.

## Where to look

- `src/core/lv_refr.c` (redraw and area joining)
- `src/misc/lv_style.h` (style properties and states)
- `src/layouts/` (flex and grid)
