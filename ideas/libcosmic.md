# libcosmic

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** B desktop/convergent COSMIC.
- **Principal developer:** System76.
- **Languages:** Rust on iced.
- **License:** MPL-2.0.
- **Status:** Active pre-1.0.
- **Linux/Wayland:** Native Wayland via iced/winit/sctk; X11 feature.
- **Source:** https://github.com/pop-os/libcosmic
- **Homepage/docs:** https://system76.com/cosmic

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

libcosmic (System76) is COSMIC's desktop toolkit: Rust on iced, Elm-architecture (MVU), native Wayland, applets on layer-shell, theme tokens, softbuffer software fallback. Pre-1.0, MPL-2.0.

## Ideas worth taking

- **Elm/MVU state model at desktop scale** (consider, synthesis). COSMIC proves view/update/subscriptions survives a full desktop (applets + apps). Feeds the synthesis state-model topic; tam-atom's retained C tree is the counter-choice, consciously.
- **Applet vs app split on layer-shell** (consider, P04/P08). Panels/applets as layer surfaces with a different lifecycle than windows map directly onto tam-dock's model (built PH04); libcosmic is the contemporary reference.
- **softbuffer software fallback** (adopt, principle held). A maintained software renderer fallback in a GPU-first toolkit corroborates tam-atom's software-only default for old GPUs.

Catalog ideas for reference: Elm MVU desktop toolkit; applet vs app; theme tokens; layer-shell applets; softbuffer fallback.

Catalog relevance to Tamlinux: MVU/theme/applet for tam-pane panels; Rust/GPU weight no Lua

## Things to avoid

- **Rust/wgpu weight and pre-1.0 churn** (reject as base). Breakage cadence and GPU defaults do not fit old laptops or a frozen C API.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/pop-os/libcosmic
- Homepage/docs: https://system76.com/cosmic
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "libcosmic"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified README
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
