# Fresco / Berlin

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** F historical influential.
- **Principal developer:** X Consortium Fresco; Berlin contributors.
- **Languages:** C++ CORBA IDL.
- **License:** Berlin GNU Library GPL 2001 account; Fresco unverified.
- **Status:** Historical abandoned.
- **Linux/Wayland:** None X alternative (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Over-abstraction warning** (reject, standing warning). Fresco/Berlin's CORBA object-everything design died of its own generality — the catalog's clearest 'what not to build' for a small toolkit. Cited in synthesis refusals.

Catalog ideas for reference: Distributed structured graphics; abstract interfaces; modular display server; CORBA scene graph.

Catalog relevance to Tamlinux: Over-abstraction risk CORBA killed momentum protocols small

## Things to avoid

- **Interface-machinery-first design** (reject).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Fresco / Berlin"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no repo verified
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
