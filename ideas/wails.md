# Wails

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** Lea Anthony contributors.
- **Languages:** Go backend; HTML/CSS/JS.
- **License:** MIT.
- **Status:** Active v3 reported stable late 2026.
- **Linux/Wayland:** WebKitGTK/GTK Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/wailsapp/wails
- **Homepage/docs:** https://wails.io

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Generated JS bindings Go structs** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Single binary** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **System webview** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Non-Rust/JS backend web UI; Go heavier C/Lua core

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/wailsapp/wails
- Homepage/docs: https://wails.io
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Wails"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL v3 secondary
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
