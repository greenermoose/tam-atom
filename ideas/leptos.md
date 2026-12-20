# Leptos

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C fine-grained reactive web.
- **Principal developer:** Greg Johnston/leptos-rs.
- **Languages:** Rust Wasm SSR.
- **License:** MIT.
- **Status:** Active 0.8.
- **Linux/Wayland:** Browser or Tauri WebKitGTK only.
- **Source:** https://github.com/leptos-rs/leptos
- **Homepage/docs:** https://leptos.dev/

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Signals exact DOM nodes** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **No VDOM** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Server functions** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **SSR hydration** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Signal graph Lua reactive Ta; webview not lean

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/leptos-rs/leptos
- Homepage/docs: https://leptos.dev/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Leptos"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Desktop indirect
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
