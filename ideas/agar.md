# Agar (LibAgar)

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** A retained (also D tiny) self-drawn tiny.
- **Principal developer:** Julien Nadeau Carriere.
- **Languages:** C; bindings.
- **License:** BSD-2-Clause; fonts OFL.
- **Status:** Active 1.7.1.
- **Linux/Wayland:** X11/SDL/framebuffer/OpenGL; Wayland via SDL unverified (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/JulNadeauCA/libagar
- **Homepage/docs:** https://libagar.org/

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

Agar (LibAgar) is a small self-drawn C toolkit that includes its own window manager on framebuffer — toolkit-as-WM. BSD-2-Clause, tiny dependencies, drivers abstracted (X11/SDL/fb/OpenGL).

## Ideas worth taking

- **Toolkit-as-window-manager on bare framebuffer** (consider, rescue context). Agar's framebuffer WM is an existence proof for a minimal fallback display path — relevant only as a tam-pane-failure/rescue study, not to tam-atom itself.
- **Driver abstraction in C** (consider, principle). One widget API over X11/SDL/fb/GL mirrors tam-atom's layer separation; Agar shows it stays small in C.
- **CSS-like theming in a tiny C toolkit** (reject). tam-atom deliberately keeps a flat token table; Agar's CSS is the counterexample that proves the cost.

Catalog ideas for reference: Own WM in framebuffer; CSS theming; thread-safe API; minimal deps; driver abstraction.

Catalog relevance to Tamlinux: C toolkit as own WM; framebuffer fallback old hardware/rescue

## Things to avoid

- **Wayland as catalogued:** X11/SDL/framebuffer/OpenGL; Wayland via SDL unverified — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Scope creep into window management** (reject). tam-pane is the compositor; tam-atom widgets must not grow a WM.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/JulNadeauCA/libagar
- Homepage/docs: https://libagar.org/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Agar (LibAgar)"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
