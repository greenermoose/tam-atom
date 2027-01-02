# tam-atom roadmap

tam-atom is the Tamlinux widget toolkit: C17, only the C library and
libtam underneath, EFL's look and modularity with the best of Qt and GTK.

- **Current version:** 0.6.45 (`dev`)
- **Progress:** PH01 is complete (visual review and desktop idle check
  verified). PH02 is complete (0.2.4); the gallery and Signal Decoder
  desktop trial passed. PH03 is complete: the tam-keys Ta port reached
  parity and passed its desktop trial. The opt-in EFL build remains.
  PH04 is mostly built: tam-dock runs on its layer surfaces, popups and
  tooltips in daily use. 0.5.0 and 0.5.1 carried an icon font and a redraw
  fix, not the PH05 widgets.
- **Versioning:** the minor number is the phase (0.1.x is PH01, 0.2.x is
  PH02, ...); the patch number counts milestones and fixes in the phase.
  1.0 freezes the API.

## Phase summary

| Phase | Versions | Goal | Plan | Status |
|---|---|---|---|---|
| PH01 | 0.1.x | Repository, idea survey, layers, first widgets and demo | [P01-foundation.md](plans/P01-foundation.md) | Done |
| PH02 | 0.2.x | Every widget and input path tam-keys needs | [P02-tam-keys-widget-set.md](plans/P02-tam-keys-widget-set.md) | Done |
| PH03 | 0.3.x | tam-keys on tam-atom: EFL, libwayland and xkbcommon gone | [P03-port-tam-keys.md](plans/P03-port-tam-keys.md) | Done; opt-in EFL build kept |
| PH04 | 0.4.x | Desktop surfaces: layer shell, anchored popups, tooltips | [P04-desktop-surfaces.md](plans/P04-desktop-surfaces.md) | In progress: opaque regions and the bar sample remain |
| PH05 | 0.5.x | Controls and forms: switches, sliders, chips, meters, calendar | [P05-controls-and-forms.md](plans/P05-controls-and-forms.md) | Planned |
| PH06 | 0.6.x | Drawing and motion: paths, curves, plots, transitions, images | [P06-drawing-and-motion.md](plans/P06-drawing-and-motion.md) | Planned |
| PH07 | 0.7.x | Theme integration and accessibility | [P07-theme-and-access.md](plans/P07-theme-and-access.md) | Planned |
| PH08 | 0.8.x | The fred.* apps rewritten on tam-atom | [P08-fred-apps.md](plans/P08-fred-apps.md) | Planned |
| PH09 | 0.9.x–1.0 | One stack: low-level code in libtam, one copy of each layer, API freeze | [P09-one-stack.md](plans/P09-one-stack.md) | Planned |

## Decided

- 2027-01-02, 0.6.45: `atom_reader` centers and right-aligns prose,
  heading, and quote rows according to `tam_render_block.align`.
- 2027-01-02, 0.6.44: In two-column reader mode, a leading level-1
  heading (and its rule) spans both columns, with both columns and the
  vertical divider starting below it.
- 2027-01-01, 0.6.43: Reader styles can set line leading, heading space, a
  title rule and a column divider; the theme adds breadcrumb, segmented
  control and sidebar styles for the graphical Guide.
- 2027-01-01, 0.6.42: The reader supports optional two-column spreads and
  compact section labels for the graphical Guide.

- 2026-12-25, Fred: "yes, put the low-level code in libtam and update
  P09". The Wayland wire, TrueType and filling, and keymaps go in libtam;
  windows, text layout, themes and widgets stay here. This replaces the
  2026-11-28 plan to move tam-last onto our copies.
- 2026-11-30, Fred: adopt libtam's recorded consumer migrations with the
  libtam 0.20.7 upgrade (libtam work/W36). 0.4.9 replaces `src/loop/`
  with libtam's `tam_loop`, from the `tam-loop-proof` branch; the
  `atom_loop_*` calls stay as thin wrappers.
- 2026-11-28, Fred: build our own toolkit, `tam-atom`, in C17 with no
  dependency but the C library and libtam, following tam-idol. Start
  with the bare minimum to build tam-keys, and plan through to rewriting
  the fred.* apps. The look strongly resembles EFL; good Qt and GTK
  UI/UX ideas are blended in; EFL's modularity and speed are kept; apps
  look professional without gaudy eye candy.
- 2026-11-28, Fred: the repository lives in `~/Code/tamlinux/tam-atom`
  beside the other components, on `dev`; Fred had it published as the
  public repository greenermoose/tam-atom the same day.
- 2026-11-28, Fred: tam-atom lifts tam-last's Wayland wire code,
  TrueType rasterizer and keymaps (UPSTREAM.md); a later phase moves
  tam-last onto them so there is one copy (PH09; changed 2026-12-25).
- 2026-11-28: software rendering only; one static archive (`libatom.a`)
  with the layers kept apart in source (arch/layers.md).

## Phases and milestones

### Phase PH01: Foundation (0.1.x) — [P01-foundation.md](plans/P01-foundation.md)

| Version | Milestone | Status |
|---|---|---|
| 0.1.0 | Repository, EFL/Qt/GTK survey, layers, window/box/label/button/separator, demo, tests | Done (2026-11-28) |
| 0.1.1 | Review atom-demo at 1× and the configured display scales, then verify desktop idle | Done (2026-11-28) |

### Phase PH02: tam-keys widget set (0.2.x) — [P02-tam-keys-widget-set.md](plans/P02-tam-keys-widget-set.md)

| Version | Milestone | Status |
|---|---|---|
| 0.2.0 | GPOS kerning, key repeat, keysym names, accelerators, focus by arrow keys | Done (2026-11-28) |
| 0.2.1 | Scroller with themed scrollbars, virtualized list, table | Implemented (2026-11-28) |
| 0.2.2 | Single-line and multi-line entry, selection, clipboard, text-input-v3 | Done (2026-11-28). Desktop trial passed. |
| 0.2.3 | Panes, dropdown (xdg_popup), tooltip, confirmation dialog | Done (2026-11-28). Desktop trial passed. |
| 0.2.4 | Badge, pill and keycap styles, capture APIs, resize cursors, and tam-keys census | Done (2026-11-28). Desktop trial passed. |

### Phase PH03: tam-keys on tam-atom (0.3.x) — [P03-port-tam-keys.md](plans/P03-port-tam-keys.md)

| Version | Milestone | Status |
|---|---|---|
| 0.3.0 | tam-keys browsing preview builds with `make UI=Ta`; parity checklist written | Done (2026-11-28). Desktop trial passed. |
| 0.3.1 | Parity reached; EFL, wayland-client and xkbcommon removed from tam-keys | Done (2026-11-28). Ta binary links libc and libm. |
| 0.3.2 | Fred's review fixes; tam-keys' EFL workaround bugs closed | Done (2026-11-28). EFL fallback kept by choice. |

### Phase PH04: Desktop surfaces (0.4.x) — [P04-desktop-surfaces.md](plans/P04-desktop-surfaces.md)

| Version | Milestone | Status |
|---|---|---|
| 0.4.0 | Layer-shell surfaces bound to an output, exclusive zones and margins | Done (2026-11-28). Headless layer check passed. |
| 0.4.1 | Transient layer keyboard focus and surface click callback | Implemented |
| 0.4.2 | Layer-anchored widget popups, exercised by tam-dock Go | Implemented |
| 0.4.5 | Surface pointer enter and leave callbacks for dock indicators | Implemented |
| 0.4.6 | Multiline passive layer tooltips and explicit display on click | Implemented |
| 0.4.11 | Antialiased polygons, polylines and discs; a canvas widget with draw and input callbacks, pulled forward from PH06 for the tam-dock tide curve ([W23](work/W23-canvas)) | Implemented |
| 0.4.12 | No layout before a window's first configure, so popup scrollers open at the top; keypad digits with Num Lock, found in the tam-dock 0.2.8 calendar trial ([W24](work/W24-popup-layout-and-keypad)) | Done (2026-11-30). Fred confirmed both in the tam-dock preview. |
| 0.4.13 | Canvas input for graphs: wheel scrolls, right and middle buttons with drags, typed characters, app-chosen pointer shapes; pulled forward from PH06 for tam-math ([W25](work/W25-canvas-input)) | Implemented |
| 0.4.14 | `atom_entry_insert` (undoable insertion at the caret) and `atom_entry_selection_get`, for tam-math's keypad buttons and copy ([W25](work/W25-canvas-input)) | Implemented |
| 0.4.15 | Measure wrapped children in columns at the clamped width | Implemented |
| 0.4.17 | Report hovered widgets and grab popups on hover | Implemented |
| Next | Exact opaque regions and a bar sample | Planned |

### Phase PH05: Controls and forms (0.5.x) — [P05-controls-and-forms.md](plans/P05-controls-and-forms.md)

| Version | Milestone | Status |
|---|---|---|
| 0.5.0 | Symbols font role for Nerd Font icons | Implemented (2026-12-07) |
| 0.5.1 | Wake redraws on release and answer pending configures | Implemented (2026-12-12) |
| 0.5.2 | Report when the compositor closes the connection | Implemented (2026-12-18) |
| 0.5.3 | Check, switch, radio, chips, spinner | Planned |
| 0.5.4 | Slider, progress bar and meter | Planned |
| 0.5.5 | Card, section header, form layout, settings rows | Planned |
| 0.5.6 | Calendar month grid with event dots | Planned |

### Phase PH06: Drawing and motion (0.6.x) — [P06-drawing-and-motion.md](plans/P06-drawing-and-motion.md)

| Version | Milestone | Status |
|---|---|---|
| 0.6.0 | Antialiased paths: fill, stroke, Catmull-Rom curves, gradients | Planned; polygon fill and polyline stroke landed early in 0.4.11 |
| 0.6.1 | Canvas and plot widgets (curves, timelines, scrubbing) | Planned; the canvas landed early in 0.4.11 |
| 0.6.2 | Restrained transitions driven by frame callbacks | Planned |
| 0.6.3 | Own inflate and PNG decoder, fuzzed; image widget | Planned |

Speed slices · [P06](plans/P06-drawing-and-motion.md#speed-slices). Say "Do
the next work slice for tam-atom" to continue.

| Version | Milestone | Status |
|---|---|---|
| 0.6.9 | `make bench` times drawing (SP01) | Done (2026-12-24). [Baseline](perf/PR01-drawing-baseline.md) |
| 0.6.10 | Skip pixels that need no work (SP02) | Done (2026-12-24). [Results](perf/PR02-skip-pixels.md) |
| 0.6.12 | Draw several pixels at once with SSE2 (SP03) | Done (2026-12-24). [Results](perf/PR03-several-pixels.md) |
| 0.6.13 | Scroll a list by moving its pixels (SP04) | Done (2026-12-24). [Results](perf/PR04-scroll-shift.md) |
| 0.6.14, 0.6.16 | Scroll any scroller by moving its pixels (SP05) | Done (2026-12-25); Fred's trial passed. [Results](perf/PR05-scroller-shift.md) |
| 0.6.15 | Test scrolling faster, with live progress | Done (2026-12-25). [W50](work/W50-scroll-tests) |
| None | Try buffers shared with the compositor (SP07; needs SP06 in tam-pane) | Planned |
| 0.6.17 | Share buffers where it helps (SP08) | Only if SP07 says yes |

### Phase PH07: Theme and accessibility (0.7.x) — [P07-theme-and-access.md](plans/P07-theme-and-access.md)

| Version | Milestone | Status |
|---|---|---|
| 0.7.0 | tam-theme-set writes tam-atom's theme; live dark/light switching | Planned |
| 0.7.1 | High contrast, reduced motion, text scale | Planned |
| 0.7.2 | Accessibility approach chosen with Fred and first step built | Planned |

### Phase PH08: fred.* apps (0.8.x) — [P08-fred-apps.md](plans/P08-fred-apps.md)

| Version | Milestone | Status |
|---|---|---|
| 0.8.0 | Bar host decided with Fred; fred.tamversion and fred.sysinfo | Planned |
| 0.8.1 | fred.clock, fred.weather, fred.tides | Planned |
| 0.8.2 | fred.agents, fred.workspaces | Planned |
| 0.8.3 | fred.monitor; fred.keyboard folded into tam-keys | Planned |

### Phase PH09: One stack (0.9.x–1.0) — [P09-one-stack.md](plans/P09-one-stack.md)

| Version | Milestone | Status |
|---|---|---|
| 0.6.17 | TrueType and filling come from libtam-font (LG02) | Done (2026-12-25) |
| 0.6.18 | Keyboard state and layouts come from libtam's `tam_kbd` (LG03) | Done (2026-12-25) |
| 0.6.19 | Wayland requests go through libtam-wire (LG05) | Done (2026-12-25) |
| 0.6.20 | A window can report a long wait for the compositor, for tam-last (LG06) | Done (2026-12-25) |
| 0.6.21 | Make runs without the timer when it cannot start, rewrites tam-atom.pc on each install, and runs tests side by side | Done (2026-12-26) |
| 0.6.22 | An open layer surface can move to another edge, for the dock drag | Done (2026-12-27) |
| 0.6.23 | A panel beside another program's bar, for the dock's applets | Done (2026-12-27) |
| 0.6.24 | The panel opens at its final size on a scaled display, and leaves room for a bar that does not reserve its space | Done (2026-12-27) |
| 0.6.25 | A version change rebuilds only the files that show the version | Done (2026-12-27) |
| 0.6.32 | The document view, status line, find bar and Commands menu, for programs that work as text and as a window | Done (2026-12-30). [W64](work/W64-document-parts) |
| 0.6.33 | Tables fit the window from the first frame | Done (2026-12-30). [W65](work/W65-table-width) |
| 0.6.34 | A list with columns that the program drives, for the tam-file window | Done (2026-12-30). [W66](work/W66-rows) |
| 0.6.35 | The header of every program window: name, version, what it shows, close X | Done (2026-12-30). [W67](work/W67-window-header) |
| 0.6.36 | A character grid, and bars that take a typed command | Done (2026-12-30). [W68](work/W68-character-grid) |
| 0.6.37 | Name and version next to the X; one X for every header | Done (2026-12-30). [W69](work/W69-one-close-x) |
| 0.6.38 | Reload the active desktop theme | Done (2026-12-30). [W70](work/W70-live-theme-reload) |
| 0.6.39 | Wrapping navigation and colored preformatted artwork | Done (2026-12-31). [W71](work/W71-navigation-rows) |
| 0.9.0 | tam-last has no copies of shared layers (LG06) | Done early, in tam-last 0.3.27 (2026-12-25) |
| 0.9.1 | API review, man pages, examples | Planned |
| 1.0.0 | API frozen; ready for the tam-gooee consolidation (D269) | Planned |

## Keyboard slices · [P09](plans/P09-one-stack.md)

Follow the session's keyboard layout in every Ta program. This slice does
not wait for PH09. It went ahead of the speed slices once KB16 landed.

| Version | Milestone | Status |
| --- | --- | --- |
| 0.6.11 | Follow the session keyboard layout (KB18) | Done (2026-12-24). [W46](work/W46-session-layout) |

## How a milestone is done

A milestone is done when the acceptance checks in its phase plan pass
(`make test` and `make sanitize` included), Fred has tried the build
where the plan says so, and `VERSION`, the phase plan's status line and
this file change in the same commit.
