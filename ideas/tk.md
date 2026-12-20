# Tk

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** A full retained-mode.
- **Principal developer:** John Ousterhout (founder); Tcl Core Team.
- **Languages:** C; Tcl.
- **License:** BSD-style Tcl/Tk.
- **Status:** Active 9.x; Wayland in dev tree.
- **Linux/Wayland:** Historically X11; native Wayland in 9.2 dev not 9.1 release (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/tcltk/tk

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

Tk is the script-first retained toolkit: the whole widget tree is commands in Tcl, with pack/grid/place geometry managers and a canvas. It is the historical model for a Lua-driven tam-atom, substituting Lua tables/calls for Tcl commands.

## Ideas worth taking

- **Script-first retained widgets** (consider, Lua seam). Tk proves children of a retained tree can be created, configured and introspected from a scripting language for decades. This is the strongest precedent for tam-atom's possible Lua declaration layer (research open question 2) — precedent, not a prototype by itself.
- **pack/grid/place geometry managers** (consider, P05). Three named managers as composable layout choices; tam-atom's box/table cover pack/grid. The 'place' (absolute) manager is the missing third for overlays and canvas-anchored widgets.
- **Canvas as a general escape hatch** (adopt, built in P04 form). tam-atom's canvas widget (0.4.11, pulled forward for tam-dock tides) is the Tk-canvas idea: a retained surface where the app draws and receives input. Tk's canvas item model is the reference when P06 grows curves/plots.
- **Introspectable widget commands** (consider, testing). `winfo`/`send`-style inspection maps to tam-atom's offscreen tests and a possible live-inspection mode (bounded; see NeWS in synthesis).

Catalog ideas for reference: Script-first GUI; pack/grid/place geometry; canvas; themed ttk; introspectable widget commands.

Catalog relevance to Tamlinux: Canvas/geometry/scriptable retained widgets direct model for Lua Ta substituting Lua for Tcl

## Things to avoid

- **Tcl itself and Tk's X11 heritage** (reject). Lua 5.5/5.4-compatible is the seam; native Wayland in Tk 9.2 is a dev-tree fact to re-verify, not a reason to adopt Tk.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/tcltk/tk
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Tk"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland status from mirror/package notes
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
