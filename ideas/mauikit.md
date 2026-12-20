# MauiKit

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** B desktop/convergent Maui.
- **Principal developer:** Maui/Nitrux team at KDE Invent.
- **Languages:** QML; C++.
- **License:** Mixed LGPL/GPL/BSD/MIT/CC0.
- **Status:** Active 4.x.
- **Linux/Wayland:** Qt Quick Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://invent.kde.org/maui/mauikit
- **Homepage/docs:** https://mauikit.org/

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **Templated convergent controls** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Maui HIG** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Companion kits filebrowsing/accounts** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **CSD toolbars** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Companion-kit decomposition packaging; QML heavy

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://invent.kde.org/maui/mauikit
- Homepage/docs: https://mauikit.org/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "MauiKit"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL principals/licence metadata
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
