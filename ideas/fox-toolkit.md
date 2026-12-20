# FOX Toolkit

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** A full retained-mode.
- **Principal developer:** Jeroen van der Zijp.
- **Languages:** C++.
- **License:** LGPL with addendum static-relink exemption; attribution required.
- **Status:** Slow/maintenance 1.6/1.7.
- **Linux/Wayland:** No native Wayland verified; X11/Windows (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** http://www.fox-toolkit.org/license.html

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

## Ideas worth taking

- **Self-drawn widgets** (consider). Idea only — this toolkit's own X11/no-Wayland base conflicts with Wayland-first tam-pane.
- **Message maps** (consider). Idea only — this toolkit's own X11/no-Wayland base conflicts with Wayland-first tam-pane.
- **FXDC** (consider). Idea only — this toolkit's own X11/no-Wayland base conflicts with Wayland-first tam-pane.
- **Data targets widget-variable binding** (consider). Idea only — this toolkit's own X11/no-Wayland base conflicts with Wayland-first tam-pane.
- **Small deps** (consider). Idea only — this toolkit's own X11/no-Wayland base conflicts with Wayland-first tam-pane.

Catalog relevance to Tamlinux: Data-target binding and lean controls; X11 conflicts Wayland-first

## Things to avoid

- **Wayland as catalogued:** No native Wayland verified; X11/Windows — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: http://www.fox-toolkit.org/license.html
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "FOX Toolkit"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no public repo verified; tarball distribution; licence official site
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
