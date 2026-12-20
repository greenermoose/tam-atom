# Lazarus LCL

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** A full retained-mode native-wrapper RAD.
- **Principal developer:** Lazarus/Free Pascal community.
- **Languages:** Object Pascal.
- **License:** Modified LGPL static exception; IDE GPL-2.
- **Status:** Active 4.x.
- **Linux/Wayland:** GTK/Qt widgetsets Wayland; experimental custom Wayland widgetset reported.
- **Source:** https://gitlab.com/freepascal.org/lazarus/lazarus
- **Homepage/docs:** https://www.lazarus-ide.org

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

Lazarus LCL is the widgetset-abstraction standout: one Pascal API over many native widgetsets (GTK, Qt, Win32, Cocoa, custom), forms streamed from .lfm data. Pascal, not Lua — the architecture is the mine, not the code.

## Ideas worth taking

- **Widgetset/backend split** (consider, architecture). LCL's widgetset interface separates the widget API from the platform in a way tam-atom's layers (wl/font/keys below, ui above) already mirror. Useful vocabulary if a second backend (headless/offscreen already exists) is ever formalized.
- **Streamed form data (.lfm)** (consider, after P08). Forms as data files loaded at runtime — the heavyweight cousin of IUP's LED and GtkBuilder; relevant only if code-first apps prove tedious in P08.
- **Data-aware controls** (reject for tam-atom). Database-bound controls serve RAD business apps, not tamlinux's small local tools.

Catalog ideas for reference: Widgetset abstraction many backends; form designer streaming .lfm; data-aware controls; cross-compile.

Catalog relevance to Tamlinux: Widgetset split/streamed forms strong Ta ideas; Pascal not Lua

## Things to avoid

- **Pascal RAD weight and widgetset sprawl** (reject). tam-atom has one target (Wayland/tam-pane) by decision; abstraction for six backends is cost without a customer.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://gitlab.com/freepascal.org/lazarus/lazarus
- Homepage/docs: https://www.lazarus-ide.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Lazarus LCL"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Repo verified coordinator search; Wayland widgetset forum alpha
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
