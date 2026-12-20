# Qt Widgets (qtbase)

Read from source: `~/Code/cf-toolkits/qtbase` at e0e79f90 (2026-11-28),
shallow clone (clone layout fixed in `sources` 2026-12-20, commit
unchanged). This file is the catalog's Qt Widgets row and keeps the
historic `qt.md` filename so existing links (`plans/P01-foundation.md`)
still resolve. Qt Quick/QML is a separate catalog row with its own
report (`qt-quick.md`), split out 2026-12-20; its flexbox and
declarative-UI notes moved there.

Refreshed 2026-12-20: size policies, palette roles, model/view lists,
focus chain and window accelerators below are built (PH01–PH02);
form layout is the P05 input; label buddies were folded into the P02
entry work. Nothing here recommends adopting Qt code or its
per-module licences (see Things to avoid).

## What it is

- **Language:** C++ with moc (meta-object compiler) and, for Quick, QML
  and JavaScript.
- **License:** LGPL-3.0 / GPL-2.0-or-3.0 / commercial.
- **Size:** qtbase alone is several million lines; Widgets is
  `src/widgets/`, painting `src/gui/painting/`.
- **Scope:** an application framework, not only a toolkit: core
  types, networking, SQL, threads, two GUI stacks (Widgets and Quick).

## Ideas worth taking

- **Size policies: grow, expand, shrink, ignore** (adopt, P01).
  `src/widgets/kernel/qsizepolicy.h` combines four flags into named
  policies (Fixed, Minimum, Preferred, Expanding...). tam-atom keeps
  the idea in a smaller form: every widget has a minimum and a
  natural size, and `expand` says whether it takes spare space.
- **Stretch factors and fair distribution** (adopt, P01).
  `src/widgets/kernel/qlayoutengine.cpp` (`qGeomCalc`) shares spare
  space by stretch and never shrinks a child below its minimum. In
  tam-atom the expand weight is the stretch factor.
- **Palette roles** (adopt, P01). `src/gui/kernel/qpalette.h`:
  Window, WindowText, Base, AlternateBase, Text, Button, ButtonText,
  Highlight, HighlightedText, PlaceholderText, ToolTipBase, Link,
  Accent, each in Active, Inactive and Disabled groups. tam-atom's
  core tokens follow the same roles, so a style class asks for "text
  on base" rather than a hex value; the disabled group becomes a
  `muted` token.
- **Model/view with virtualized item views** (adopt, P02).
  `src/widgets/itemviews/qabstractitemview.cpp`, `qlistview.cpp`:
  the view asks the model for rows it is about to paint, so 10,000
  rows cost what 30 visible rows cost. tam-atom's list takes a row
  count and a "fill row i" callback, and reuses a fixed set of row
  widgets (see gtk.md for recycling).
- **Focus chain and buddies** (adopt, P02). Tab order follows
  creation order unless set; a label can be the "buddy" of an entry,
  so its mnemonic focuses the entry. tam-atom does Tab order in P01
  and label buddies with the entry in P02.
- **QAction and QShortcut** (adopt, P02). One action object (text,
  shortcut, enabled, triggered) shared by a button, a menu item and a
  key binding (`src/widgets/kernel/qaction_widgets.cpp`,
  `qshortcut_widgets.cpp`). tam-atom gets the same with accelerators
  bound to callbacks at window level.
- **Form layout** (adopt, P05). `qformlayout.cpp`: label and field
  pairs aligned in two columns, labels right or left aligned by
  platform. The fred.* settings forms need this.
- **Flexbox and declarative UI** are Qt Quick ideas; see
  `qt-quick.md` (flexbox: consider, P05; QML: consider, after P08).

## Things to avoid

- **moc and code generation.** Signals and slots need a compiler pass;
  tam-atom uses plain C callbacks with a `void *data`.
- **C++ ABI and size.** tam-atom is C17, static, with no runtime.
- **QStyle's indirection.** Styles paint every primitive through a
  virtual class with hundreds of enum values (`QStyle::PE_*`,
  `CE_*`). A widget in tam-atom draws itself from theme tokens; the
  theme changes values, not code.
- **Two GUI stacks.** Widgets and Quick duplicate concepts. tam-atom
  has one.
- **Scene graph on GPU by default.** Qt Quick wants OpenGL, Vulkan or
  similar; the software adaptation is second-class. Not for us.

## Where to look

- `qtbase/src/widgets/kernel/qlayoutengine.cpp` (space distribution),
  `qboxlayout.cpp`, `qgridlayout.cpp`, `qformlayout.cpp`
- `qtbase/src/widgets/kernel/qsizepolicy.h`
- `qtbase/src/gui/kernel/qpalette.h`
- `qtbase/src/widgets/itemviews/qlistview.cpp`
- Qt Quick: see `qt-quick.md`
