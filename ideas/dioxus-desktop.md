# Dioxus desktop

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C React-like signals.
- **Principal developer:** DioxusLabs.
- **Languages:** Rust; RSX; HTML/CSS.
- **License:** MIT OR Apache-2.0.
- **Status:** Active 0.7; native experimental.
- **Linux/Wayland:** tao/wry WebKitGTK Wayland via GTK; Blitz wgpu experimental (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/DioxusLabs/dioxus
- **Homepage/docs:** https://github.com/DioxusLabs/dioxus

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Renderer-agnostic VDOM** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Copy signals** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Hooks** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Subsecond hot-patch** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Cross platform** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Hot-patch/signals Lua dev loop; webview heavy core

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/DioxusLabs/dioxus
- Homepage/docs: https://github.com/DioxusLabs/dioxus
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Dioxus desktop"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland inferred
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
