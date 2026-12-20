# EFL (Enlightenment Foundation Libraries)

Read from source: `~/Code/cf-toolkits/efl` at 00c3c3ecba (2026-11-28;
clone layout fixed in `sources` 2026-12-20, commit unchanged). This is
the toolkit tam-atom looks most like, and the one tam-keys 0.1.9 is
built on, so these notes are the longest.

Refreshed 2026-12-20 against the built toolkit (0.6.3, PH01–PH04 done
or nearly): the P01/P02 verdicts below are now mostly built code, not
intent — layers and loop in `src/loop/` (now libtam's `tam_loop`
behind `atom_loop_*` wrappers), retained damage rendering in
`src/draw/` and `src/ui/frame.c`, box/table/list/scroller/panes/
popup/tooltip/entry widgets in `src/ui/`. Still planned from these
notes: nothing in EFL remains unbuilt except what P05–P09 carry
(controls, paths/images, theme/a11y, fred.* apps).

## What it is

- **Language:** C (with the Eo object system and Eolian `.eo` files).
- **License:** mixed BSD-2-Clause (eina, ecore, evas...) and LGPL-2.1
  (elementary, edje...).
- **Size:** 40+ libraries under `src/lib/`; elementary alone is about
  1,100 files.
- **Scope:** everything from data structures to a compositor test bed:
  Eina (data structures), Ecore (main loop, input, Wayland and X
  backends), Evas (retained canvas and render engines), Edje (themes
  compiled from EDC), Elementary (widgets), plus Eet, Efreet, Eio,
  Eldbus, Emotion, Ethumb and more.

## Ideas worth taking

- **Small layered libraries, each with one job** (adopt, P01). Eina,
  then Ecore, then Evas, then Edje, then Elementary: a program that
  only needs the loop links only the loop. tam-atom keeps the layering
  (`atom_loop`, `atom_wl`, `atom_keys`, `atom_font`, `atom_draw`,
  `atom_theme`, `atom_ui`) but in one repository and two archives, so
  the layers stay visible without 40 build products. See
  `arch/layers.md`.
- **A poll() main loop with fd handlers, timers and idle phases**
  (adopt, P01). `src/lib/ecore/ecore_main.c`: fd handlers, timers,
  idle enterers and exiters around one blocking wait. tam-atom's
  `atom_loop` has fd watches, monotonic timers and deferred jobs (the
  idle-enterer idea: work queued during dispatch runs once before the
  loop sleeps, which is where layout and redraw happen).
- **Retained canvas with damage-only redraw** (adopt, P01). Evas keeps
  every object's geometry and redraws only the rectangles that
  changed (`src/lib/evas/canvas/evas_render.c`). This is the main
  reason EFL is fast in software. tam-atom keeps a retained widget
  tree, collects damage rectangles and repaints only those, clipped.
- **A software engine good enough to be the default** (adopt, P01).
  Evas's software engine is the reference; GL is optional. tam-atom
  is software only (shm buffers): GL would be a dependency, and small
  UIs repainting only damage do not need it.
- **Theme as data, not code** (adopt, P01; extended in P07). Edje
  themes are data files the app does not compile in. tam-atom's theme
  is a plain INI read with libtam's `tam_ini`, with built-in defaults
  so no file is required.
- **A two-level colour palette** (adopt, P01). `data/elementary/
  themes/colorclasses.edc` defines about 60 core palette variables
  (`:bg`, `:fg`, `:selected`, `:bg-dark`...) and about 460 element
  colour classes (`/fg/normal/button/text`...) that each map to a
  variable. A simple editor changes the few variables; an expert
  overrides one element. tam-atom has core tokens (from Tamarack) and
  per-style-class overrides that fall back to them.
- **Box packing with weight and align** (adopt, P01).
  `src/lib/evas/canvas/evas_object_box.c`
  (`_evas_object_box_layout_horizontal_weight_apply`): spare space is
  shared by weight, a child with a max size gives its share back, and
  align places a child inside its cell. tam-atom's box uses the same
  rule, named `expand` and `align` (see gtk.md for the names).
- **Table packing by cell with spans** (adopt, P02). `elm_table_pack(t,
  obj, col, row, colspan, rowspan)`. tam-keys' availability matrix
  uses it.
- **Smart objects: a widget is a canvas object made of canvas objects**
  (consider). Elementary widgets are Evas smart objects, so
  everything is one tree. tam-atom gets the same effect more simply:
  every widget has a draw function and children, with no separate
  canvas object type.
- **Hoversel, panes, scroller, list, entry, tooltip** (adopt, P02).
  The tam-keys census (`src/ui.c`) uses these Elementary widgets;
  tam-atom provides each one, in its own file.
- **Scale as a first-class setting** (adopt, P01). `elm_config_scale`
  scales every metric in the theme. tam-atom multiplies theme
  metrics by the output scale, and draws at device pixels through
  wp_viewporter, which ecore_wl2 cannot do (tam-keys bug notes,
  `arch/hidpi.md` there).
- **The look** (adopt, P01). The current Elementary theme is dark,
  flat and compact: thin borders, small radii, a single strong
  selection colour (`:selected` 51 153 255), dim greys for
  secondary text, and no gradients on controls. tam-atom keeps that
  restraint with Tamarack colours: see `arch/look.md`.

## Things to avoid

- **Eo and Eolian.** A second object system with code generation from
  `.eo` files makes the C API hard to read and to step through in a
  debugger. tam-atom uses plain C structs with a small table of
  function pointers per widget class.
- **Edje's compiled theme language (EDC + embryo scripts).** Powerful
  but a language of its own, a compiler (`edje_cc`) and a binary
  format (Eet). A flat INI of tokens covers what Tamlinux apps need.
- **Helper daemons and global caches.** efreetd, ethumb and the config
  daemon spawn behind the app's back; tam-keys had to call
  `efreet_cache_disable()` and set `ELM_ACCEL=none` and
  `EVAS_WAYLAND_SHM_DISABLE_DMABUF=1` to stop probes and spawns.
  tam-atom starts nothing.
- **Animator thread.** `src/lib/ecore/ecore_anim.c` can run a timer
  thread that wakes at the frame rate. tam-atom animates only from
  the compositor's frame callbacks, and only while something moves.
- **Client-side shadows that confuse the opaque region.** tam-keys B-
  bugs came from CSD shadow geometry. tam-atom windows are
  borderless and opaque by default (tam-pane draws server-side
  decorations), with an exact opaque region.
- **Huge surface area.** Hundreds of widgets and options mean most of
  the code is never used by our apps. tam-atom adds a widget only
  when a planned app needs it.

## Where to look

- `src/lib/ecore/ecore_main.c` (loop), `src/lib/ecore/ecore_anim.c`
  (animators)
- `src/lib/evas/canvas/evas_render.c` (damage and render),
  `src/lib/evas/canvas/evas_object_box.c` (box layout)
- `src/lib/elementary/efl_ui_focus_manager_calc.c` (focus moves by
  direction)
- `src/lib/elementary/elm_entry.c`, `elm_scroller.c`, `elm_hoversel.c`,
  `elm_panes.c`, `elm_list.c` (the P02 widgets)
- `data/elementary/themes/colorclasses.edc` (palette),
  `data/elementary/themes/edc/` (per-widget theme groups)
