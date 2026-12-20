# MSEgui

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** A full retained-mode self-drawn RAD.
- **Principal developer:** Martin Schreiber; mse-org.
- **Languages:** Object Pascal.
- **License:** Modified LGPL library; IDE GPL.
- **Status:** Active 5.14.
- **Linux/Wayland:** Xlib direct; no Wayland verified (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/mse-org/mseide-msegui
- **Homepage/docs:** https://mseide-msegui.sourceforge.io/

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

## Ideas worth taking

- **Independent widgetset+own IDE** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Data grid/report** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Form streaming** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **No native dep** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **ARM Linux** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Independent widgetset/IDE coherence lean single binary; Xlib conflicts

## Things to avoid

- **Wayland as catalogued:** Xlib direct; no Wayland verified — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/mse-org/mseide-msegui
- Homepage/docs: https://mseide-msegui.sourceforge.io/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "MSEgui"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland inferred
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
