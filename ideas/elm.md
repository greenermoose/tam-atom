# Elm

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C Elm Architecture origin.
- **Principal developer:** Evan Czaplicki/Elm Software Foundation.
- **Languages:** Elm to JS.
- **License:** BSD-3-Clause.
- **Status:** Stable 0.19.3 slow.
- **Linux/Wayland:** Browser only (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://elm-lang.org

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Model-Update-View** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Cmd/Sub effects as data** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Ports** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **No runtime exceptions** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Friendly errors** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Effects-as-data/ports Lua boundary tam-pane; language not adopted

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://elm-lang.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Elm"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no http repo URL verified; worker found git://github.com/elm/compiler.git in cabal snippet
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
