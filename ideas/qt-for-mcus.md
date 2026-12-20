# Qt for MCUs

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** B embedded distinct.
- **Principal developer:** The Qt Company.
- **Languages:** C++; QML subset.
- **License:** TRAP commercial only; no LGPL/GPL — flagged trap in the catalog; verify per component before any redistribution decision (this report is not legal advice).
- **Status:** Active 2.x.
- **Linux/Wayland:** Not Linux desktop; bare-metal/RTOS framebuffer.
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://doc-snapshots.qt.io/qtformcus-2.11/qtul-licensing.html

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **AOT-compiled declarative UI** (consider, model only). Qt for MCUs compiles QML to C++ for tiny framebuffers — the embedded proof that declarative cost can be paid at build time (cf. Slint). No Tamlinux target; cited in the declarative topic as the compile-time pole.

Catalog ideas for reference: QML AOT to C++; tiny RAM/flash; static scene; no JS engine; HAL abstraction.

Catalog relevance to Tamlinux: AOT declarative UI/footprint budgeting lesson; commercial blocks reuse

## Things to avoid

- **Licence trap as catalogued:** TRAP commercial only; no LGPL/GPL — mine ideas only; take no code.
- **Commercial-only licence** (reject). TRAP in catalog: no LGPL/GPL path.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://doc-snapshots.qt.io/qtformcus-2.11/qtul-licensing.html
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Qt for MCUs"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Licence official; no public repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
