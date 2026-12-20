# Nana C++ Library

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** A full retained-mode.
- **Principal developer:** Jin Hao (cnjinhao); Ariel Vina Rodriguez.
- **Languages:** C++17.
- **License:** Boost Software License 1.0.
- **Status:** 1.7.4 stable 2020; 1.8 beta.
- **Linux/Wayland:** X11 historically; no Wayland verified (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/cnjinhao/nana
- **Homepage/docs:** https://github.com/cnjinhao/nana

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

## Ideas worth taking

- **Std-like modern C++ API** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Place layout division strings** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Drawing abstraction** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Static linking** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Layout-string/small API ideas; stalled/X11 risk

## Things to avoid

- **Wayland as catalogued:** X11 historically; no Wayland verified — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/cnjinhao/nana
- Homepage/docs: https://github.com/cnjinhao/nana
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Nana C++ Library"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland absence not proven
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
