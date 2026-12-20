# TouchGFX

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** D embedded boundary STM32.
- **Principal developer:** STMicroelectronics ex-Draupner.
- **Languages:** C++; Designer codegen.
- **License:** ST SLA0048 free STM32.
- **Status:** Active 4.25 docs.
- **Linux/Wayland:** STM32 target; tools partly Linux Designer Windows; no Wayland (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://support.touchgfx.com/4.25/docs/introduction/prerequisites

Tiny/immediate/embedded evidence. Mine for footprint, damage, layout-separation and debug-tooling ideas; judge against tam-atom's retained model and idle-in-poll energy rule.

## Ideas worth taking

- **Partial framebuffer** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **MVP** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Drag-drop Designer** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Small flash/RAM claims** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Boundary partial-framebuffer/MVP only

## Things to avoid

- **Wayland as catalogued:** STM32 target; tools partly Linux Designer Windows; no Wayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://support.touchgfx.com/4.25/docs/introduction/prerequisites
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "TouchGFX"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no public source repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
