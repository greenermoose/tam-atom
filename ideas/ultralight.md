# Ultralight

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** D game HTML proprietary/open parts.
- **Principal developer:** Ultralight Inc..
- **Languages:** C/C++; HTML/CSS/JS.
- **License:** Proprietary core free non-commercial/under revenue threshold commercial above; WebCore/AppCore LGPL/BSD.
- **Status:** Active/slow.
- **Linux/Wayland:** Linux embedding; Wayland host unverified (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/ultralight-ux/ultralight
- **Homepage/docs:** https://ultralig.ht

Tiny/immediate/embedded evidence. Mine for footprint, damage, layout-separation and debug-tooling ideas; judge against tam-atom's retained model and idle-in-poll energy rule.

## Ideas worth taking

- **WebKit fork custom GPU renderer** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Texture/view embedding** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **AppCore split** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Browser cost/licence boundary; renderer-as-texture

## Things to avoid

- **Proprietary terms:** Proprietary core free non-commercial/under revenue threshold commercial above; WebCore/AppCore LGPL/BSD — no code reuse is possible on Tamlinux terms.
- **Wayland as catalogued:** Linux embedding; Wayland host unverified — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/ultralight-ux/ultralight
- Homepage/docs: https://ultralig.ht
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Ultralight"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland/principal
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
