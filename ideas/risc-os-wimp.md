# RISC OS Wimp

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** F historical adjacent.
- **Principal developer:** Acorn; RISC OS Open.
- **Languages:** ARM assembly; C.
- **License:** Apache-2.0 RISC OS 5.
- **Status:** Active niche OS.
- **Linux/Wayland:** Own WindowManager (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://www.riscosopen.org/news/articles/2018/10/22/risc-os-is-open-for-business

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Icon bar** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Select/Menu/Adjust** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Context menus** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Dynamic focus** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Drag-drop save** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Icon bar Adjust semantics tam-pane; cooperative model no

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://www.riscosopen.org/news/articles/2018/10/22/risc-os-is-open-for-business
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "RISC OS Wimp"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL many ROOL repos no single repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
