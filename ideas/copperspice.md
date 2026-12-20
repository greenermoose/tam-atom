# CopperSpice

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** A full retained-mode Qt-derived.
- **Principal developer:** CopperSpice team.
- **Languages:** C++20.
- **License:** LGPL-2.1 libraries; companions BSD-2; CLA.
- **Status:** Active 2.0.
- **Linux/Wayland:** Qt5-derived; Wayland not verified (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/copperspice/copperspice
- **Homepage/docs:** https://www.copperspice.com/docs/cs_overview/about-cs.html

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

## Ideas worth taking

- **Qt Widgets-like API without moc** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Template signals/slots** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Standard C++** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **PepperMill migration** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Removing codegen lesson for Ta/Lua bindings; large framework

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/copperspice/copperspice
- Homepage/docs: https://www.copperspice.com/docs/cs_overview/about-cs.html
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "CopperSpice"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland/principals unverified
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
