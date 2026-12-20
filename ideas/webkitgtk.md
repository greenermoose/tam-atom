# WebKitGTK

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** WebKit project; GTK port/Igalia.
- **Languages:** C++ engine; C/GObject API.
- **License:** LGPL-2.0-or-later and BSD-2 components.
- **Status:** Active.
- **Linux/Wayland:** GTK Wayland; multi-process WebKit2.
- **Source:** https://github.com/WebKit/WebKit
- **Homepage/docs:** https://webkitgtk.org

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **System webview default** (consider, boundary). The GTK-integrated webview every Tauri/Wails/Photino app on Linux rides; catalogued so the synthesis judges the web question once (WPE vs WebKitGTK vs none).

Catalog ideas for reference: System webview GNOME/Tauri/Wails; bubblewrap sandbox; introspection bindings.

Catalog relevance to Tamlinux: Plausible shared web runtime Arch without Chromium; GTK trade-off

## Things to avoid

- **GTK dependency for embedders** (reject for core).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/WebKit/WebKit
- Homepage/docs: https://webkitgtk.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "WebKitGTK"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Port in WebKit tree not separate repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
