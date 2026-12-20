# Lomiri UI Toolkit

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** B desktop/convergent Ubuntu Touch.
- **Principal developer:** Canonical origin; UBports maintainer.
- **Languages:** QML; C++ QtQuick.
- **License:** GPL-3.0 shell; UITK licence not separately verified.
- **Status:** Active Qt6 transition.
- **Linux/Wayland:** Mir/Wayland shell; QtQuick Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://gitlab.com/ubports/development/core/lomiri-ui-toolkit/
- **Homepage/docs:** https://ubports.com/projects/lomiri-3

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **Convergent form factors** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Bottom-edge gestures** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Suru theme** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Staged multitasking heritage** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Form-factor adaptation shell/toolkit co-design; GPL/Qt weight

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://gitlab.com/ubports/development/core/lomiri-ui-toolkit/
- Homepage/docs: https://ubports.com/projects/lomiri-3
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Lomiri UI Toolkit"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL UITK licence
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
