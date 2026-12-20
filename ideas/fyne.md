# Fyne

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C retained data binding.
- **Principal developer:** fyne-io; Andrew Williams.
- **Languages:** Go cgo/OpenGL/GLFW.
- **License:** BSD-3-Clause.
- **Status:** Production 2.8; Tyde desktop.
- **Linux/Wayland:** GLFW/OpenGL; native Wayland uncertain XWayland many (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/fyne-io/fyne
- **Homepage/docs:** https://fyne.io

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Headless test driver + software renderer** (consider, testing). Fyne ships a headless driver for UI tests — same testing instinct as tam-atom's offscreen windows and GPUI's executor; reference if scripted widget tests grow.
- **Data binding on a retained tree** (consider). Fyne's binding objects are the Go instance of the Qt/JUCE observable-data family judged in the synthesis data-binding topic.

Catalog ideas for reference: Single codebase desktop/mobile/web; storage/preferences/notifications; headless test software renderer; whole desktop.

Catalog relevance to Tamlinux: Headless test/app API completeness; Go/cgo/GL X11 heritage

## Things to avoid

- **Wayland as catalogued:** GLFW/OpenGL; native Wayland uncertain XWayland many — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **GLFW/OpenGL + cgo base** (reject). Wayland story uncertain in catalog (XWayland many).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/fyne-io/fyne
- Homepage/docs: https://fyne.io
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Fyne"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland unconfirmed
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
