# Gio

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C immediate-mode op-list.
- **Principal developer:** Elias Naur/Gio authors.
- **Languages:** Go.
- **License:** Unlicense OR MIT.
- **Status:** Active pre-1.0 evolution.
- **Linux/Wayland:** Linux Wayland explicitly; avoids platform toolkits.
- **Source:** https://git.sr.ht/~eliasnaur/gio
- **Homepage/docs:** https://gioui.org/

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

Gio is Go immediate mode done as an op-list: the app emits drawing/layout ops, Gio replays them; state is caller-owned, Wayland is first-class, no platform toolkit underneath. Unlicense/MIT, authored essentially solo.

## Ideas worth taking

- **Op-list seam (record, then replay)** (consider, synthesis). Gio is the third clean rendering model next to GSK snapshots and Dear ImGui draw lists. Recording atom_draw calls as a list would give exact draw tests (microui.md's consider, same family) — a testing seam, not a rendering switch.
- **Caller-owned state** (consider, principle). Gio's discipline (no hidden toolkit state) matches tam-atom's structs-passed-by-pointer rule; a useful audit lens for new widget code.

Catalog ideas for reference: Immediate op list; caller-owned state; no layout hierarchy; GPU vector; tiny deps.

Catalog relevance to Tamlinux: Op-list/caller state fits Lua/Ta damage; Go runtime weigh

## Things to avoid

- **Go/cgo and solo-maintainer surface** (reject as base). Wayland-native is noted; the language/toolchain fit is not Tamlinux's.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://git.sr.ht/~eliasnaur/gio
- Homepage/docs: https://gioui.org/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Gio"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified announcement/mirror
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
