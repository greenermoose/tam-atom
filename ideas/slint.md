# Slint

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C declarative DSL/reactive.
- **Principal developer:** SixtyFPS GmbH.
- **Languages:** Rust core; .slint DSL; Rust/C++/JS/Python APIs.
- **License:** TRAP GPL-3.0-only OR royalty-free proprietary desktop/mobile/web attribution embedded excluded OR paid commercial — flagged trap in the catalog; verify per component before any redistribution decision (this report is not legal advice).
- **Status:** Active 1.x.
- **Linux/Wayland:** winit Wayland/X11; Qt; linuxkms/DRM.
- **Source:** https://github.com/slint-ui/slint
- **Homepage/docs:** https://slint.rs

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

Slint is a compiled declarative DSL (.slint) from embedded to desktop: the document compiles away (no runtime parser), with AOT codegen flickering at Qt-for-MCUs' problem from the other direction. Tri-licence: GPL-3.0-only OR royalty-free (attribution, embedded excluded) OR commercial — a catalogued trap.

## Ideas worth taking

- **Compiled declarative DSL** (consider, after P08). Slint is the serious version of the declarative question: compile the document, keep types, no JS. If P08 shows code-first tam-atom apps are tedious, Slint's model (compile, don't interpret) is the shape to study — implemented in Lua tables or a small C DSL, not adopted.
- **Embedded-to-desktop one language** (consider, principle). One UI language from MCU to desktop shows declarative cost is front-loaded in the compiler, which Slint pays so apps don't. Note: tam-atom has no embedded target; the lesson is about where complexity lives.

Catalog ideas for reference: Compiled declarative markup; bindings; live preview/LSP; desktop to MCU; Platform/WindowAdapter seam.

Catalog relevance to Tamlinux: Closest model Lua declarative UI for Ta; linuxkms lean; licence explicit

## Things to avoid

- **Licence trap as catalogued:** TRAP GPL-3.0-only OR royalty-free proprietary desktop/mobile/web attribution embedded excluded OR paid commercial — mine ideas only; take no code.
- **Proprietary terms:** TRAP GPL-3.0-only OR royalty-free proprietary desktop/mobile/web attribution embedded excluded OR paid commercial — no code reuse is possible on Tamlinux terms.
- **Tri-licence trap** (reject for adoption). GPL-3.0-or-royalty-free-or-commercial with embedded exclusions is exactly the per-component redistribution risk the research doc warns about. Mine the model, take no code.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/slint-ui/slint
- Homepage/docs: https://slint.rs
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Slint"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo/FAQ; not run-tested
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
