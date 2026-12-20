# Amulet

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** F historical influential.
- **Principal developer:** CMU Brad Myers group.
- **Languages:** C++.
- **License:** Public domain code manual; docs copyrighted.
- **Status:** Historical research.
- **Linux/Wayland:** X11/Windows/Mac no Wayland (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** http://www.cs.cmu.edu/~amulet

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Undo as a toolkit primitive** (consider, P02-adjacent). Amulet's undo model is the catalogued reminder that entry widgets need an undo story (tam-atom's atom_entry_insert carries undo, 0.4.14); Amulet is the reference if undo must generalise.

Catalog ideas for reference: Garnet C++ open architecture constraints undo input/output replaceable internals.

Catalog relevance to Tamlinux: Undo toolkit primitive open internals steal conceptually

## Things to avoid

- **Wayland as catalogued:** X11/Windows/Mac no Wayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Historical research scope** (reject as base).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: http://www.cs.cmu.edu/~amulet
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Amulet"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no modern repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
