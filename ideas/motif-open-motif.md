# Motif / Open Motif

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** F historical influential.
- **Principal developer:** Open Software Foundation/Open Group/ICS.
- **Languages:** C Xt.
- **License:** LGPL-2.1-or-later from 2.3.4; earlier restrictive/proprietary.
- **Status:** Legacy maintained.
- **Linux/Wayland:** X11 XWayland.
- **Source:** https://sf.net/p/motif/code/

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Standard Unix look** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **UIL resource language** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **MWM** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Xt widget classing** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: UIL/resource separation consistent HIG; Xt model not copy

## Things to avoid

- **Proprietary terms:** LGPL-2.1-or-later from 2.3.4; earlier restrictive/proprietary — no code reuse is possible on Tamlinux terms.
- **Wayland as catalogued:** X11 XWayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://sf.net/p/motif/code/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Motif / Open Motif"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Licence history/repo verified
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
