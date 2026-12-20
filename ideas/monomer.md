# Monomer

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C Elm native Haskell.
- **Principal developer:** Francisco Vallarino.
- **Languages:** Haskell SDL2/OpenGL/NanoVG.
- **License:** BSD-3-Clause.
- **Status:** Active low activity 1.6.
- **Linux/Wayland:** SDL2 Wayland depends build (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/fjvallarino/monomer
- **Homepage/docs:** https://github.com/fjvallarino/monomer#readme

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Elm Haskell** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Renderer seam record of functions** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Lenses model** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Backend-as-value Lua tables functions Ta; Haskell runtime not lean

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/fjvallarino/monomer
- Homepage/docs: https://github.com/fjvallarino/monomer#readme
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Monomer"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland SDL
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
