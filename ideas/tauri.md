# Tauri (Wry/Tao)

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** Tauri Programme Commons Conservancy.
- **Languages:** Rust backend; HTML/CSS/JS.
- **License:** MIT OR Apache-2.0.
- **Status:** Active v2.
- **Linux/Wayland:** GTK/WebKitGTK Linux Wayland; Tao windowing Wry webview.
- **Source:** https://github.com/tauri-apps/tauri

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Tao/Wry/Tauri separation + permissions** (consider, boundary). System webview (WebKitGTK on Linux) instead of bundled Chromium, with a capability/permission manifest — the least-heavy web-embedding model and the security reference if any web content is ever hosted (research open question 3, still open).

Catalog ideas for reference: Tao windows/events vs Wry system webview vs Tauri commands/permissions/bundling; small binaries system webview.

Catalog relevance to Tamlinux: Best web-app model if WebKitGTK; permission manifest tam-ring mediation study

## Things to avoid

- **Webview is the weight** (reject for core). Tauri-as-toolkit would make tam-atom a webview host; it is an embedding option only.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/tauri-apps/tauri
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Tauri (Wry/Tao)"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified README roles
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
