# Flutter

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C declarative own renderer.
- **Principal developer:** Google.
- **Languages:** Dart; C++ engine.
- **License:** BSD-3-Clause.
- **Status:** Production Linux stable.
- **Linux/Wayland:** GTK3 embedder Wayland/X11; fractional scale limited; custom embedders Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/flutter/flutter
- **Homepage/docs:** https://flutter.dev/blog/announcing-flutter-linux-alpha-with-canonical

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Embedder seam** (consider, boundary). Flutter's engine/embedder split (own renderer behind a host-provided surface) is the cleanest statement of the toolkit/compositor boundary tam-pane lives on. Idea only.
- **Declarative widget trees with hot reload** (consider, after P08 — judged with qt-quick/slint). Tooling velocity is the attraction; Dart VM weight is the price.

Catalog ideas for reference: Widget/element/render trees; embedder C ABI; Impeller/Skia; hot reload; platform channels.

Catalog relevance to Tamlinux: Embedder seam tam-pane hosting Ta; Dart/engine footprint large

## Things to avoid

- **Engine + VM weight** (reject as base). Heaviest retained option in Category C; fractional-scale limits on Linux are catalogued.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/flutter/flutter
- Homepage/docs: https://flutter.dev/blog/announcing-flutter-linux-alpha-with-canonical
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Flutter"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland engine study
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
