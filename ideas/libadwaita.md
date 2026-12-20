# libadwaita

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** B desktop/convergent GNOME.
- **Principal developer:** GNOME Project; from Purism libhandy.
- **Languages:** C GObject; CSS.
- **License:** LGPL-2.1-or-later.
- **Status:** Active 1.x.
- **Linux/Wayland:** GTK4 Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://gitlab.gnome.org/GNOME/libadwaita.git
- **Homepage/docs:** https://gnome.pages.gitlab.gnome.org/libadwaita/doc/1.5/build-howto.html

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

libadwaita is GNOME's adaptive layer over GTK4: breakpoints that collapse sidebars to navigation stacks, header bars, toasts/dialogs, dark/light style management — the HIG encoded as widgets. LGPL-2.1-or-later, Wayland-native via GTK4.

## Ideas worth taking

- **Adaptive breakpoints as data/rules** (consider, P08). Sidebar-to-stack collapse by width is the catalog's clearest small-screen pattern; expressed as tam-atom box rules it could serve fred.* apps on old laptops. The rule shape is the mine, not the widgets.
- **Named colour tokens + style manager** (adopt, built in P01/P07 form). accent/window/view bg tokens corroborate tam-atom's palette roles; live dark/light switching is P07's brief.
- **Toasts/dialogs as toolkit primitives** (consider, P05). Short-lived notification surfaces as first-class widgets; tam-atom has dialogs (P02) but no toast — a P05 candidate if a fred.* app needs one.

Catalog ideas for reference: Adaptive breakpoints sidebar to nav stack; header bars; toasts/dialogs; dark/light style manager; HIG as widgets.

Catalog relevance to Tamlinux: Breakpoint rules small screens; GNOME lock-in/GTK weight

## Things to avoid

- **GNOME lock-in and GTK weight** (reject as base). libadwaita apps look like GNOME apps; tam-atom's Tamarack look is its own (arch/look.md).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://gitlab.gnome.org/GNOME/libadwaita.git
- Homepage/docs: https://gnome.pages.gitlab.gnome.org/libadwaita/doc/1.5/build-howto.html
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "libadwaita"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): Adaptive details partial
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
