# NW.js

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** NW.js contributors; Intel node-webkit origin.
- **Languages:** JavaScript/Node HTML/CSS; C++.
- **License:** MIT repo; Chromium/Node separate.
- **Status:** Active.
- **Linux/Wayland:** Chromium Ozone/Wayland packaging.
- **Source:** https://github.com/nwjs/nw.js
- **Homepage/docs:** https://nwjs.io

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Node+DOM same context** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Package.json manifest** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **SDK/normal builds** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Compatibility only; same-context Node anti-pattern security

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/nwjs/nw.js
- Homepage/docs: https://nwjs.io
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "NW.js"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Repo is tracker/landing/part source multi-repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
