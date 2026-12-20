# Allegro Common Graphics

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** F historical commercial.
- **Principal developer:** Franz Inc..
- **Languages:** Common Lisp.
- **License:** Proprietary free version.
- **Status:** Active CG/JS browser IDE.
- **Linux/Wayland:** GTK/X11 historically browser CG/JS; Wayland unverified (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://franz.com/products/allegro-common-lisp/acl_ide.lhtml

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **IDE/toolkit co-designed** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Web-hosted Common Graphics** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Lisp GUI surviving browser; Tamlinux native primary

## Things to avoid

- **Proprietary terms:** Proprietary free version — no code reuse is possible on Tamlinux terms.
- **Wayland as catalogued:** GTK/X11 historically browser CG/JS; Wayland unverified — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://franz.com/products/allegro-common-lisp/acl_ide.lhtml
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Allegro Common Graphics"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
