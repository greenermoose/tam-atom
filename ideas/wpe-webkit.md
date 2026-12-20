# WPE WebKit

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** WebKit project; Igalia.
- **Languages:** C++ engine; C API.
- **License:** LGPLv2 and BSD mix.
- **Status:** Active WPEPlatform default 2.54 FAQ.
- **Linux/Wayland:** WPEPlatform Wayland DRM/KMS headless.
- **Source:** https://github.com/WebKit/WebKit
- **Homepage/docs:** https://wpewebkit.org/about/faq.html

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **GTK-free embeddable webview** (consider, boundary — research standout). WPEPlatform targets Wayland/DRM/headless embedding without the GTK dependency: the embedder-controlled option if web content must be hosted natively. Judge against WebKitGTK (no embedding control) and Tauri (app framework) as one decision.

Catalog ideas for reference: Web engine without GTK; embedder display/buffer/input; DMA-BUF.

Catalog relevance to Tamlinux: Tamlinux-native webview host WPEPlatform no GTK if cost acceptable

## Things to avoid

- **Engine weight either way** (reject for core). WPE/WebKitGTK are platforms to embed, not toolkit bases.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/WebKit/WebKit
- Homepage/docs: https://wpewebkit.org/about/faq.html
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "WPE WebKit"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified WPE FAQ
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
