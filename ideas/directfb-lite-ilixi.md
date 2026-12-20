# DirectFB / LiTE / Ilixi

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** D embedded windowing toolkits.
- **Principal developer:** Denis Oliver Kropp; Tarik Sekmen Ilixi.
- **Languages:** C DirectFB/LiTE; C++ Ilixi.
- **License:** DirectFB LGPL; Ilixi LGPL-3.
- **Status:** Legacy 1.7.7; DirectFB2 successor separate.
- **Linux/Wayland:** Framebuffer/DRM heritage; Wayland rival not verified (PARTIAL in catalog — see verification note below).
- **Source:** https://github.com/deniskropp/DirectFB
- **Homepage/docs:** http://directfb.org

Tiny/immediate/embedded evidence. Mine for footprint, damage, layout-separation and debug-tooling ideas; judge against tam-atom's retained model and idle-in-poll energy rule.

## Ideas worth taking

- **Fusion IPC/shared memory** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **SaWMan WM** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **LiTE/Ilixi compositor apps as widgets** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Pre-Wayland embedded compositor IPC/app-as-widget

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/deniskropp/DirectFB
- Homepage/docs: http://directfb.org
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "DirectFB / LiTE / Ilixi"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (PARTIAL): PARTIAL three projects combined; Ilixi repo in worker search
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
