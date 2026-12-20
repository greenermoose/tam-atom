# Freya

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C declarative reactive Skia.
- **Principal developer:** freya-rs marc2332.
- **Languages:** Rust.
- **License:** MIT.
- **Status:** WIP 0.4 rewrite.
- **Linux/Wayland:** Linux; skia wayland feature winit (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/freya-rs/freya
- **Homepage/docs:** https://github.com/freya-rs/freya

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Own reactive core** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **SkSL shaders** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Terminal/webview components** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Devtools** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Reactive minimalism/terminal tam-last; Skia size

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/freya-rs/freya
- Homepage/docs: https://github.com/freya-rs/freya
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Freya"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland inferred
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
