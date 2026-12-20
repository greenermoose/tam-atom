# GTK 4

Read from source: `~/Code/cf-toolkits/gtk` at 42cf123 (2026-11-26),
shallow clone (clone layout fixed in `sources` 2026-12-20, commit
unchanged). This file is the catalog's GTK 4 row; libadwaita has its
own report (`libadwaita.md`).

Refreshed 2026-12-20: the P01 layout contract, P02 shortcut/popover/
list-recycling verdicts below are built (PH01–PH04); the Adwaita
restraint note is the live input to P07 (theme/a11y, not started).

## What it is

- **Language:** C with GObject; the build uses Meson.
- **License:** LGPL-2.1-or-later.
- **Size:** `gtk/` has about 970 entries; it depends on glib, cairo,
  pango, harfbuzz, fribidi, graphene, gdk-pixbuf, libepoxy and more.
- **Scope:** the GNOME toolkit: widgets, a CSS style engine, a GL or
  Vulkan renderer (GSK), accessibility, input methods.

## Ideas worth taking

- **Measure, then allocate, with minimum and natural sizes** (adopt,
  P01). `gtk/gtkwidget.h`: `measure(orientation, for_size, &min,
  &nat, ...)` then `size_allocate(width, height, baseline)`. Each
  widget reports the least it can work with and what it would like.
  `for_size` gives height-for-width, which wrapped labels need.
  tam-atom's widget class has the same two calls.
- **Natural allocation that changes smoothly** (adopt, P01).
  `gtk/gtksizerequest.c` (`gtk_distribute_natural_allocation`): when
  there is less than natural space, give it out so that as many
  children as possible reach natural size and one pixel more never
  causes a jump. tam-atom's box does the same: first minimums, then
  up to natural, then the rest by expand weight.
- **hexpand / halign naming** (adopt, P01). Clearer than EFL's weight
  numbers: `expand` (bool or weight) and `align` (fill, start, center,
  end). tam-atom uses these names with EFL's arithmetic.
- **Event controllers instead of per-widget handlers** (adopt, P01 in
  simple form). `gtk/gtkeventcontroller*.c`, `gtkgesture*.c`: click,
  drag, key, focus and scroll handling are separate objects attached
  to a widget, so behaviour is shared rather than re-implemented in
  each widget. tam-atom has a small set of shared input helpers
  (press-and-release-inside makes a click, used by button and later
  list rows and chips) rather than full controller objects.
- **Shortcut controllers and triggers** (adopt, P02).
  `gtk/gtkshortcutcontroller.c`, `gtkshortcuttrigger.c`: shortcuts
  have a scope (widget, window). tam-atom's accelerators live on the
  window and run before focused-widget key handling, so Ctrl+1 and
  Escape work wherever focus is (a tam-keys requirement).
- **Style classes** (adopt, P01). `gtk_widget_add_css_class(w,
  "suggested-action")`. A class names intent; the theme decides the
  look. tam-atom: `atom_style(w, "accent")`, looked up in the theme
  with fallback to the widget's base style.
- **List item recycling** (adopt, P02). `gtk/gtklistitemmanager.c`,
  `gtklistview.c`: only rows in view have widgets, and they are bound
  to new model rows as the view scrolls.
- **Popovers** (adopt, P02/P04). `gtk/gtkpopover.c`: a popup anchored
  to a widget with an arrow, on an xdg_popup. tam-atom's dropdown
  and the fred.* bar popups need this.
- **Adwaita's restraint** (consider, P07). The default theme
  (`gtk/theme/Default/`) uses a handful of named colours
  (`accent_bg_color`, `window_bg_color`, `view_bg_color`) and
  generous but consistent spacing. Its high-contrast variant is a
  good model for P07.

## Things to avoid

- **The GObject runtime.** Properties, signals and type registration
  at run time, with reference counting, make lifetimes hard to see.
  tam-atom: a parent owns its children; free the window, free the
  tree.
- **A CSS engine.** Parsing selectors and the cascade is a large and
  slow part of GTK. tam-atom keeps the class idea but resolves style
  from a flat token table.
- **GPU renderer as the default path.** GSK prefers GL or Vulkan;
  the cairo fallback is secondary. tam-atom is software only.
- **The dependency tree.** cairo, pango, harfbuzz, fribidi and glib
  are exactly what tam-atom exists to avoid. Without harfbuzz we do
  simple shaping (Latin, Greek, Cyrillic, symbols); complex scripts
  are an open question in P07.
- **Breaking API between majors.** GTK 3 to 4 removed concepts apps
  relied on. tam-atom freezes its API at 1.0 (P09) and versions it.

## Where to look

- `gtk/gtkwidget.h` (measure and allocate contract),
  `gtk/gtksizerequest.c`
- `gtk/gtkbox.c`, `gtk/gtkboxlayout.c`, `gtk/gtkgridlayout.c`
- `gtk/gtkeventcontroller.c`, `gtk/gtkgestureclick.c`,
  `gtk/gtkshortcutcontroller.c`
- `gtk/gtklistview.c`, `gtk/gtklistitemmanager.c`
- `gtk/gtkpopover.c`
- `gtk/theme/Default/_colors.scss`
