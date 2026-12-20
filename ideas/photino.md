# Photino

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** TryPhotino contributors.
- **Languages:** C#/.NET; C++ host; HTML/Blazor.
- **License:** Apache-2.0.
- **Status:** Active small forks.
- **Linux/Wayland:** WebKitGTK GTK/Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/tryphotino/photino.Blazor
- **Homepage/docs:** https://docs.tryphotino.io/

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Tiny .NET host OS webview Blazor no Electron/MAUI** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: System-webview data point; .NET limits relevance

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/tryphotino/photino.Blazor
- Homepage/docs: https://docs.tryphotino.io/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Photino"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL separate repos not listed
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
