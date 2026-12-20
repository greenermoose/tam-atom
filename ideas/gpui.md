# GPUI

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C hybrid GPU UI.
- **Principal developer:** Zed Industries.
- **Languages:** Rust.
- **License:** Apache-2.0 standalone; Zed GPL.
- **Status:** Pre-1.0 active standalone 0.3.
- **Linux/Wayland:** Wayland/X11 features; wgpu (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/zed-industries/gpui
- **Homepage/docs:** https://github.com/zed-industries/gpui

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

GPUI (Zed) is a GPU-first hybrid retained/immediate toolkit in Rust with actions/keybindings as first-class objects and a deterministic test executor. Standalone Apache-2.0 while Zed itself is GPL.

## Ideas worth taking

- **Actions/keybindings as objects** (consider, P02 built form). GPUI's action dispatch corroborates tam-atom's window accelerators (P02) and Qt's QAction: one command object, many triggers. No further action unless a second trigger surface appears.
- **Deterministic executor for tests** (consider, testing). GPUI's headless deterministic test driver is the mature version of tam-atom's offscreen-window tests (P01) — the reference when widget tests need scripted input sequences.

Catalog ideas for reference: Entity/context; element tree; key dispatch/actions; deterministic test executor; 120fps GPU.

Catalog relevance to Tamlinux: Key dispatch/headless test tam-pane; GPU-first vs old HW

## Things to avoid

- **GPU-first wgpu rendering** (reject as default). Old-hardware software rendering is tam-atom's stated floor.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/zed-industries/gpui
- Homepage/docs: https://github.com/zed-industries/gpui
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "GPUI"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL standalone move secondary
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
