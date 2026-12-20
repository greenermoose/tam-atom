# GNUstep

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** A full retained-mode.
- **Principal developer:** Free Software Foundation/GNUstep community.
- **Languages:** Objective-C.
- **License:** Libraries LGPL; apps/tools GPL.
- **Status:** Active slow.
- **Linux/Wayland:** Wayland backend initial in gnustep-back; Cairo/X11 (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/gnustep/libs-base
- **Homepage/docs:** https://www.gnustep.org/

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

## Ideas worth taking

- **OpenStep/Cocoa model** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Nib/gorm files** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Backend split GUI vs windowing** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Services** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Backend split mirrors Ta vs tam-pane; ObjC weight

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/gnustep/libs-base
- Homepage/docs: https://www.gnustep.org/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "GNUstep"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL repo is libs-base component
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
