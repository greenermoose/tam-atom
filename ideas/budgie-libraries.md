# Budgie libraries

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** B desktop/convergent Budgie.
- **Principal developer:** Ikey Doherty founder; Buddies of Budgie.
- **Languages:** Vala; C.
- **License:** Libraries LGPL-2.1; binaries GPL-2.0; backgrounds CC0.
- **Status:** Active 10.x Wayland transition.
- **Linux/Wayland:** GTK3 layer-shell; full Wayland evolving (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/BuddiesOfBudgie/budgie-desktop
- **Homepage/docs:** https://github.com/BuddiesOfBudgie/budgie-desktop

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **Raven sidebar** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Panel applet plugin API** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Split licence for third-party applets** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Applet API+split licence tam-pane panels; GTK/Vala

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/BuddiesOfBudgie/budgie-desktop
- Homepage/docs: https://github.com/BuddiesOfBudgie/budgie-desktop
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Budgie libraries"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL licence summaries
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
