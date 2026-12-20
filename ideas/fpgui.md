# fpGUI

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** A full retained-mode self-drawn.
- **Principal developer:** Graeme Geldenhuys.
- **Languages:** Object Pascal.
- **License:** Modified LGPL-2.1 static exception; examples GPL-2.
- **Status:** Active 2.x.
- **Linux/Wayland:** X11; no Wayland verified (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/graemeg/fpgui
- **Homepage/docs:** https://fpgui.sourceforge.net/

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

## Ideas worth taking

- **Self-drawn consistent widgets pure Pascal** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **No native toolkit dep** (consider). Idea only — this toolkit's own X11/no-Wayland base conflicts with Wayland-first tam-pane.
- **Designer** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Embedded Linux** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Small self-drawn retained toolkit lean proof; X11/Pascal limits

## Things to avoid

- **Wayland as catalogued:** X11; no Wayland verified — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/graemeg/fpgui
- Homepage/docs: https://fpgui.sourceforge.net/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "fpGUI"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland absence not proven
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
