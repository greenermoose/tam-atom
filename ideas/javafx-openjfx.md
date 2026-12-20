# JavaFX / OpenJFX

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C declarative FXML scene graph.
- **Principal developer:** OpenJDK community; Oracle origin.
- **Languages:** Java/JVM; FXML; CSS.
- **License:** GPL-2.0 classpath exception.
- **Status:** Active modules 27 line.
- **Linux/Wayland:** XWayland normally; pure Wayland goal (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/openjdk/jfx
- **Homepage/docs:** https://wiki.openjdk.org/spaces/OpenJFX/pages/8257538/Main

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Scene graph** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Observable properties/bindings** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **FXML+CSS** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Prism** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Swing interop** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Property binding Lua tables; JVM/XWayland oppose lean

## Things to avoid

- **Wayland as catalogued:** XWayland normally; pure Wayland goal — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/openjdk/jfx
- Homepage/docs: https://wiki.openjdk.org/spaces/OpenJFX/pages/8257538/Main
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "JavaFX / OpenJFX"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland secondary
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
