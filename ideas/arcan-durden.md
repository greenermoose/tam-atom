# Arcan / Durden

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** F adjacent display server desktop.
- **Principal developer:** Bjorn Stahl (letoram).
- **Languages:** C engine; Lua desktop.
- **License:** BSD-3 core GPL/LGPL components; Durden BSD-3.
- **Status:** Active niche.
- **Linux/Wayland:** Own display server bridges Wayland/X11 clients.
- **Source:** https://github.com/letoram/arcan
- **Homepage/docs:** https://arcan-fe.com/

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Lua-shaped compositor cousin** (consider, boundary). Arcan/Durden is a display server with a Lua-scriptable desktop — the closest living relative to tam-pane's scripting boundary. Effects-as-data/ports discipline (Elm row) is the transferable lesson; Arcan itself is a comparator, not a dependency.

Catalog ideas for reference: Lua-scriptable compositor/desktop; multimedia engine; Durden tiling keyboard; HUD menus; frameserver.

Catalog relevance to Tamlinux: Closest living cousin tam-pane+Lua; scripting boundaries adoption niche

## Things to avoid

- **Own display-server scope** (reject as base). tam-pane is Fred's compositor; Arcan is for comparison of Lua-at-the-boundary choices.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/letoram/arcan
- Homepage/docs: https://arcan-fe.com/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Arcan / Durden"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repos/BSD
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
