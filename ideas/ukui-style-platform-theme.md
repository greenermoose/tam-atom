# UKUI style/platform theme

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** B desktop/convergent Kylin.
- **Principal developer:** UKUI/Kylin team.
- **Languages:** C++ Qt; C.
- **License:** Mixed GPL/LGPL per repo.
- **Status:** Active UKUI 4.x.
- **Linux/Wayland:** ukwm Wayland work; X11/Qt5 heritage (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/orgs/ukui/repositories?type=all
- **Homepage/docs:** https://www.ukui.org/

Convergent/de desktop-environment layer. Mine for patterns (adaptive layout, shell widgets, theme tokens) for the fred.* apps (P08) and panels; the stack itself is not a tam-atom candidate.

## Ideas worth taking

- **Qt platform theme plugin** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Style library** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Peony libpeony reusable file manager plugins** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Platform-theme plugin seam Ta inheriting tam-pane theme; fragmented

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/orgs/ukui/repositories?type=all
- Homepage/docs: https://www.ukui.org/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "UKUI style/platform theme"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL grouped pieces not one toolkit
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
