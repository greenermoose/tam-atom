# Dear ImGui

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** D immediate-mode game.
- **Principal developer:** Omar Cornut.
- **Languages:** C++.
- **License:** MIT; Test Engine dual/commercial.
- **Status:** Active production.
- **Linux/Wayland:** SDL/GLFW/custom backend Wayland; core no window/input.
- **Source:** https://github.com/ocornut/imgui
- **Homepage/docs:** https://www.dearimgui.com/licenses/

Tiny/immediate/embedded evidence. Mine for footprint, damage, layout-separation and debug-tooling ideas; judge against tam-atom's retained model and idle-in-poll energy rule.

Dear ImGui is the de facto debug/tool UI: immediate mode emitting a draw list that any backend (SDL/GLFW/custom) renders. MIT core (Test Engine dual-licensed). No windowing/input of its own — the backend supplies them.

## Ideas worth taking

- **Draw-list seam** (consider, synthesis). ImGui's recorded draw list is the backend-agnostic reference microui also points at: record atom_draw, replay anywhere (tests, screenshots, remote). Testing value first; rendering value unproven for tam-atom.
- **Immediate mode for debug overlays** (consider, proposal). With egui/DVUI, ImGui is the case for a damage-gated immediate overlay mode for tam-pane/tam-atom debug panels (synthesis proposal, not decision). Idle cost must stay zero (poll), which vanilla ImGui does not guarantee.

Catalog ideas for reference: Re-declare UI frame; ID stack; draw lists vertex buffers; docking/viewports; minimal deps.

Catalog relevance to Tamlinux: Debug/tools overlays Lua immediate API; not desktop accessibility solution

## Things to avoid

- **Immediate mode as the app model** (reject, standing). Text editing, IME composition and accessibility need retained state; see microui.md.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/ocornut/imgui
- Homepage/docs: https://www.dearimgui.com/licenses/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Dear ImGui"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo; Wayland backend dependent
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
