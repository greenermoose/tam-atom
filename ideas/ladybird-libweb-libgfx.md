# Ladybird LibWeb/LibGfx

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** Ladybird Browser Initiative; Andreas Kling.
- **Languages:** C++ growing Rust.
- **License:** BSD-2-Clause.
- **Status:** Alpha late 2026 reports.
- **Linux/Wayland:** Linux Qt Wayland; engine platform-abstracted.
- **Source:** https://github.com/LadybirdBrowser/ladybird

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Independent Serenity libraries LibWeb LibJS LibGfx LibCore LibIPC multi-process** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **LibGUI heritage not current UI** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Long-term non-Chromium hope only if performance proves; layering readable model

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/LadybirdBrowser/ladybird
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Ladybird LibWeb/LibGfx"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo/BSD/LibGfx alpha reports
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
