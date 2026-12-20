# libui-ng

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** A full retained-mode native-wrapper minimal.
- **Principal developer:** libui-ng community fork of libui.
- **Languages:** C; Objective-C; C++ parts.
- **License:** MIT.
- **Status:** Mid-alpha.
- **Linux/Wayland:** Via GTK3 Wayland (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/libui-ng/libui-ng
- **Homepage/docs:** https://libui-ng.github.io/libui-ng/

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

libui-ng is a tiny C ABI over native controls — the minimal-API end of Category A, mature enough as an API-shape reference, alpha as software. On Linux it goes through GTK3.

## Ideas worth taking

- **Tiny C API surface** (consider, principle). One small C header mapping to native controls is the reference for tam-atom's public API size (atom.h discipline, P09 freeze). Easy to bind from Lua 5.5 if that seam is ever built.
- **Area/draw canvas callback** (adopt, built). A dedicated custom-draw area with its own draw callback matches tam-atom's canvas widget (0.4.11) — independent convergence on the escape hatch.
- **Table model callbacks** (consider, built in P02 form). Row-count + fill callbacks = tam-atom's virtualized list; libui-ng corroborates the shape at minimal-API scale.

Catalog ideas for reference: Tiny C API over native controls; area/draw canvas; table model callbacks; Meson.

Catalog relevance to Tamlinux: Minimal C ABI easy Lua 5.5 binding; alpha+GTK costs

## Things to avoid

- **Alpha status + GTK3 cost** (reject as a base). Mid-alpha and GTK underneath; API-shape mining only.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/libui-ng/libui-ng
- Homepage/docs: https://libui-ng.github.io/libui-ng/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "libui-ng"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL founder not verified
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
