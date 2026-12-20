# Servo

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** E web-as-toolkit.
- **Principal developer:** Linux Foundation Europe; Igalia/community Mozilla origin.
- **Languages:** Rust.
- **License:** MPL-2.0.
- **Status:** Active prototype embedding maturing.
- **Linux/Wayland:** servoshell winit Wayland; embedding experiments.
- **Source:** https://github.com/servo/servo
- **Homepage/docs:** https://servo.org

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Parallel Rust engine** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **WebRender** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Embeddable webview ambition** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Memory safety** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Future lightweight webview if API stabilises; not browser replacement

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/servo/servo
- Homepage/docs: https://servo.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Servo"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified Servo Book
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
