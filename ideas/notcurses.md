# Notcurses

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** D terminal boundary cell graphics.
- **Principal developer:** Nick Black.
- **Languages:** C; wrappers.
- **License:** Apache-2.0.
- **Status:** Active maintenance 3.0.x.
- **Linux/Wayland:** Terminal/framebuffer console not Wayland client (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/dankamongmen/notcurses

Tiny/immediate/embedded evidence. Mine for footprint, damage, layout-separation and debug-tooling ideas; judge against tam-atom's retained model and idle-in-poll energy rule.

Notcurses is terminal cell graphics with damage/diffed plane updates — the terminal family's rendering discipline applied to sleeps-and-diff.

## Ideas worth taking

- **Plane diffing / damage discipline** (adopt, principle held). Notcurses' damage tracking in a terminal renderer independently corroborates tam-atom's damage-list design (arch/rendering.md) and is the reference for tam-last's terminal side.

Catalog ideas for reference: Planes/piles z-ordered cells; minimal-diff raster; Sixel/Kitty graphics; capability query.

Catalog relevance to Tamlinux: Damage/diff plane stack tam-pane/tam-last

## Things to avoid

- **Terminal-only scope** (reject as toolkit). No widgets, no Wayland client; lessons stay in the terminal/damage layer.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/dankamongmen/notcurses
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Notcurses"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL homepage/status
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
