# Synthesis: the design tam-atom chose, and where each part came from

Start here. Each topic names the choice, the project it came from, and
the plan that builds it. The per-project files have the evidence
(tiers: source-read incumbents, catalog-deep standouts, and starter/
catalog notes for the long tail — each file says which).

Coverage: the 139 toolkit/idea rows (categories A–F) of
`linux-graphical-toolkits-2026-12-19.csv`, reported one file per row
in this directory (2026-12-20), plus the boundary explainer `egl.md`
and our own `tam-last.md`. Incumbents (EFL, Qt Widgets, Qt Quick,
GTK 4, LVGL, microui) were read from source at the commits named in
their files (2026-11-28); the rest were compiled from the catalog's
2026-12-19 primary-source research with PARTIAL flags preserved.
Status below is at tam-atom 0.6.3 (PH01–PH03 done, PH04 mostly built;
P05–P09 planned). Verdicts in the per-toolkit files are
recommendations for Fred, not recorded decisions.

## The short version

**EFL's shape and speed, GTK's layout contract, Qt's palette roles,
LVGL's frugality, tam-last's code.** A retained widget tree drawn in
software, damage only, paced by the compositor; small layers stacked
like EFL's libraries; a theme that is data; no runtime object system,
no code generation, no dependencies. The 139-toolkit pass changed no
built choice. It added three live proposals needing Fred (a
Clay-like layout core under the retained tree, typed presentations
for Tamlinux output, and a damage-gated immediate-mode debug
overlay), confirmed the accessibility/IME floor as P07's first job,
and closed the web-embedding question as "not the core" (WPE vs
WebKitGTK vs none stays open only if web content is ever hosted).

## By topic

| Topic | Choice | From | Plan |
|---|---|---|---|
| Structure | Small layers (loop, draw, font, theme, keys, wl, ui), lower never includes higher; one static archive | EFL's Eina/Ecore/Evas/Edje/Elementary stack | P01 (built) |
| Loop implementation | libtam's `tam_loop`; `atom_loop_*` are thin wrappers | libtam migration (0.4.9) | built |
| Object model | Plain C structs, a class table of function pointers, opaque handles | rejecting Eo (EFL), GObject (GTK), moc (Qt) | P01 (built) |
| Ownership | Parent owns children; delete unhooks now and frees after the event | EFL's widget parenting, made safe for callbacks | P01 (built) |
| Main loop | One `poll()`; fd watches, timers, deferred jobs that run once before sleeping | Ecore main loop and idle enterers | P01 (built) |
| Rendering | Retained tree, damage rectangles, software only, frame-paced, copy-forward double buffers | Evas render and software engine | P01 (built) |
| Damage list | Fixed array of rectangles merged when cheap, everything when full | LVGL `lv_refr.c`; Notcurses plane diffing (same discipline) | P01 (built) |
| Draw seam | Record `atom_draw` calls as a list for exact draw tests/screenshots (testing first, not a rendering switch) | Gio op-list, Dear ImGui draw list, microui commands | consider (testing) |
| Layout contract | Minimum and natural size, height for width, then allocate | GTK 4 measure/size_allocate | P01 (built) |
| Space sharing | Minimums, then towards natural evenly (smallest gap first), then by weight | GTK `gtk_distribute_natural_allocation`, EFL box weights, Qt `qGeomCalc` stretch | P01 (built) |
| Glue vocabulary | Boxes-and-glue naming corroborated independently | IUP (`iup.md`) | consider, P05 only if boxes strain |
| Layout-core separation | Small arena layout engine under Lua-declared trees, rendering/damage stay ours | Clay (`clay.md`) | proposal — Fred's open question, no plan yet |
| Hint names | `expand` and `align` (fill, start, center, end) | GTK hexpand/halign naming, EFL weight/align meaning | P01 (built) |
| Creation | Constructor takes the parent and appends; visible at once | simpler than EFL add/pack/show and GTK new/append | P01 (built) |
| Signals | `atom_on(w, SIGNAL, cb, data)`, plain callbacks in order | Qt signals without moc; EFL smart callbacks | P01 (built) |
| Actions | One command, many triggers: window accelerators before focused-widget keys | Qt QAction/QShortcut, GTK shortcut controllers, GPUI actions | P02 (built) |
| Input handling | Press-and-release-inside makes a click, shared by widgets; window keys before focused widget | GTK event and shortcut controllers, kept small | P01, P02 (built) |
| Focus | Tab order is creation order; ring only on keyboard focus; a click does not take focus | Qt focus chain, GTK focus-visible | P01 (built) |
| Directional focus | Arrow keys move focus to the nearest widget that way | EFL `efl_ui_focus_manager_calc.c` | P02 (built) |
| Theme data | INI: palette, metrics, `class.style:state.prop` styles with fallback | EFL colour classes over palette variables; GTK style classes; LVGL states | P01 (built) |
| Palette roles | Styles name roles (`fg`, `muted`, `accent`, `focus`), so variants are palette swaps | Qt `QPalette` roles, Adwaita named colours | P01, P07 |
| Skin from platform theme | Live theme following is P07's brief; Chameleon/Adwaita corroborate deriving paint from theme tokens | Ultimate++ (`ultimatepp.md`), libadwaita | P07 (planned) |
| Look | Dark, flat, compact, thin borders, small radii, one focus colour | EFL's current Elementary theme, in Tamarack colours | P01 (built) |
| Text | TrueType outlines rasterized at device size, quarter-pixel positions, fallback faces | tam-last's rasterizer; no FreeType | P01 (built) |
| Kerning | GPOS pair adjustment | needed by Noto Sans (no `kern` table) | P02 (built) |
| Text editing floor | Undoable insertion exists; generalise only on need | Amulet's undo-as-primitive (`amulet.md`) | P02 (built, partial) |
| Accessibility + IME floor | Decide the AT path (AccessKit→AT-SPI is the cheap route) and keep text-input-v3 from the first widget; retrofitting is where custom toolkits die | GTK/Qt native trees; AccessKit G-row cited in `gtk.md`/`qt.md` | P07 (planned) — floor, not feature |
| Lists | Count and fill callback, recycled row widgets | GTK list item manager, Qt model/view | P02 (built) |
| Popups | xdg_popup anchored to a widget | GTK popovers | P02, P04 (built) |
| Canvas escape hatch | Custom draw + input callback surface | Tk canvas, libui-ng area, FLTK | P04 (built early), P06 |
| Forms | Two-column label and field rows | Qt `QFormLayout` | P05 (planned) |
| Wrapping rows | A wrap flag on boxes, if chips need it | Qt Quick flexbox, LVGL flex/grid | P05 (consider) |
| Controls | Check/switch/radios/chips/slider/meters/calendar as fred.* apps need them | fred.* QML census (P05 plan) | P05 (planned) |
| Motion | Only from frame callbacks, only while moving; off with reduced motion | rejecting EFL's animator thread | P06 (planned) |
| State models | Retained tree for real apps (text, IME, a11y live there); MVU/immediate are counter-models, consciously not taken for apps | Iced/libcosmic Elm (`iced.md`, `libcosmic.md`), egui/Dear ImGui/DVUI immediate | retained (built); overlay = proposal below |
| Immediate overlay | Damage-gated immediate mode for debug/tool panels only, idle cost still zero | egui, Dear ImGui, Nuklear, DVUI (low-framerate) | proposal — Fred's open question 1 |
| Declarative UI | Not now; revisit after the fred.* apps. If revisited, compile-don't-interpret and Lua-not-JS are the constraints | QML (`qt-quick.md`), Slint compiled DSL (`slint.md`), Qt for MCUs AOT (`qt-for-mcus.md`), IUP LED (`iup.md`) | after P08 (consider) |
| Script-first widgets | Lua declaration layer is precedented (Tk) and shaped (IUP attributes, Morphic prototypes); no prototype exists | Tk (`tk.md`), IUP (`iup.md`), Morphic/Self (`morphic-squeak.md`, `self.md`) | proposal with layout-core separation |
| Data binding | Observable-data family (ValueTree, model/view) only if a Lua layer ever needs shared state | JUCE (`juce.md`), Qt model/view | consider, no home yet |
| Presentations | Typed clickable output objects for tam-last/file/tag views — output remembers what it is | CLIM (`clim-mcclim.md`) | proposal — leading historical prototype candidate |
| Adaptive containers | Width breakpoints: sidebar collapses to stack/PageRow by available width | libadwaita/libhandy (`libadwaita.md`), Kirigami PageRow (`kirigami.md`) | consider, P08 |
| Window-set patterns | Live covers/launcher tiles and pull gestures as pattern references | Sailfish Silica (`sailfish-silica.md`, proprietary) | consider, P08 context |
| Live inspection | Inspect-and-tweak the desktop itself, capability-bounded | Morphic/Makepad (`morphic-squeak.md`); NeWS warning (`news.md`) | proposal, bounded only |
| Testing | Offscreen windows now; scripted-input deterministic driver if tests grow | Fyne headless driver (`fyne.md`), GPUI executor (`gpui.md`) | consider (testing) |
| Web embedding | Nothing in the core. If ever hosted: WPE (embedder-controlled) vs WebKitGTK vs Tauri, judged once | `wpe-webkit.md`, `tauri.md`, `electron.md` | open — Fred's question 3 |
| Boundary glue | Keep EGL/Mesa/libglvnd/GBM boring; tam-atom uses none of it (software/shm) | EGL (`egl.md`) | standing |
| Wayland, fonts, keys | Our own code | tam-last (taken, UPSTREAM.md) | P01, P09 |

## What we refuse, and why

- **A runtime type system** (Eo, GObject) and **code generation** (moc,
  Eolian): they hide control flow and lifetimes.
- **A CSS engine** (GTK) or **a theme language and compiler** (Edje),
  and **a DOM/document model** (RmlUi, web-as-toolkit): a flat token
  table does the job; a cascade is a second system to feed.
- **A GPU path as the default** (GTK's GSK, Qt Quick, GPUI, wgpu
  toolkits): a dependency for no gain on small UIs, and a risk on
  the oldest GPUs Tamlinux targets.
- **Helper daemons and global config services** (efreetd, the Elementary
  config daemon): an app starts nothing behind your back.
- **Immediate mode for desktop apps** (microui, egui, Dear ImGui as
  app models): redrawing/rebuilding every frame wastes power and
  loses retained text, IME and accessibility state. (A damage-gated
  debug overlay is the open proposal above, not this refusal.)
- **Unbounded live scripting in the display** (NeWS): Lua at the
  tam-pane boundary must be capability-bounded or it is remote code
  execution by design.
- **Over-abstraction first** (Fresco/Berlin): interface machinery
  before widgets is how small toolkits die.
- **Per-module licence traps as a base** (Qt modules, Slint, JUCE,
  proprietary embedded/game toolkits): mine the idea, take no code;
  verify per component before any redistribution decision.
- **Widgets nobody asked for**: each widget waits for an app that needs
  it.

## Open questions carried forward (Fred's, from the 2026-12-19 pass)

1. Retained tree plus an immediate-mode overlay mode, or
   immediate-first with retained text/accessibility islands?
2. Clay-like layout-only C core under Lua declarations, or layout
   entirely in Lua (or entirely in C boxes, as now)?
3. How much web content must Tamlinux host natively — WPE embedder,
   WebKitGTK dependency, browser-as-GUI, or none?
4. Which historical idea to prototype first: CLIM presentations,
   OPEN LOOK pushpins/Adjust, Silica covers, or Morphic live
   inspection?
5. Any category to deepen next (text/IME/accessibility, embedded
   designers/codegen), or names expected that are missing?
