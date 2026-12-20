# Lynx

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C React-like native/custom renderer.
- **Principal developer:** ByteDance/Lynx Authors.
- **Languages:** TypeScript; C++; PrimJS.
- **License:** Apache-2.0.
- **Status:** Production ByteDance; open 2025 4.x.
- **Linux/Wayland:** No Linux desktop target.
- **Source:** https://github.com/lynx-family/lynx
- **Homepage/docs:** https://github.com/lynx-family/lynx

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Multithreaded rendering** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Dual native vs pixel-perfect renderer** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Framework flavours** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Threading/renderer choice only; no Linux path

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/lynx-family/lynx
- Homepage/docs: https://github.com/lynx-family/lynx
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Lynx"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified platform statement
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
