# Morphic / Squeak

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** F historical influential.
- **Principal developer:** Randy Smith John Maloney Self; Squeak team.
- **Languages:** Smalltalk.
- **License:** Squeak MIT some Apache Apple.
- **Status:** Active Squeak/Pharo/Cuis.
- **Linux/Wayland:** VM display X11/SDL Wayland build depends (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://squeak.org/

Historical/adjacent evidence. Mine for durable interaction ideas and for over-abstraction warnings; nothing here is adoptable on Linux/Wayland terms without a prototype.

Morphic (Squeak/Pharo/Cuis) is live objects all the way down: every widget is an inspectable Morph, tweaked live in the world. Self's prototype system is its parent (next row).

## Ideas worth taking

- **Live inspect-and-tweak** (consider, bounded — synthesis). Morphic/Makepad's live inspection is the desktop-itself debugging model; NeWS (news.md) is the warning label for unbounded liveness. Candidate only with capability bounds (research proposal 8).
- **Prototypes fitting Lua tables** (consider, Lua seam). Morphic's prototype inheritance is the historical proof that prototype objects feel natural for UI trees — directly relevant if Lua declarations are ever prototyped (cf. IUP).

Catalog ideas for reference: Every element live morph direct manipulation halo handles world scene inspect/modify running UI.

Catalog relevance to Tamlinux: Live inspectability self-teaching desktop; image world vs Unix process/file

## Things to avoid

- **VM/image weight** (reject as base). Squeak's world is a Smalltalk image; tam-atom is C processes.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://squeak.org/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Morphic / Squeak"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL image/VM split no single repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
