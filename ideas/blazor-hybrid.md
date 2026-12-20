# Blazor Hybrid

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** E web-as-toolkit boundary.
- **Principal developer:** Microsoft.
- **Languages:** C#/Razor HTML/CSS.
- **License:** MIT .NET/MAUI generally verify component.
- **Status:** Active MAUI/WPF/WinForms.
- **Linux/Wayland:** No MAUI Linux so no Wayland (PARTIAL in catalog — see verification note below).
- **Source:** no public source repo verified in the catalog pass — see verification note.
- **Homepage/docs:** https://learn.microsoft.com/aspnet/core/blazor/hybrid/?view=aspnetcore-10.0

Web-as-toolkit boundary. Mine only for embedding seams (system webview, permissions, embedder-controlled rendering); web content is not the tam-atom core.

## Ideas worth taking

- **Razor WebView C# in-process native APIs no JS bridge device** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Native+web rendering no JS system language idea; .NET not lean

## Things to avoid

- **Wayland as catalogued:** No MAUI Linux so no Wayland — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Homepage/docs: https://learn.microsoft.com/aspnet/core/blazor/hybrid/?view=aspnetcore-10.0
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "Blazor Hybrid"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL no single repo
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
