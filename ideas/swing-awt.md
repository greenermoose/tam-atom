# Swing / AWT

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C retained MVC legacy.
- **Principal developer:** Oracle/OpenJDK Client Libraries.
- **Languages:** Java/JVM.
- **License:** GPL-2.0 classpath exception.
- **Status:** Maintenance shipped JDK.
- **Linux/Wayland:** X11/XWayland; Wakefield native Wayland building (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/openjdk/jdk/tree/master/src/java.desktop
- **Homepage/docs:** https://openjdk.org/groups/client-libs

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Pluggable Look&Feel** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **MVC models** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Lightweight/heavyweight** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Beans events** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Look&Feel/component models Ta theming; JVM/XWayland exclude

## Things to avoid

- **Wayland as catalogued:** X11/XWayland; Wakefield native Wayland building — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/openjdk/jdk/tree/master/src/java.desktop
- Homepage/docs: https://openjdk.org/groups/client-libs
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Swing / AWT"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wakefield secondary
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
