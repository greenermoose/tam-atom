# Iced

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C Elm reactive.
- **Principal developer:** iced-rs community; hecrj origin.
- **Languages:** Rust.
- **License:** MIT.
- **Status:** Active experimental 0.14.
- **Linux/Wayland:** winit Wayland/X11; wgpu or tiny-skia fallback (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/iced-rs/iced
- **Homepage/docs:** https://book.iced.rs/

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

Iced is the Elm-architecture toolkit in Rust (COSMIC's base): view/update/subscriptions, wgpu default with tiny-skia software fallback. MIT, experimental 0.x.

## Ideas worth taking

- **Elm MVU + software fallback** (consider, synthesis). Iced pairs the purest MVU with a tiny-skia CPU renderer — evidence that MVU does not require a GPU. Feeds the state-model topic next to libcosmic/Elm.
- **Widgets as pure view functions** (consider). Stateless view construction with explicit messages is the declarative end of immediate mode; tam-atom's retained tree is the deliberate opposite for text/IME/a11y reasons (synthesis).

Catalog ideas for reference: Strict State/Message/update/view; Task/Subscription; renderer-agnostic; time-travel debug.

Catalog relevance to Tamlinux: Elm loop maps Lua update/view; tiny-skia old GPU, wgpu heavy

## Things to avoid

- **Rust/wgpu pre-1.0 churn** (reject as base). Same cadence objection as libcosmic; the fallback renderer is the transferable part.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/iced-rs/iced
- Homepage/docs: https://book.iced.rs/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Iced"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland secondary
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
