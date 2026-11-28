# Synthesis: the design tam-atom chose, and where each part came from

Start here. Each topic names the choice, the project it came from, and
the plan that builds it. The per-project files (`efl.md`, `qt.md`,
`gtk.md`, `lvgl.md`, `microui.md`, `tam-last.md`) have the evidence.
EFL, Qt and GTK were read from source at the commits named in their
files (2026-11-28).

## The short version

**EFL's shape and speed, GTK's layout contract, Qt's palette roles,
LVGL's frugality, tam-last's code.** A retained widget tree drawn in
software, damage only, paced by the compositor; small layers stacked
like EFL's libraries; a theme that is data; no runtime object system,
no code generation, no dependencies.

## By topic

| Topic | Choice | From | Plan |
|---|---|---|---|
| Structure | Small layers (loop, draw, font, theme, keys, wl, ui), lower never includes higher; one static archive | EFL's Eina/Ecore/Evas/Edje/Elementary stack | P01 |
| Object model | Plain C structs, a class table of function pointers, opaque handles | rejecting Eo (EFL), GObject (GTK), moc (Qt) | P01 |
| Ownership | Parent owns children; delete unhooks now and frees after the event | EFL's widget parenting, made safe for callbacks | P01 |
| Main loop | One `poll()`; fd watches, timers, deferred jobs that run once before sleeping | Ecore main loop and idle enterers | P01 |
| Rendering | Retained tree, damage rectangles, software only, frame-paced, copy-forward double buffers | Evas render and software engine | P01 |
| Damage list | Fixed array of rectangles merged when cheap, everything when full | LVGL `lv_refr.c` | P01 |
| Layout contract | Minimum and natural size, height for width, then allocate | GTK 4 measure/size_allocate | P01 |
| Space sharing | Minimums, then towards natural evenly (smallest gap first), then by weight | GTK `gtk_distribute_natural_allocation`, EFL box weights, Qt `qGeomCalc` stretch | P01 |
| Hint names | `expand` and `align` (fill, start, center, end) | GTK hexpand/halign naming, EFL weight/align meaning | P01 |
| Creation | Constructor takes the parent and appends; visible at once | simpler than EFL add/pack/show and GTK new/append | P01 |
| Signals | `atom_on(w, SIGNAL, cb, data)`, plain callbacks in order | Qt signals without moc; EFL smart callbacks | P01 |
| Input handling | Press-and-release-inside makes a click, shared by widgets; window keys before focused widget | GTK event and shortcut controllers, kept small | P01, P02 |
| Focus | Tab order is creation order; ring only on keyboard focus; a click does not take focus | Qt focus chain, GTK focus-visible | P01 |
| Directional focus | Arrow keys move focus to the nearest widget that way | EFL `efl_ui_focus_manager_calc.c` | P02 |
| Theme data | INI: palette, metrics, `class.style:state.prop` styles with fallback | EFL colour classes over palette variables; GTK style classes; LVGL states | P01 |
| Palette roles | Styles name roles (`fg`, `muted`, `accent`, `focus`), so variants are palette swaps | Qt `QPalette` roles, Adwaita named colours | P01, P07 |
| Look | Dark, flat, compact, thin borders, small radii, one focus colour | EFL's current Elementary theme, in Tamarack colours | P01 |
| Text | TrueType outlines rasterized at device size, quarter-pixel positions, fallback faces | tam-last's rasterizer; no FreeType | P01 |
| Kerning | GPOS pair adjustment | needed by Noto Sans (no `kern` table) | P02 |
| Lists | Count and fill callback, recycled row widgets | GTK list item manager, Qt model/view | P02 |
| Popups | xdg_popup anchored to a widget | GTK popovers | P02, P04 |
| Forms | Two-column label and field rows | Qt `QFormLayout` | P05 |
| Wrapping rows | A wrap flag on boxes, if chips need it | Qt Quick flexbox (consider) | P05 |
| Motion | Only from frame callbacks, only while moving; off with reduced motion | rejecting EFL's animator thread | P06 |
| Declarative UI | Not now; revisit after the fred.* apps | QML (consider) | after P08 |
| Wayland, fonts, keys | Our own code | tam-last (taken, UPSTREAM.md) | P01, P09 |

## What we refuse, and why

- **A runtime type system** (Eo, GObject) and **code generation** (moc,
  Eolian): they hide control flow and lifetimes.
- **A CSS engine** (GTK) or **a theme language and compiler** (Edje):
  a flat token table does the job.
- **A GPU path as the default** (GTK's GSK, Qt Quick): a dependency for
  no gain on small UIs.
- **Helper daemons and global config services** (efreetd, the Elementary
  config daemon): an app starts nothing behind your back.
- **Immediate mode** (microui): redrawing every frame wastes power.
- **Widgets nobody asked for**: each widget waits for an app that needs
  it.
