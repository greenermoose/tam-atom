# Kirigami

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** B desktop/convergent KDE.
- **Principal developer:** Marco Martin; KDE community.
- **Languages:** QML; C++.
- **License:** Mixed LGPL/GPL/BSD/CC0 per file.
- **Status:** Active Frameworks 6.
- **Linux/Wayland:** Qt Quick Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://invent.kde.org/frameworks/kirigami.git
- **Homepage/docs:** https://api.kde.org/frameworks/kirigami/html/

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

Kirigami is KDE's convergent layer over Qt Quick: PageRow column navigation (phone to desktop), drawers, cards, form layouts, units/theme. QML-shaped; the navigation pattern is the mine.

## Ideas worth taking

- **PageRow column navigation** (consider, P08). Columns that collapse to a stack by width — the KDE twin of libadwaita breakpoints, independent convergence that width-adaptive navigation is a durable pattern. Candidate for fred.* app window sets.
- **Units/theme as tokens** (adopt, principle held). Kirigami's unit scale + theme tokens corroborate tam-atom's metric-from-theme + scale handling (P01).

Catalog ideas for reference: PageRow column navigation phone-desktop; drawers; cards; form layouts; units/theme.

Catalog relevance to Tamlinux: PageRow convergent pattern window sets; QML heavy vs Lua

## Things to avoid

- **QML/Qt Quick weight** (reject as base). GPU scene graph assumptions; see qt-quick.md.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://invent.kde.org/frameworks/kirigami.git
- Homepage/docs: https://api.kde.org/frameworks/kirigami/html/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Kirigami"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL licence mix package metadata
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
