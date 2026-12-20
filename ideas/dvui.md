# DVUI

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C immediate backend-agnostic.
- **Principal developer:** David Vanderson.
- **Languages:** Zig.
- **License:** MIT.
- **Status:** Active tracks Zig 0.17.
- **Linux/Wayland:** SDL/GLFW/wio/raylib backends Wayland depends (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/david-vanderson/dvui
- **Homepage/docs:** https://david-vanderson.github.io/

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

DVUI is immediate-mode UI in Zig with pluggable backends (SDL/GLFW/wio/raylib), designed for low framerates — immediate mode that admits it mostly sleeps.

## Ideas worth taking

- **Low-framerate immediate mode** (consider, synthesis proposal). DVUI's premise — immediate construction, event-driven redraw — is the only immediate variant compatible with tam-atom's idle-in-poll rule. If an overlay mode is prototyped, DVUI's pacing assumptions are the reference.

Catalog ideas for reference: Immediate processes every input low/variable framerate; app/standalone/HUD; floating OS windows.

Catalog relevance to Tamlinux: Low-framerate event-complete overlays lean; Zig C seam Lua

## Things to avoid

- **Zig toolchain** (reject as base). Language fit is not Tamlinux's; the pacing idea transfers, the code does not.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/david-vanderson/dvui
- Homepage/docs: https://david-vanderson.github.io/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "DVUI"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL licence secondary
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
