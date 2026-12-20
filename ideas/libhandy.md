# libhandy

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** B desktop/convergent GNOME mobile predecessor.
- **Principal developer:** Purism; GNOME community.
- **Languages:** C GTK3; Vala bindings.
- **License:** LGPL-2.1.
- **Status:** Maintenance superseded by libadwaita.
- **Linux/Wayland:** GTK3 Wayland Phosh (PARTIAL in catalog — see verification note below).
- **Source:** https://gitlab.gnome.org/GNOME/libhandy
- **Homepage/docs:** https://gitlab.gnome.org/GNOME/libhandy

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

libhandy is libadwaita's mobile predecessor (GTK3/Phosh): adaptive containers — leaflet, flap, stackable boxes — now in maintenance, superseded by libadwaita. Catalogued separately for its container patterns.

## Ideas worth taking

- **Adaptive containers (leaflet/flap)** (consider, P08). The same breakpoint pattern as libadwaita, earlier and simpler: container swaps layout by available width. Mine the container taxonomy (when to collapse, animate, or stack) for fred.* window sets.

Catalog ideas for reference: Leaflet/Squeezer adaptive containers; swipe back; keypad; header group.

Catalog relevance to Tamlinux: Adaptive container algorithms isolated study; GTK3 superseded

## Things to avoid

- **Superseded GTK3 stack** (reject). Read patterns only; libadwaita.md carries the current version.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://gitlab.gnome.org/GNOME/libhandy
- Homepage/docs: https://gitlab.gnome.org/GNOME/libhandy
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "libhandy"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL LGPL variant metadata
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
