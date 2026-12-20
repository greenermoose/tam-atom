# JUCE

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** A full retained-mode.
- **Principal developer:** JUCE team/company (formerly ROLI).
- **Languages:** C++.
- **License:** TRAP dual AGPL-3.0 or commercial; not LGPL — flagged trap in the catalog; verify per component before any redistribution decision (this report is not legal advice).
- **Status:** Active 8/9.
- **Linux/Wayland:** No Wayland verified; X11/Xlib so XWayland (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/juce-framework/JUCE
- **Homepage/docs:** https://juce.com

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

## Ideas worth taking

- **ValueTree observable model** (consider, synthesis data-binding). JUCE's ValueTree — a typed, observable, serializable data tree — is the cleanest statement of the observable-data idea Qt model/view and FOX data targets also carry. If tam-atom ever needs shared observable state between widgets and a Lua layer, ValueTree is the shape to study.
- **Component embedding in a host process** (reject for tam-atom). Embedding a whole toolkit inside a host (JUCE's plugin model) serves audio plugins, not desktop apps.

Catalog ideas for reference: Component tree embeddable in host process; LookAndFeel; ValueTree observable model; Projucer.

Catalog relevance to Tamlinux: ValueTree/embed-in-host ideas; AGPL/commercial and X11 unsuitable adoption

## Things to avoid

- **Licence trap as catalogued:** TRAP dual AGPL-3.0 or commercial; not LGPL — mine ideas only; take no code.
- **Wayland as catalogued:** No Wayland verified; X11/Xlib so XWayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **AGPL-3.0-or-commercial licence** (reject for adoption). Catalogued TRAP, explicitly not LGPL.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/juce-framework/JUCE
- Homepage/docs: https://juce.com
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "JUCE"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): Licence official LICENSE; Wayland partial
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
