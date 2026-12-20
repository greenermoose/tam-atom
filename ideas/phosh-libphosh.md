# Phosh / libphosh

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** B desktop/convergent mobile shell.
- **Principal developer:** Purism origin; Phosh community.
- **Languages:** C GTK/libhandy.
- **License:** GPL-3.0-or-later.
- **Status:** Active 0.5x.
- **Linux/Wayland:** Pure Wayland layer-shell with phoc.
- **Source:** https://gitlab.gnome.org/World/Phosh/phosh
- **Homepage/docs:** https://phosh.mobi

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **Shell as Wayland client separate compositor** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Lockscreen/overview GTK** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Lockscreen plugins** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Feedbackd** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Shell-as-client split tam-pane vs Ta shell layer-shell; GPL/GTK

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://gitlab.gnome.org/World/Phosh/phosh
- Homepage/docs: https://phosh.mobi
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Phosh / libphosh"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified README/docs
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
