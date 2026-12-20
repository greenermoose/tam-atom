# RmlUi

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** D game HTML-CSS retained.
- **Principal developer:** RmlUi Team/mikke89; libRocket fork.
- **Languages:** C++; Lua plugin; RML/RCSS.
- **License:** MIT.
- **Status:** Active 6.3 reported.
- **Linux/Wayland:** Linux renderer/input abstracted Wayland host (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/mikke89/RmlUi
- **Homepage/docs:** https://mikke89.github.io/RmlUiDoc/

Tiny/immediate/embedded evidence. Mine for footprint, damage, layout-separation and debug-tooling ideas; judge against tam-atom's retained model and idle-in-poll energy rule.

RmlUi renders HTML/CSS-like documents (Rml) without a browser engine, with a Lua plugin — the catalog's 'HTML/CSS without a browser' entry. MIT, game-engine shaped.

## Ideas worth taking

- **CSS-like styling without a browser** (reject for core, consider for embedding). RmlUi proves stylesheet layout can be had without Chromium/WebKit weight — but tam-atom's flat INI token table already covers Tangible styles, and a CSS cascade is a standing refusal (synthesis).
- **Lua plugin in a C++ retained renderer** (consider, Lua seam evidence). One more data point that Lua binding to a retained C core is a proven shape (cf. IUP).

Catalog ideas for reference: HTML/CSS documents to vertices; data binding; decorators; Lua plugin.

Catalog relevance to Tamlinux: Declarative document UI no browser Tam Guide/settings; large C++

## Things to avoid

- **Document-model weight** (reject). DOM/CSS specificity machinery is far beyond fred.* UI needs.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/mikke89/RmlUi
- Homepage/docs: https://mikke89.github.io/RmlUiDoc/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "RmlUi"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland host
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
