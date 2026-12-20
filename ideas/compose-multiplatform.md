# Compose Multiplatform

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C declarative snapshot state.
- **Principal developer:** JetBrains/Google heritage.
- **Languages:** Kotlin JVM/Wasm.
- **License:** Apache-2.0.
- **Status:** Production desktop/Android/iOS.
- **Linux/Wayland:** JVM Linux; Wayland unconfirmed likely XWayland (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/JetBrains/compose-multiplatform
- **Homepage/docs:** https://kotlinlang.org/compose-multiplatform/

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Composable functions** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Snapshot recomposition** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Modifier chains** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Shared Android API** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Recomposition/modifiers Lua Ta; JVM excludes lean

## Things to avoid

- **Wayland as catalogued:** JVM Linux; Wayland unconfirmed likely XWayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/JetBrains/compose-multiplatform
- Homepage/docs: https://kotlinlang.org/compose-multiplatform/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Compose Multiplatform"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
