# Chromium Views/Aura/Ozone

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** E web-as-toolkit internal.
- **Principal developer:** Google/Chromium.
- **Languages:** C++.
- **License:** BSD-style; many third-party.
- **Status:** Active internal Chromium/ChromeOS.
- **Linux/Wayland:** Native Ozone/Wayland; Aura window system; Views widgets.
- **Source:** https://chromium.googlesource.com/chromium/src
- **Homepage/docs:** https://www.chromium.org

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Layering Views widgets Aura window tree Ozone platform Wayland/X11/headless** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: tam-pane satisfy Ozone expectations popups/drag/scale/text; browser own toolkit

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://chromium.googlesource.com/chromium/src
- Homepage/docs: https://www.chromium.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Chromium Views/Aura/Ozone"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified Ozone overview; not standalone
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
