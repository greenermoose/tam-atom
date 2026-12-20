# Floem

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C fine-grained reactive.
- **Principal developer:** Lapce team.
- **Languages:** Rust.
- **License:** MIT.
- **Status:** Maturing pre-1.0 0.2.
- **Linux/Wayland:** winit Linux; Wayland inferred (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/lapce/floem
- **Homepage/docs:** https://lap.dev/floem/

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Fine-grained signals** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Builder API** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Editor rope integration** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Signals Lua bindings no full rebuild; editor widgets tam-last

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/lapce/floem
- Homepage/docs: https://lap.dev/floem/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Floem"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland not explicit
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
