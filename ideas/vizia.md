# Vizia

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C declarative reactive CSS.
- **Principal developer:** George Atkinson/vizia org.
- **Languages:** Rust.
- **License:** MIT.
- **Status:** Active 0.4.
- **Linux/Wayland:** winit X11+Wayland; AccessKit.
- **Source:** https://github.com/vizia/vizia
- **Homepage/docs:** https://github.com/vizia/vizia

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Real CSS incl layout transitions** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Lens/binding** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Virtualized sortable table** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Audio-plugin embedding** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: CSS styling Lua themes; virtual table lists; Skia cost old HW

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/vizia/vizia
- Homepage/docs: https://github.com/vizia/vizia
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Vizia"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified Cargo features
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
