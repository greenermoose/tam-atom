# Qt Quick / QML (qtdeclarative)

Read from source: `~/Code/cf-toolkits/qtdeclarative` at 2bbc5050
(2026-11-28), shallow clone (clone layout fixed in `sources`
2026-12-20, commit unchanged). Split from `qt.md` 2026-12-20: this is
the catalog's Qt Quick row, a different idea-carrier from Qt Widgets
(`qt.md`).

## What it is

- **Language:** C++ core; QML and JavaScript for the UI description.
- **License:** generally LGPL-3.0 or commercial; Quick 3D, Timeline
  and the QML Compiler are GPL-3.0-only or commercial. Per-module —
  "Qt is LGPL" is not a safe sentence without naming the module.
- **Size:** qtdeclarative is one of the larger Qt modules; the scene
  graph renderer assumes a GPU (OpenGL/Vulkan-class) by default.
- **Scope:** declarative retained scene-graph UI: QML documents,
  property bindings, states and transitions, anchors and layouts,
  JavaScript logic in the document.

## Ideas worth taking

- **Flexbox layouts** (consider, P05).
  `src/quicklayouts/qquickflexboxlayout*.cpp`: wrapping rows for
  chips and filter bars. Our box plus a wrap flag may be enough until
  fred.* filter bars say otherwise (same verdict LVGL's flex/grid
  gets in `lvgl.md`).
- **Declarative UI as data** (consider, after P08). Describing a
  window as a tree in a text file is pleasant for small apps. It
  needs a parser and bindings — a lot of code in C, and the scripting
  seam would be Lua, not JavaScript. Revisit only after P08 shows
  whether code-first apps are tedious. The binding/state idea also
  appears in the catalog's Slint, Avalonia and Kivy rows; judge them
  together, not Qt alone.
- **States and transitions as first-class** (consider, P06). Named
  visual states with animated transitions map to P06's restrained,
  frame-callback motion — as a concept, not QML's engine.
- **Anchors** (consider, noted). Anchor-to-sibling positioning is an
  alternative to box packing for overlays; tam-atom's popups (P04,
  built) took the GTK popover route instead. No action unless a
  widget proves box packing awkward.

## Things to avoid

- **A GPU scene graph as the default.** Qt Quick wants OpenGL,
  Vulkan or similar; the software adaptation is second-class.
  tam-atom is software-only by decision (PH01).
- **JavaScript in the UI document.** Tamlinux's scripting seam is
  Lua 5.5 written 5.4-compatible; a JS-shaped document language
  would be a second language to maintain.
- **moc/QML code generation and the C++ ABI.** Plain C callbacks in
  tam-atom; see `qt.md`.
- **Licence complexity.** Several Quick-adjacent modules are
  GPL-3.0-only/commercial; redistribution terms must be checked per
  module. Idea-mining only — take no code.

## Where to look

- `qtdeclarative/src/quicklayouts/` (flexbox)
- `qtdeclarative/src/quick/` (scene graph, items, states)
- Catalog: `linux-graphical-toolkits-2026-12-19.csv` row "Qt Quick / QML"
