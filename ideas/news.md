# NeWS

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** F historical influential.
- **Principal developer:** Sun Microsystems; James Gosling.
- **Languages:** PostScript; C.
- **License:** Proprietary never fully open.
- **Status:** Historical.
- **Linux/Wayland:** None network window system (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

## Ideas worth taking

- **Warning: scriptable displays are a security boundary** (reject, standing warning). NeWS put PostScript in the display server; the modern form is Lua at the tam-pane boundary (Arcan row). Liveness must be capability-bounded or it becomes remote code execution by design.

Catalog ideas for reference: Programmable PostScript display server; downloadable UI; network extensible; TNT toolkit.

Catalog relevance to Tamlinux: Compositor programmability power/security warning Lua bounded

## Things to avoid

- **Proprietary terms:** Proprietary never fully open — no code reuse is possible on Tamlinux terms.
- **Unbounded in-display programming** (reject).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "NeWS"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL secondary archive
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
