# .NET MAUI

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C declarative native handlers.
- **Principal developer:** Microsoft/.NET Foundation.
- **Languages:** C#/.NET; XAML.
- **License:** MIT.
- **Status:** Production Android/iOS/Windows/Mac.
- **Linux/Wayland:** No official Linux; experimental GTK4/Avalonia backends.
- **Source:** https://github.com/dotnet/maui
- **Homepage/docs:** https://dot.net/maui

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **Handler mapping virtual to native controls** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Single-project multi-target** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Handler seam Ta backends; not Linux toolkit adopt

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/dotnet/maui
- Homepage/docs: https://dot.net/maui
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` ".NET MAUI"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified Microsoft Learn
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
