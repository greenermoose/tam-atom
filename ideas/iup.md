# IUP

Evidence: catalog-deep notes compiled 2026-12-20 from the 2026-12-19 catalog row and research doc (primary sources checked that day), plus the standout assessment below. Not source-read in this pass unless stated; re-check the primary source before acting.

## What it is

- **Catalog category:** A full retained-mode native-wrapper scriptable.
- **Principal developer:** Tecgraf/PUC-Rio with Petrobras; Antonio Scuri.
- **Languages:** C; C++ parts; Lua IupLua; LED.
- **License:** MIT (Tecgraf).
- **Status:** Active 3.32 in worker sources.
- **Linux/Wayland:** Via GTK driver; Wayland quality unverified.
- **Source:** https://sourceforge.net/p/iup/iup/
- **Homepage/docs:** https://iup.sourceforge.net/en/attrib/iup_globals.html

Mined against tam-atom's widget/layout/API surface (P01-P05 built or planned). Judge every idea against C17, libc+libtam only, software damage-only rendering, and Wayland-first on tam-pane.

IUP (Tecgraf/PUC-Rio) is the highest Lua-relevance toolkit in the catalog: one attribute-string API over native controls, callable identically from C, Lua (IupLua) and its LED dialog language, with TeX-like boxes-and-glue layout. It is a native-wrapper, so on Linux it inherits GTK weight and its Wayland quality is unverified in the catalog.

## Ideas worth taking

- **One attribute API across C and Lua** (consider, Lua seam — the catalog's top candidate). Set/get attributes by name on any element is exactly the shape a Lua table layer over tam-atom widgets would take. Before any reliance: verify IupLua against PUC Lua 5.5 (not LuaJIT) and check the GTK driver's Wayland state under tam-pane-class compositors.
- **Boxes-and-glue layout** (consider, P05). TeX-style glue (stretch/shrink with natural size) independently corroborates the GTK measure/allocate + EFL weight arithmetic tam-atom built; worth a look only if P05 forms expose box weaknesses.
- **LED dialogs as data** (consider, after P08, with qt-quick.md). A dialog-description language compiled to the same attribute API — the lightweight end of declarative UI, no JS, no scene graph.
- **Prototype-style Lua inheritance** (consider, Lua seam). IUP's Lua objects use prototypes; the same trick fits Lua tables-as-widgets without a class system (cf. Self/Morphic row).

Catalog ideas for reference: Boxes-and-glue TeX-like layout; attribute-string API across C/Lua/LED; prototype Lua inheritance; native controls; LED dialogs.

Catalog relevance to Tamlinux: Highest Lua relevance; attribute API+boxes/glue map to Lua 5.5/5.4 Ta; verify IupLua vs PUC Lua not LuaJIT

## Things to avoid

- **Wayland as catalogued:** Via GTK driver; Wayland quality unverified — tam-pane is Wayland-first; X11/XWayland-only or unverified support is a cost, not a detail.
- **Native-wrapper weight on Linux** (reject as a base). Via-GTK means glib/GTK arrive with it; tam-atom exists to avoid exactly that stack.
- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://sourceforge.net/p/iup/iup/
- Homepage/docs: https://iup.sourceforge.net/en/attrib/iup_globals.html
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "IUP"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Repo SVN browse URL verified in coordinator search
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
