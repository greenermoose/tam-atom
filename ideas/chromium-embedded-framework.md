# Chromium Embedded Framework (CEF)

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** Marshall Greenblatt; CEF contributors.
- **Languages:** C++ C API.
- **License:** BSD.
- **Status:** Active.
- **Linux/Wayland:** Chromium/Ozone Wayland build/embedder depends.
- **Source:** https://github.com/chromiumembedded/cef
- **Homepage/docs:** https://chromiumembedded.github.io/cef/

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Off-screen rendering** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Browser process model** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Embed Chromium control** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Compatibility only size/update conflict lean

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/chromiumembedded/cef
- Homepage/docs: https://chromiumembedded.github.io/cef/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Chromium Embedded Framework (CEF)"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo/BSD/founder
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
