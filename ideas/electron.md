# Electron

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** OpenJS Foundation; GitHub origin.
- **Languages:** JavaScript/TypeScript HTML/CSS; C++ runtime.
- **License:** MIT; Chromium/Node components own.
- **Status:** Active mature.
- **Linux/Wayland:** Chromium Ozone/Wayland; XWayland fallback flags vary.
- **Source:** https://github.com/electron/electron
- **Homepage/docs:** https://electronjs.org

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Compatibility fact** (consider, boundary only). Electron is what most web apps expect; Tamlinux hosting them is a packaging/sandbox decision, never a tam-atom direction. Its Ozone/Wayland path must simply work under tam-pane.

Catalog ideas for reference: Bundled Chromium+Node; main/renderer split; IPC/contextBridge; huge ecosystem.

Catalog relevance to Tamlinux: Compatibility target run well tam-pane not model; memory/security caution

## Things to avoid

- **Wayland as catalogued:** Chromium Ozone/Wayland; XWayland fallback flags vary — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Bundled Chromium+Node weight** (reject for core). No fred.* app should be an Electron app.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/electron/electron
- Homepage/docs: https://electronjs.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Electron"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo/MIT/OpenJS
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
