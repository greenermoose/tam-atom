# Ultimate++ (U++)

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** A full retained-mode.
- **Principal developer:** U++ team; Mirek Fidler among authors.
- **Languages:** C++.
- **License:** BSD-2-Clause except own-Copying dirs.
- **Status:** Active annual.
- **Linux/Wayland:** GTK backend Wayland via GTK; X11 backend; no native Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/ultimatepp/ultimatepp
- **Homepage/docs:** https://www.ultimatepp.org

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

Ultimate++ is a self-drawn C++ RAD framework (CtrlLib) with Chameleon skinning taken from the native theme, .lay layout files, and the TheIDE/BLITZ build system. Lean and inventive, but C++-RAD shaped.

## Ideas worth taking

- **Skinning from the native theme** (consider, P07). Chameleon derives control painting from the platform theme instead of shipping a fixed look — the same instinct as tam-atom's theme-as-data with Tamarack tokens, and the P07 live-theme-switch input.
- **.lay layout files** (consider, after P08). Layout as data files in a C++ framework; another vote that layout-as-data is viable without a document language.
- **Single-binary self-drawn controls** (consider, principle). CtrlLib's coherent self-drawn look corroborates FLTK/tam-atom's one-theme bet.

Catalog ideas for reference: Self-drawn CtrlLib; Chameleon skinning from native theme; .lay designer; BLITZ builds; TheIDE; Value/Convert binding.

Catalog relevance to Tamlinux: Skinning-from-theme and layout files; C++ RAD less fit

## Things to avoid

- **Wayland as catalogued:** GTK backend Wayland via GTK; X11 backend; no native Wayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **C++ RAD/IDE weight** (reject). TheIDE and BLITZ answer a different problem size; tam-atom is plain Make and one widget at a time.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/ultimatepp/ultimatepp
- Homepage/docs: https://www.ultimatepp.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Ultimate++ (U++)"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland via GTK/XWayland snippets
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
