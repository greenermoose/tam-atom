# Plan 9 libdraw

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** F historical adjacent non-Linux.
- **Principal developer:** Bell Labs; Plan 9 Foundation/9front.
- **Languages:** C.
- **License:** MIT Plan 9 distribution.
- **Status:** Historical living forks.
- **Linux/Wayland:** rio/devdraw not Wayland (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** http://9p.io/plan9/

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Radical minimalism of the drawing seam** (adopt, principle held). libdraw/rio is the discipline reference: one tiny draw API, everything else composited from it. tam-atom's atom_draw layer is the same bet at widget scale.

Catalog ideas for reference: Everything-is-file graphics; Image rectangle replication/clipping; tiny draw API; plumber namespaces.

Catalog relevance to Tamlinux: Minimal C graphics file-like control composition widget bloat avoidance

## Things to avoid

- **Non-Linux, non-Wayland scope** (reject as base). Influence only, alongside Arcan.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: http://9p.io/plan9/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Plan 9 libdraw"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL source tree not single git repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
