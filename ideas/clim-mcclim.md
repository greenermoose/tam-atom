# CLIM / McCLIM

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** F historical influential.
- **Principal developer:** Lisp vendors/Symbolics; McCLIM community.
- **Languages:** Common Lisp.
- **License:** McCLIM LGPL; commercial proprietary.
- **Status:** McCLIM active niche.
- **Linux/Wayland:** CLX/X11 Broadway prototype; native Wayland unverified (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://common-lisp.net/project/mcclim/

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

CLIM (McCLIM is the free implementation) is the Lisp Common Lisp Interface Manager: presentations — typed, clickable output objects that remember what they are — plus command tables and panes. The research doc calls it the single most Tamlinux-shaped historical idea.

## Ideas worth taking

- **Presentations: output that remembers what it is** (consider, prototype candidate — synthesis proposal 3). In tam-last, file and tag views, printed output could carry its referent (file, tag, line) so clicking/acting needs no re-parsing. No Tamlinux code does this today; it is the leading historical prototype candidate (research open question 4).
- **Command tables / accept-as gestures** (consider). CLIM's gesture-to-command dispatch is kin to tam-atom's accelerators (P02) generalised; noted, no action.

Catalog ideas for reference: Presentations output typed mouse-sensitive; command tables; incremental redisplay; Listener.

Catalog relevance to Tamlinux: Presentations killer idea terminal/file/tag typed clickable Tamlinux

## Things to avoid

- **Proprietary terms:** McCLIM LGPL; commercial proprietary — no code reuse is possible on Tamlinux terms.
- **Wayland as catalogued:** CLX/X11 Broadway prototype; native Wayland unverified — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Lisp-machine weight and X11-only McCLIM** (reject as base). Idea-sized idea, research-sized system.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://common-lisp.net/project/mcclim/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "CLIM / McCLIM"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL repo URL not verbatim
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
