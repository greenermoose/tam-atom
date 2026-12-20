# Verso

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** Verso contributors.
- **Languages:** Rust.
- **License:** MIT/Apache-2.0.
- **Status:** Archived no longer maintained.
- **Linux/Wayland:** Wayland issues menus in webview.
- **Source:** https://gitlab.com/verso-browser/verso

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Turn Servo servoshell real browser feed gaps upstream** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Engine-to-browser gap menus/downloads/history/IME hard part

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://gitlab.com/verso-browser/verso
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Verso"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Archived mirror verified
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
