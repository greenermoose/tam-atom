# Haiku Interface Kit

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** F historical adjacent non-Linux.
- **Principal developer:** Haiku Project.
- **Languages:** C++.
- **License:** MIT most; some components separate.
- **Status:** Active OS beta.
- **Linux/Wayland:** Not Linux own app_server.
- **Source:** https://github.com/haiku/haiku
- **Homepage/docs:** http://haiku-os.org

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Threaded window kits / per-window threads** (reject for tam-atom, consider as warning). Haiku's kit-per-window threading is the counter-model to tam-atom's one-threaded main loop (arch/principles.md); its coherence as an OS toolkit is the lesson, not the threading.
- **Uniform paired kits (Interface/Control)** (consider, principle). Haiku shows a small complete kit set maintained as one design — the corpus-level corroboration for tam-atom's one-widget-at-a-time set.

Catalog ideas for reference: Kits architecture BWindow/BView; layout API; threaded windows; integrated OS/toolkit.

Catalog relevance to Tamlinux: Coherent small desktop per-window threading; C++ heavier C/Lua

## Things to avoid

- **Own app_server, non-Linux** (reject as base).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/haiku/haiku
- Homepage/docs: http://haiku-os.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Haiku Interface Kit"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo/MIT/role
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
