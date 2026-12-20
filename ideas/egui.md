# egui

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C immediate-mode reactive.
- **Principal developer:** Emil Ernerfeldt; Rerun sponsor.
- **Languages:** Rust.
- **License:** MIT OR Apache-2.0.
- **Status:** Active 0.x breaking.
- **Linux/Wayland:** eframe/winit Wayland default; wgpu/glow.
- **Source:** https://github.com/emilk/egui
- **Homepage/docs:** https://www.egui.rs/#demo

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

egui is immediate-mode Rust (eframe/winit): the app rebuilds widget calls every frame; core is lean, redraw cost is the tax. MIT/Apache, 0.x breaking.

## Ideas worth taking

- **Immediate mode for tooling/debug panels** (consider, synthesis proposal 2). egui is the cleanest case that immediate mode excels exactly where tam-atom's retained model is weakest: throwaway debug/overlay UI. The synthesis carries this as a proposal (damage-gated overlay), not a decision.
- **Lean core, redraw tax made visible** (reject for desktop apps). Rebuilding every frame contradicts tam-atom's idle-in-poll energy rule; retained stays the app model.

Catalog ideas for reference: Pure immediate; no callbacks; widgets functions returning interaction; per-id memory; multi-pass layout.

Catalog relevance to Tamlinux: Debug overlays/Lua immediate panels; damage-gate redraw lean

## Things to avoid

- **0.x breaking cadence + wgpu defaults** (reject as base).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/emilk/egui
- Homepage/docs: https://www.egui.rs/#demo
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "egui"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo/docs
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
