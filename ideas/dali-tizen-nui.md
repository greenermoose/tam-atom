# DALi / Tizen NUI

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** B desktop/convergent TV/appliance.
- **Principal developer:** Samsung.
- **Languages:** C++ DALi; C# NUI.
- **License:** Apache-2.0.
- **Status:** Active Samsung TVs; GitHub mirror.
- **Linux/Wayland:** Tizen Wayland; desktop Wayland unverified (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/dalihub
- **Homepage/docs:** https://dalihub.github.io/docs/nui-tutorials/setup-ubuntu.html

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **3D scene graph UI** (reject as default). A GPU scene graph contradicts tam-atom's software-only decision (PH01); the underlying concept may still be consider-grade.
- **Actor/constraint animation** (reject as default). A GPU scene graph contradicts tam-atom's software-only decision (PH01); the underlying concept may still be consider-grade.
- **Retained render tree** (reject as default). A GPU scene graph contradicts tam-atom's software-only decision (PH01); the underlying concept may still be consider-grade.
- **C# NUI over C++** (reject as default). A GPU scene graph contradicts tam-atom's software-only decision (PH01); the underlying concept may still be consider-grade.

Catalog relevance to Tamlinux: Constraint/animation scene ideas modest GPU; TV heavy

## Things to avoid

- **Wayland as catalogued:** Tizen Wayland; desktop Wayland unverified — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/dalihub
- Homepage/docs: https://dalihub.github.io/docs/nui-tutorials/setup-ubuntu.html
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "DALi / Tizen NUI"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL repo is org, multiple repos
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
