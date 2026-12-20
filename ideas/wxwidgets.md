# wxWidgets

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** A full retained-mode native-wrapper.
- **Principal developer:** wxWidgets Team/community.
- **Languages:** C++.
- **License:** wxWindows Licence LGPL+exception for app binaries; linked GTK/Qt remain LGPL.
- **Status:** Active 3.3 dev/3.2 stable.
- **Linux/Wayland:** Indirect via wxGTK Wayland; no direct Wayland/GTK4 verified (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/wxWidgets/wxWidgets/issues/
- **Homepage/docs:** https://www.wxwidgets.org/

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

wxWidgets maps one C++ API to native controls on each platform (wxGTK on Linux). Its sizers, XRC resources and AUI docking are the catalogued ideas; on Linux it inherits GTK weight.

## Ideas worth taking

- **Sizers as named layout objects** (consider, P05). Another independent boxes-and-glue-like layout vocabulary; only useful if tam-atom's box API needs a second composition mode for forms.
- **XRC resources** (consider, after P08). XML-described resources loaded at runtime — same declarative-data family as GtkBuilder/LED/.lfm; judge together after P08.
- **AUI docking** (reject for now). Dockable IDE-style windows are not a Tamlinux window-set need; tam-pane owns window placement.

Catalog ideas for reference: One API mapping to native controls; XRC resources; AUI docking; sizers; huge catalogue.

Catalog relevance to Tamlinux: Native mapping/sizer/AUI ideas; inherits GTK weight on Linux

## Things to avoid

- **Native-wrapper inheritance** (reject as base). On Linux wxGTK brings GTK; no direct Wayland/GTK4 path verified in the catalog.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/wxWidgets/wxWidgets/issues/
- Homepage/docs: https://www.wxwidgets.org/
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "wxWidgets"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL source URL is issues page from worker results
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
