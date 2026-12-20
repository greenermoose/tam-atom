# emWin

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** D embedded boundary proprietary.
- **Principal developer:** SEGGER.
- **Languages:** C.
- **License:** Proprietary free binary some vendor MCUs paid source.
- **Status:** Active.
- **Linux/Wayland:** MCU/RTOS; Linux/Wayland not primary (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://www.segger.com/news/renesas-electronics-and-segger-collaborate-to-support-customers-with-emwin-gui-for-rx65nrx651-mcus/

Tiny/immediate/embedded evidence. Mine for footprint, damage, layout-separation and debug-tooling ideas; judge against tam-atom's retained model and idle-in-poll energy rule.

## Ideas worth taking

- **Window manager/widgets** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Memory devices** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **AppWizard designer** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Simulator** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Boundary industrial HMI completeness vs licence/silicon

## Things to avoid

- **Proprietary terms:** Proprietary free binary some vendor MCUs paid source — no code reuse is possible on Tamlinux terms.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://www.segger.com/news/renesas-electronics-and-segger-collaborate-to-support-customers-with-emwin-gui-for-rx65nrx651-mcus/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "emWin"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no public repo vendor sources
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
