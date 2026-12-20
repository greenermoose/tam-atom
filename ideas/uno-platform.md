# Uno Platform

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C declarative XAML WinUI API.
- **Principal developer:** nventive/Uno Platform.
- **Languages:** C#/.NET; XAML.
- **License:** Apache-2.0 core; Studio commercial.
- **Status:** Production 6/7.
- **Linux/Wayland:** Linux X11 Skia/framebuffer; no native Wayland found.
- **Source:** https://github.com/unoplatform/uno
- **Homepage/docs:** https://platform.uno/llms.txt

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Reimplements WinUI API** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Skia pixel-identical** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Hot reload** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: API compatibility layer idea; XWayland/.NET poor fit

## Things to avoid

- **Wayland as catalogued:** Linux X11 Skia/framebuffer; no native Wayland found — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/unoplatform/uno
- Homepage/docs: https://platform.uno/llms.txt
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Uno Platform"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo table
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
