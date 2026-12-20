# Clay

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** D immediate layout.
- **Principal developer:** Nic Barker.
- **Languages:** C99.
- **License:** Zlib.
- **Status:** Active young 0.14.
- **Linux/Wayland:** No window/renderer; Wayland host render commands.
- **Source:** https://github.com/nicbarker/clay
- **Homepage/docs:** https://nicbarker.com/clay

Tiny/immediate/embedded evidence. Mine for footprint, damage, layout-separation and debug-tooling ideas; judge against tam-atom's retained model and idle-in-poll energy rule.

Clay is layout-only: a small C engine (arena-allocated, no rendering, no widgets) that computes boxes from C declarations and emits render commands for the host to draw. Zlib, young. The research doc calls it the outstanding Ta-fit idea in Category D.

## Ideas worth taking

- **Layout/render separation in C** (consider, synthesis proposal 1 — the research doc's lead proposal). A bounded arena layout core under host-owned rendering/damage is the sharpest external idea for tam-atom's box layout: it would replace/augment box.c arithmetic without touching retained widgets, text or Wayland. Prototype candidate; Fred's open question 2 (Clay-like core vs layout in Lua) is still open.
- **Arena/no-malloc layout** (adopt, principle already held). Clay's fixed-arena discipline matches tam-atom's fixed damage/clip tables (arch/principles.md).

Catalog ideas for reference: Flex-like layout only; macro DSL; arena no malloc; render primitives; text measure callback.

Catalog relevance to Tamlinux: Layout engine Ta without widgets/renderer; arena Lua trees old HW

## Things to avoid

- **Treating Clay as a toolkit** (reject). It renders nothing and owns no widgets; adopting the engine without the retained layer would lose text editing, IME and accessibility (synthesis floor).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/nicbarker/clay
- Homepage/docs: https://nicbarker.com/clay
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Clay"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
