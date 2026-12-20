# Hildon

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** B desktop/convergent Maemo historic.
- **Principal developer:** Nokia; Igalia/Lanedo; Maemo Leste.
- **Languages:** C GTK extensions.
- **License:** LGPL-2.1-or-later.
- **Status:** Historic attic; Maemo Leste fork.
- **Linux/Wayland:** X11/GTK2; no Wayland (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://wiki.gnome.org/Attic/Hildon

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **Finger-friendly GTK** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Stacked views** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Task navigator** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Home/status applets** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Thumb controls** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Stacked navigation/applets small displays; GTK2/X11 not reusable

## Things to avoid

- **Wayland as catalogued:** X11/GTK2; no Wayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://wiki.gnome.org/Attic/Hildon
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Hildon"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no repo returned
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
