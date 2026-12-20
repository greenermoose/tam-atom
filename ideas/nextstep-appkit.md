# NeXTSTEP AppKit

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** F historical adjacent.
- **Principal developer:** NeXT.
- **Languages:** Objective-C.
- **License:** Proprietary OpenStep/Cocoa ancestor.
- **Status:** Historical Cocoa ancestor.
- **Linux/Wayland:** None GNUstep reimplementation (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Interface Builder live archived objects** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Responder chain** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Delegation** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Services** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Display PostScript** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Services/live inspectable UI strong; dynamic messaging trade-off

## Things to avoid

- **Proprietary terms:** Proprietary OpenStep/Cocoa ancestor — no code reuse is possible on Tamlinux terms.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "NeXTSTEP AppKit"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no source repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
