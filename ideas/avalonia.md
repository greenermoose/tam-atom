# Avalonia

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** C declarative XAML/MVVM own renderer.
- **Principal developer:** AvaloniaUI OU.
- **Languages:** C#/.NET; XAML.
- **License:** MIT framework; XPF/pro tooling commercial adjacent.
- **Status:** Production 12.x.
- **Linux/Wayland:** X11 default; native Wayland 12.1 official; DRM/framebuffer (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/AvaloniaUI/Avalonia
- **Homepage/docs:** https://avaloniaui.net/avalonia

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **XAML/MVVM templates** (consider, after P08). Avalonia is the .NET declarative line: templates + view-models. Same after-P08 declarative family; its new native Wayland (12.1, catalogued, untested here) is a fact to re-verify if ever relevant.
- **DRM/framebuffer fallback backend** (consider, boundary). A desktop toolkit shipping a bare-DRM backend corroborates the Agar/Clay boundary interest in non-Wayland fallbacks; tam-pane remains the display path.

Catalog ideas for reference: XAML templates/styles; Skia; framebuffer embedded; AT-SPI2.

Catalog relevance to Tamlinux: DRM fallback/declarative templates; .NET footprint, new Wayland test tam-pane

## Things to avoid

- **.NET runtime weight** (reject as base).
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/AvaloniaUI/Avalonia
- Homepage/docs: https://avaloniaui.net/avalonia
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Avalonia"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL Wayland very recent not run-tested
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
