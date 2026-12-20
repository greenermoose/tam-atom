# Sailfish Silica

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** B desktop/convergent mobile proprietary.
- **Principal developer:** Jolla.
- **Languages:** QML; C++.
- **License:** TRAP proprietary Silica; QML parts historically BSD, C++ closed — flagged trap in the catalog; verify per component before any redistribution decision (this report is not legal advice).
- **Status:** Active Sailfish OS 5.x.
- **Linux/Wayland:** Wayland QtQuick environment (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://docs.sailfishos.org/Develop/Apps/

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **Covers (live app tiles) and pulley menus** (consider, P08 window-set context). Silica's app-cover live tiles are the mobile instance of the window-set/launcher pattern tam-dock serves on desktop; pulley (pull-down) menus are a gesture-vocabulary reference. Proprietary — ideas only, no code.

Catalog ideas for reference: Pulley menus; app covers live tiles; ambience theming; gesture page stack.

Catalog relevance to Tamlinux: Covers/pulley ideas window sets; proprietary blocks reuse

## Things to avoid

- **Licence trap as catalogued:** TRAP proprietary Silica; QML parts historically BSD, C++ closed — mine ideas only; take no code.
- **Proprietary terms:** TRAP proprietary Silica; QML parts historically BSD, C++ closed — no code reuse is possible on Tamlinux terms.
- **Proprietary Silica** (reject for reuse). Catalogued TRAP: QML parts historically BSD, C++ closed.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://docs.sailfishos.org/Develop/Apps/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Sailfish Silica"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no public Silica repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
