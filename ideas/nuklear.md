# Nuklear

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** D immediate tiny.
- **Principal developer:** Micha Mettke.
- **Languages:** ANSI C89.
- **License:** MIT or public domain.
- **Status:** Active 4.13.4 reported.
- **Linux/Wayland:** Renderer/input agnostic Wayland host (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/Immediate-Mode-UI/Nuklear
- **Homepage/docs:** https://immediate-mode-ui.github.io/Nuklear/

Tiny/immediate/embedded evidence. Mine for footprint, damage, layout-separation and debug-tooling ideas; judge against tam-atom's retained model and idle-in-poll energy rule.

Nuklear is a tiny single-header immediate-mode C toolkit (public domain/MIT): retained nothing, one header, renderer-agnostic. The C sibling of microui's foil role, but maintained.

## Ideas worth taking

- **Single-header tiny C core** (consider, principle). Nuklear at production scale in one header is the strongest evidence that C immediate tooling can stay tiny — relevant if a debug-overlay mode is ever prototyped (synthesis proposal).
- **Renderer/input agnosticism** (consider). Same draw-command seam as microui/dear-imgui; judged once in the synthesis, not three times.

Catalog ideas for reference: Single header; minimal state; fixed-memory; draw commands/vertices.

Catalog relevance to Tamlinux: Closest C model lean Ta widgets state/layout/text editing

## Things to avoid

- **Immediate mode for real apps** (reject). Same standing objection as microui.md: no retained text/IME/a11y story.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/Immediate-Mode-UI/Nuklear
- Homepage/docs: https://immediate-mode-ui.github.io/Nuklear/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Nuklear"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland inference
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
