# Garnet

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** F historical influential.
- **Principal developer:** CMU User Interface Software Group.
- **Languages:** Common Lisp.
- **License:** Not verified.
- **Status:** Historical CMU support dropped 1995.
- **Linux/Wayland:** X11/Mac no Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/earl-ducaine/cl-garnet
- **Homepage/docs:** https://garnetlisp.sourceforge.net/

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Constraints as the layout language** (consider, P05 context). Garnet's constraint graphs (with Amulet/DALi) are the formal end of layout: declare relations, solve. tam-atom's measure/allocate is the pragmatic end; constraints return only if forms outgrow boxes.

Catalog ideas for reference: Prototype-instance objects; constraint maintenance; interactive editors toolkit generation.

Catalog relevance to Tamlinux: Constraints layout/tag visibility Lua; power/complexity

## Things to avoid

- **Wayland as catalogued:** X11/Mac no Wayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Research-system weight, dead support** (reject as base).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/earl-ducaine/cl-garnet
- Homepage/docs: https://garnetlisp.sourceforge.net/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Garnet"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL licence unverified
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
