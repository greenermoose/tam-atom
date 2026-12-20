# MeeGo Touch Framework

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** B desktop/convergent historic.
- **Principal developer:** Nokia Direct UI team.
- **Languages:** C++ Qt Graphics View.
- **License:** LGPL-2.1 library; swipe/compositor proprietary.
- **Status:** Dead after MeeGo cancellation.
- **Linux/Wayland:** X11 mcompositor; no Wayland (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **Scene-graph touch widgets** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Linear layout policies** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Theme daemon** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Swipe UI** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Locale framework** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Touch layout historical study; dead incomplete

## Things to avoid

- **Proprietary terms:** LGPL-2.1 library; swipe/compositor proprietary — no code reuse is possible on Tamlinux terms.
- **Wayland as catalogued:** X11 mcompositor; no Wayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "MeeGo Touch Framework"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL original repo defunct, no repo URL
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
