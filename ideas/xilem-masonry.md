# Xilem / Masonry

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C reactive view-tree retained.
- **Principal developer:** Linebender community.
- **Languages:** Rust.
- **License:** Apache-2.0; deps MIT/Apache.
- **Status:** Experimental alpha.
- **Linux/Wayland:** winit Wayland; Vulkan deps (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/linebender/xilem
- **Homepage/docs:** https://github.com/linebender/xilem

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **View-tree diffing over a retained tree** (consider, synthesis). Xilem reconciles declarative views into a retained widget tree — the technical middle path between Elm purity and retained C. Relevant only if a Lua-declared layer is prototyped: diffing, not MVU, is the transferable mechanism.

Catalog ideas for reference: Cheap view values diffed to retained Masonry; callbacks &mut State; Vello GPU; Parley text; AccessKit.

Catalog relevance to Tamlinux: Two-layer Ta reactive over tam-pane retained; Vello GPU heavy oldest

## Things to avoid

- **Experimental alpha + Vulkan deps** (reject as base).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/linebender/xilem
- Homepage/docs: https://github.com/linebender/xilem
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Xilem / Masonry"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL maturity docs
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
