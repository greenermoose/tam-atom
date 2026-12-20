# Scenic

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C retained scene OTP.
- **Principal developer:** ScenicFramework boydm origin.
- **Languages:** Elixir/Erlang OTP OpenGL.
- **License:** Apache-2.0.
- **Status:** Active 0.12 rc.
- **Linux/Wayland:** Ubuntu/Nerves GLFW/OpenGL; Wayland partial (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/ScenicFramework/scenic
- **Homepage/docs:** https://scenic.hexdocs.pm/0.12.0-rc.0/overview_general.html

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Scene graph to drivers** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **OTP supervision UI** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Fixed-screen IoT** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **OTP+OpenGL deps** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Supervised UI/driver seam resilient panels; BEAM footprint

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/ScenicFramework/scenic
- Homepage/docs: https://scenic.hexdocs.pm/0.12.0-rc.0/overview_general.html
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Scenic"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
