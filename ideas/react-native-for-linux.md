# React Native for Linux

Evidence: starter/catalog notes compiled 2026-12-20 from the 2026-12-19 catalog row (primary-source research that day; verification flags preserved below). Not source-read in this pass. Check the primary source before acting on any claim.

## What it is

- **Catalog category:** C React Fabric retained.
- **Principal developer:** react-native-linux contributors.
- **Languages:** TypeScript; Hermes; C++ Fabric/Skia.
- **License:** MIT.
- **Status:** Pre-alpha M1 2026.
- **Linux/Wayland:** Native Wayland Skia/Vulkan; text-input-v3 IME; no GTK/Qt/webview.
- **Source:** https://github.com/react-native-linux/react-native-linux
- **Homepage/docs:** https://github.com/react-native-linux/react-native-linux

State-model evidence. Mine for the retained-vs-immediate and declarative-vs-codefirst choice; judge any Lua seam as Lua 5.5 written 5.4-compatible (no LuaJIT/5.1 pins).

## Ideas worth taking

- **GPU-first RN platform** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Bridgeless architecture** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Damage tracking** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.
- **Focus model** (consider). Fits idea-mining only; needs Fred's view or a P05-P09 home before any adopt verdict.

Catalog relevance to Tamlinux: Modern declarative direct Wayland proof; JS/Vulkan far lean Lua

## Things to avoid

- **Adoption weight:** tam-atom links only libc, libm and libtam and renders retained software damage-only; adopting this stack wholesale would contradict arch/principles.md. Idea-mining only unless Fred decides otherwise.

## Where to look

- Source: https://github.com/react-native-linux/react-native-linux
- Homepage/docs: https://github.com/react-native-linux/react-native-linux
- Catalog row: `linux-graphical-toolkits-2026-12-19.csv` "React Native for Linux"; research doc: `linux-graphical-toolkits-research-2026-12-19.md`.
- Verification note (catalogued): Verified repo status new
- tam-atom surface to judge against: `arch/principles.md`, `arch/rendering.md`, `plans/P05-controls-and-forms.md` to `P09-one-stack.md`, `ROADMAP.md`.
