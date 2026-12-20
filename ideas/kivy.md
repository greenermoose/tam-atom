# Kivy

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C declarative Kv properties.
- **Principal developer:** Kivy Organization.
- **Languages:** Python; Cython; Kv.
- **License:** MIT; theme assets LGPL-2.1.
- **Status:** Active 2.3.
- **Linux/Wayland:** SDL2/OpenGL ES; Wayland depends SDL build (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/kivy/kivy
- **Homepage/docs:** https://kivy.org

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Kv language separate logic** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Property binding** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Multitouch** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Canvas instructions** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Kv separation precedent Lua UI vs logic; Python/GL moderate

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/kivy/kivy
- Homepage/docs: https://kivy.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Kivy"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland SDL inferred
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
