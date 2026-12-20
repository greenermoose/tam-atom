# FLTK

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** A full retained-mode.
- **Principal developer:** Bill Spitzak (founder); small maintainer group.
- **Languages:** C++.
- **License:** LGPL with static-link/subclass exceptions.
- **Status:** Active 1.4/1.5 dev.
- **Linux/Wayland:** Native Wayland since 1.4; Wayland-only build possible.
- **Source:** https://github.com/fltk/fltk
- **Homepage/docs:** https://www.fltk.org/

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

FLTK is the closest living proof of tam-atom's premise: a tiny self-drawn retained toolkit that has survived decades, links statically, and gained native Wayland in 1.4. Tam-atom differs in language (C17 vs C++) and in owning its Wayland client and text stack instead of linking system libraries.

## Ideas worth taking

- **Small self-drawn retained widgets, static-link friendly** (consider, principle). FLTK draws every control itself, so look-and-feel is one coherent theme and there is no native-widget surprise per platform. tam-atom already takes this shape (P01); FLTK is the long-lived existence proof, and its Wayland-only build shows the X11 tail can be cut.
- **FLUID designer generating data-like C++** (consider, P08 context). A visual designer whose output is ordinary code is the FLTK answer to GtkBuilder/QML documents. For tam-atom the analogue would be a Lua-declared tree (research proposal), not a designer — but FLUID proves visual layout survives contact with a retained toolkit.
- **Minimal dependency discipline** (adopt, principle already held). FLTK's small system footprint is the same bet as arch/principles.md; its longevity on a small maintainer base is the bus-factor evidence for that bet.

Catalog ideas for reference: Small self-drawn widgets; FLUID designer; OpenGL; static-link friendly; minimal deps.

Catalog relevance to Tamlinux: Strong lean/old-hardware reference; small retained tree, own drawing

## Things to avoid

- **C++ core and FLTK's own idioms** (reject). tam-atom is C17 with plain structs; FLTK's class hierarchy and callback conventions do not transfer as code.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/fltk/fltk
- Homepage/docs: https://www.fltk.org/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "FLTK"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified official repo README
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
