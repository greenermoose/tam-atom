# Makepad

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C declarative live-design GPU.
- **Principal developer:** Makepad contributors.
- **Languages:** Rust; DSL/shaders.
- **License:** MIT; crates MIT/Apache.
- **Status:** Active 1.0 crates.
- **Linux/Wayland:** Linux OpenGL; wayland deps partial (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/makepad/makepad
- **Homepage/docs:** https://github.com/makepad/makepad

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Live-design editable UI/shaders running app** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Own WM/desktop** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Cross-compile wasm/metal/dx11/linux-gl** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Live-edit UI Lua scripting tam-pane; GPU/shader heaviness

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/makepad/makepad
- Homepage/docs: https://github.com/makepad/makepad
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Makepad"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL licence/Wayland depth
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
