# Graphical toolkits for Linux — market research and idea catalog

**Date:** 2026-12-19  
**For:** Fred / Tamlinux (Ta / tam-atom, tam-pane Wayland compositor, tam-last)  
**Companion spreadsheet:** `linux-graphical-toolkits-2026-12-19.csv` (same directory)

## Scope — Fred's answers, not defaults

Fred answered the scope questions on 2026-12-19:

1. **Idea-mining for Ta is the centre — confirmed.** This is *not* an adoption
   shortlist, and it does not revive the closed EFL vs GTK vs FLTK bench.
   Nothing here is a recommendation that Tamlinux adopt Qt, GTK, or any other
   toolkit named.
2. **Must-not-miss: Qt, GTK, and EGL.** Qt and GTK are covered below as full
   toolkits (and as separate Qt Widgets / Qt Quick rows in the CSV); EGL is
   covered thoroughly in the labelled boundary/lower-layer section, with a
   plain explanation of what it is and is not.
3. **Historical and adjacent non-Linux systems stay in**, as labelled
   boundary/influence (Category F), not as Linux toolkits.

Other defaults stood: Wayland-first (X11/historical labelled), lean/fast on
old hardware, Lua 5.5 written 5.4-compatible as the scripting seam to judge
against (LuaJIT/Lua 5.1 pins flagged as conflicts), pure language bindings
with no distinct idea excluded, window managers/compositors excluded as
toolkits except as boundary explanation.

## Coverage (script-verified from the CSV)

Parsed with Python's `csv` module after writing; header asserted, no
duplicate names (case-insensitive), every non-empty URL starts with `http`,
and every row has name, principal developer, languages, and either a source
repo URL or an explicit verification note explaining its absence.

| Category | Rows |
|---|---:|
| A — Full retained-mode widget toolkits/frameworks | 19 |
| B — Desktop-environment / convergent layers | 18 |
| C — Modern declarative / reactive / Elm-architecture | 33 |
| D — Immediate-mode / game / embedded / tiny | 29 |
| E — Web-as-toolkit / HTML-CSS native | 15 |
| F — Historical / influential / adjacent (labelled) | 25 |
| **Subtotal, toolkit/idea rows (A–F)** | **139** |
| G — Boundary lower layers people mistake for toolkits (separate count) | 45 |
| **Total rows** | **184** |

- Rows with no public source repo URL (empty field + note): **32** — mostly
  proprietary (Sciter, Silica, Qt for MCUs, emWin/TouchGFX/Embedded Wizard),
  historical (NeWS, InterViews, BeOS, NeXTSTEP…), or spec/standard rows.
- Rows flagged partial verification in `verification_notes`: **102**. That is
  honest, not a defect to hide: for the long tail, one field (usually exact
  Wayland maturity, founder vs maintainer, or a licence variant) could not be
  verified against a primary source in this pass. Treat those fields as
  leads, not facts.
- The long tail is **sampled, not a census**. Nothing was run-tested under
  tam-pane. Performance/footprint is **unbenchmarked** throughout; where a
  size claim appears in the CSV it is the project's own claim, labelled as
  such, with no common accounting basis.

## Plain English: what a graphical toolkit is — and is not

A **graphical (widget) toolkit** is the library an application uses to build
its user interface: windows' contents, buttons, text fields, lists, menus,
layout, theming, keyboard/mouse/touch handling inside the window, text
editing, clipboard and drag-and-drop participation, accessibility exposure,
and usually dialogs. Examples: Qt Widgets, GTK 4, FLTK, Tk, EFL/Elementary,
Slint, Iced.

It is **not**:

- the **compositor/window system** (tam-pane, wlroots-based compositors,
  Mir, Smithay-based compositors) — that owns the screen, places windows,
  routes input between applications, and composites buffers;
- the **windowing protocol** (Wayland, X11) — the wire language between
  application and compositor;
- a **graphics API** (OpenGL ES, Vulkan) — drawing triangles/pixels;
- the **glue** between a graphics API and the window system (**EGL**, GLX,
  Vulkan WSI) — see below;
- a **2D renderer** (Skia, Cairo, Blend2D, Pixman, NanoVG, ThorVG, Vello) —
  draws shapes/text into a buffer, knows no buttons;
- a **text stack** (FreeType, HarfBuzz, Pango, Fontconfig, FriBidi, ICU) —
  fonts, shaping, layout of text; a toolkit *uses* these;
- a **multimedia/windowing shim** (SDL, GLFW, SFML, raylib, Allegro) —
  opens a window and reads input for games; no widget set (raygui/Dear ImGui
  bolted on top are the toolkit-like part);
- **desktop integration services** (xdg-desktop-portal, AT-SPI/AccessKit,
  libdecor, layer-shell bindings) — contracts a toolkit/shell must honour.

### Where things sit (text stack diagram)

```
  Application (e.g. a Tamlinux app, a GTK app, a game)
    │
    ├─ Toolkit / UI layer ......... Qt, GTK, FLTK, Slint, Iced, Dear ImGui,
    │                               Ta (Tamlinux's own), Electron/Tauri (web)
    │     uses ↓
    ├─ Text stack ................. Fontconfig → FreeType → HarfBuzz
    │                               (+ FriBidi/Pango/ICU for layout/bidi)
    ├─ 2D renderer (optional) ..... Skia / Cairo+Pixman / Blend2D / ThorVG
    ├─ Graphics API ............... OpenGL ES / OpenGL / Vulkan
    │     glued to window system by ↓
    ├─ EGL (or GLX on X11, Vulkan WSI)   ← context + surface + present
    │     buffers shared as dma-buf ↓
  Wayland protocol (libwayland) ── xdg-shell, layer-shell, text-input-v3,
    │                               input-method-v2, fractional-scale, …
  Compositor ...................... tam-pane (Fred's), wlroots/Smithay/Mir
    │                               based compositors for comparison
    ├─ libinput (devices) · libxkbcommon (keymaps) · libseat (device access)
    ├─ Mesa: EGL/GLES/Vulkan drivers, GBM buffer allocation, libglvnd dispatch
    └─ DRM/KMS (libdrm) → kernel → displays;  PipeWire for capture streams

  Side contracts: xdg-desktop-portal (+ backend), AT-SPI/AccessKit,
  libdecor (client decorations), gtk-layer-shell / layer-shell-qt.
```

### EGL, thoroughly (must-not-miss, boundary layer)

**EGL is not a widget toolkit.** It has no buttons, no windows of its own, no
layout, no text, no input. EGL is a Khronos specification for the *adapter
plug* between a rendering API (OpenGL ES, OpenGL, and via extensions other
APIs) and the native windowing/buffer system underneath.

Concretely, EGL does four jobs:

1. **Context creation** — create/destroy an OpenGL ES/OpenGL context and make
   it current on a thread (`eglCreateContext`, `eglMakeCurrent`).
2. **Config selection** — choose a framebuffer configuration: colour depth,
   alpha, depth/stencil, samples (`eglChooseConfig`).
3. **Surface binding** — attach rendering to a destination: a Wayland
   `wl_surface` (via `EGL_PLATFORM_WAYLAND_KHR`), an X11 window, a GBM
   buffer object for direct KMS scanout (`EGL_PLATFORM_GBM_KHR`), or nowhere
   at all (surfaceless / device platforms, for headless rendering).
4. **Presentation and synchronisation** — swap/present finished buffers
   (`eglSwapBuffers`), swap interval, and fence sync (`EGL_KHR_fence_sync`,
   native fence FDs), plus `EGLImage` / dma-buf import-export extensions
   (`EGL_EXT_image_dma_buf_import` and friends) that let a compositor and a
   client share GPU buffers zero-copy — the mechanism under Wayland
   `zwp_linux_dmabuf_v1`.

Its relatives in Category G: **GLX** is the older X11-only equivalent (GL
context tied to X visuals/windows; relevant to tam-pane only through
XWayland clients). **Vulkan WSI** (`VK_KHR_wayland_surface`,
`VK_KHR_swapchain`) is the Vulkan counterpart, but explicit: the app itself
acquires, renders, and presents swapchain images instead of EGL hiding that
behind a swap call. **ANGLE** re-implements EGL/GLES on top of
Vulkan/Metal/D3D/desktop GL, which is how browsers get consistent GLES;
**libglvnd** is the dispatch front door (`libEGL.so`) that routes calls to
Mesa or a vendor driver so they can coexist; **Mesa** is the usual Linux
implementation of EGL/GLES/Vulkan plus GBM.

For Tamlinux the conclusion is boring and important: **keep EGL** (via
Mesa/libglvnd, as the earlier wlroots-dependency map already proposed).
tam-pane and every GL client depend on it; reimplementing it buys nothing.
The interesting design surface is *above* EGL (what Ta draws and how damage
is tracked) and *beside* it (dmabuf/syncobj handling so clients present
without copies or tearing).

## The big two, thoroughly: Qt and GTK

### Qt (Widgets and Qt Quick are different idea-carriers)

- **Principal developer/owner:** The Qt Company (commercial owner/maintainer;
  Qt originated at Trolltech). Community contributions under CLA; KDE is the
  largest free-software user and a governance counterweight, not the owner.
- **Languages:** C++ core; QML + JavaScript for Qt Quick; Python via
  PySide (official) — bindings are not separate rows here.
- **Source:** qtbase (Core/Gui/Widgets) and qtdeclarative (QML/Quick) on
  code.qt.io; many modules, each with its own licence — check per module.
- **Licence trap, verified:** Qt Widgets is commercial **or** LGPL-3.0-only
  **or** GPL-2.0; some other modules (Qt Quick 3D, Timeline, QML Compiler,
  Qt Wayland Compositor) are GPL-3.0-only/commercial; tools are GPL-3.0 with
  exception; **Qt for MCUs is commercial-only** (separate Category B row).
  "Qt is LGPL" is not a safe sentence without naming the module.
- **Wayland:** yes, via the Qt Wayland platform plugin; layer-shell via
  KDE's layer-shell-qt (private-API coupling, rebuild per Qt release).
- **Ideas worth mining for Ta:** model/view with delegates (one data model,
  many presentations); dock widgets and main-window chrome as toolkit
  primitives; Graphics View retained scene; signals/slots (typed,
  inspectable event wiring — a Lua-table analogue is plausible);
  property bindings, states and transitions in QML (declarative UI separate
  from logic, hot-reloadable); anchors layout; ValueTree-like observable
  data in JUCE is the same family. **Anti-model:** sheer size, C++-only
  core, JavaScript (not Lua) as the declarative language, GPU scene graph
  assumptions that may not suit the oldest GPUs, and licence complexity for
  a small free-software desktop that wants simple redistribution.

### GTK 4 (+ libadwaita as a separate row)

- **Principal developer:** GNOME Project community (GTK began as the GIMP
  toolkit); corporate contributors (Red Hat, Igalia, Purism/Canonical
  historically) but community-governed, no single commercial owner.
- **Languages:** C with GObject; CSS-like styling; Vala as a first-class
  authoring language in the GNOME world; bindings generated from GObject
  introspection (Python, Rust via gtk4-rs/Relm4, JavaScript, Lua via
  introspection bindings — version/LuaJIT pin must be checked before any
  reliance, per Fred's Lua 5.5/5.4-compatible rule).
- **Source:** gitlab.gnome.org/GNOME/gtk; libadwaita, Pango, AT-SPI in the
  same GNOME GitLab.
- **Licence:** LGPL-2.1-or-later (some Apache files) — simpler than Qt's
  per-module matrix, still LGPL obligations on redistribution.
- **Wayland:** native GDK Wayland backend is the reference implementation
  many compositors test against; also X11/Broadway/Win32/Quartz backends.
- **Ideas worth mining:** GSK scene graph with snapshot/render nodes
  (record drawing as a tree, replay on Vulkan/GL/software — directly
  relevant to damage-aware rendering in tam-pane/Ta); GtkBuilder UI files
  (declarative widget trees as data); GObject introspection (one API
  description generating bindings and docs); event controllers and gestures
  as composable objects instead of monolithic widget callbacks;
  libadwaita's adaptive breakpoints (sidebar collapses to navigation stack
  by width — HIG encoded as widgets, useful on small old-laptop screens);
  Granite (elementary) shows the small-companion-library scope done well.
  **Anti-model:** the full GLib/GObject/Pango/Cairo stack weight, GNOME HIG
  gravity (libadwaita apps look like GNOME apps), and C/GObject ceremony
  where Tamlinux wants C + Lua tables.

### EFL, briefly (the third historical pole)

Enlightenment Foundation Libraries / Elementary: C, mixed
BSD/LGPL/GPL per library, Evas retained scene graph tuned for embedded,
Edje declarative theme/layout files, software-renderer fallback, Wayland and
DRM/KMS backends. Of the big three it is conceptually closest to Tamlinux's
lean/old-hardware/theme-as-data instincts, and its niche status is itself
data: technical fit does not create an ecosystem. Check any elua/Lua
binding against the Lua 5.5 rule (historical LuaJIT options would break it).

## Market landscape: who actually uses what

- **GNOME/GTK** is the default free-desktop centre of gravity: GNOME,
  elementary/Pantheon (Granite), Budgie, Xfce (libxfce4ui), Phosh on phones.
  Mindshare among new Linux desktop developers is high; the cost is
  accepting GNOME's design direction (libadwaita) or fighting it.
- **KDE/Qt** is the other pole: Plasma (desktop + Mobile, Kirigami),
  Maui/Nitrux, Deepin DTK, UKUI, Sailfish Silica (proprietary), Lomiri
  (UBports). Qt also dominates commercial/embedded HMI (automotive, medical,
  industrial) — that commercial base funds development and creates the
  dual-licence traps.
- **Embedded/appliance:** LVGL (MIT, tiny, now with Wayland/DRM drivers) is
  the breakout; Qt for MCUs, TouchGFX (STM32-locked), emWin, Embedded
  Wizard, GUIX, MiniGUI, AWTK, DALi/Tizen (Samsung TVs) fill industrial
  niches, mostly proprietary or silicon-tied. Lesson: designers/codegen and
  partial-framebuffer rendering matter more there than widget breadth.
- **Rust newcomers:** Iced (COSMIC/libcosmic is its flagship), egui
  (tooling/debug UIs), Slint (commercial embedded/desktop, tri-licence),
  GPUI (Zed), Xilem/Masonry + Vello (Linebender research), Floem, Vizia,
  Makepad, Dioxus. Energy is real, stability is not yet: pre-1.0 breaking
  releases are normal, GPU-first rendering (wgpu/Vello) is common and
  questionable on old hardware, and accessibility/text are the usual gaps
  (AccessKit/Parley exist precisely to close them).
- **Go:** Fyne (whole desktop: Tyde/FyshOS) and Gio (immediate-mode op-list,
  Wayland-native) — small but complete; cgo/GL and X11 heritage are Fyne's
  caveats.
- **Managed/JVM:** Avalonia (MIT, XAML, now native Wayland in 12.1 per its
  site — very recent, untested here), Uno (WinUI API, XWayland), JavaFX
  (XWayland; Wakefield working on native Wayland AWT/Swing), Compose
  Multiplatform (Kotlin/JVM), .NET MAUI (honestly: no official Linux).
  Footprints exclude them from a lean core; their declarative/template and
  handler-seam ideas transfer.
- **Web wrappers:** Electron (bundled Chromium+Node) is the compatibility
  fact of life; Tauri/Wails/Neutralino/Photino use the system webview
  (WebKitGTK on Linux) for far smaller binaries; NW.js and CEF are legacy/
  embedding variants. WebKitGTK vs WPE WebKit is the key Linux fork: GTK
  dependency vs embedder-controlled Wayland/DRM/headless. Ladybird (alpha,
  Qt UI, independent engine) and Servo (Rust, embedding maturing) are hopes,
  not plans; Verso archiving shows the engine-to-browser gap.
- **Games/tools:** Dear ImGui is the de facto debug/tooling UI; Nuklear,
  microui, Clay, raygui, DVUI cover tiny/immediate niches; RmlUi, CEGUI,
  MyGUI, Noesis, Gameface cover HTML/XAML-in-engine.
- **Long-lived small toolkits:** FLTK, Tk, wxWidgets, FOX, IUP, Ultimate++,
  Lazarus LCL, fpGUI/MSEgui (Pascal), GNUstep, Agar — proof that a small
  retained toolkit can live for decades on a niche, and that Wayland
  support is the current survival test (FLTK and Tk-dev have it; FOX, Nana,
  JUCE, fpGUI/MSEgui are X11/XWayland stories in this pass).

**Governance/bus-factor patterns:** single-company dual-licence (Qt, Slint,
JUCE, Sciter), foundation/community (GTK/GNOME, KDE, Flutter/Google with
community embedders, Electron/OpenJS), single maintainer (Dear ImGui, Clay,
Nuklear, Gio, FLTK's small group, FOX), vendor-locked (TouchGFX/STM32,
Silica/Jolla, DALi/Samsung), and research lineages that died of
over-abstraction (Fresco/Berlin/CORBA, MeeGo Touch). For Tamlinux the
relevant question is not "which is best" but "which ideas survive contact
with one maintainer, C + Lua, and old laptops."

**Licensing models seen:** permissive (MIT/BSD/Apache/Zlib — most Rust/Go/
tiny C), LGPL library (GTK, EFL parts, wxWidgets with exception, FLTK with
exceptions, Lazarus modified LGPL), GPL (Lomiri shell, Phosh, MiniGUI dual),
dual commercial/copyleft traps (Qt per-module, JUCE AGPL/commercial, Slint
tri-licence, Sciter/Ultralight/Noesis/Gameface proprietary, Avalonia MIT
core with commercial XPF/tooling beside it), and silicon-tied free
(TouchGFX). The CSV flags each trap in its row; verify again before any
redistribution decision — this report is not legal advice.

## Idea taxonomy: what a toolkit should provide — a checklist for Ta

Proposals/checklist only; none of this is recorded as Fred's decision.

1. **Wayland integration:** xdg-shell popups/positioners, layer-shell for
   panels, fractional scaling, text-input-v3 + input-method-v2 (IME via
   Fcitx5/IBus, per the earlier IME survey), primary selection, drag-and-drop,
   xdg-activation, server- vs client-side decorations (libdecor fallback),
   damage regions, explicit sync (linux-drm-syncobj), dmabuf buffers.
2. **Rendering:** retained scene/snapshot tree *or* immediate draw lists
   *or* op lists — pick consciously (GSK, Dear ImGui, Gio are the three
   clean examples); software fallback for old/absent GPUs (EFL, Iced
   tiny-skia, libcosmic softbuffer, LVGL partial framebuffer, Blend2D JIT
   CPU); HiDPI/fractional scale; colour management awareness.
3. **Layout:** boxes-and-glue (IUP), anchors (QML), flex (Clay, CSS),
   constraints (Garnet/Amulet, DALi), geometry managers (Tk pack/grid/place),
   adaptive breakpoints (libadwaita/libhandy, Kirigami PageRow).
4. **Widget set:** the boring complete core (button/entry/list/tree/table/
   menu/dialogs) plus virtualised lists/tables (Vizia, Relm4 factories),
   canvas/custom-draw escape hatch (Tk canvas, libui area, FLTK), dock/
   sidebar/header-bar patterns (Qt, libadwaita).
5. **Text:** shaping (HarfBuzz), bidi (FriBidi), line breaking, font
   fallback (Fontconfig), editing model (selection, undo — Amulet's undo-as-
   primitive), IME composition display, spell/emoji hooks left to apps.
6. **Accessibility:** an accessibility tree from day one (AccessKit → AT-SPI
   is the cheap path for custom-drawn UI; GTK/Qt do it natively; immediate-
   mode toolkits mostly don't — the gap Ta must not inherit).
7. **Theming/HiDPI:** theme as data (Edje, CSS, Maui/Kirigami tokens,
   Deepin design tokens), dark/light, icon theme lookup, cursor theme,
   platform-theme plugin seam (UKUI) so Ta apps inherit tam-pane's look.
8. **Input:** pointer/touch/tablet/gestures (GTK controllers, Kivy
   multitouch, Silica pulley/cover gestures, OPEN LOOK Adjust button),
   key dispatch/actions (GPUI, CLIM command tables), focus model visible
   and keyboard-complete.
9. **Clipboard/drag-drop/portals:** file dialogs and screen capture through
   xdg-desktop-portal backends, not toolkit-private dialogs, where
   sandboxing matters; drag data types; primary selection.
10. **Animation:** property animation/states/transitions (QML, DALi,
    Flutter), but damage-gated and disable-able on old hardware.
11. **State model:** retained tree (Qt/GTK), immediate mode (ImGui/egui/
    Gio/DVUI), Elm MVU (Iced/Relm4/libcosmic/Elm), fine-grained signals
    (Floem/Leptos/Sycamore family), declarative bindings (QML/Slint/Kv),
    presentations — typed, clickable output objects (CLIM; the single most
    Tamlinux-shaped historical idea for tam-last/file/tag views).
12. **Data binding/models:** Qt model/view delegates, JUCE ValueTree,
    FOX data targets, JavaFX properties, Avalonia templates.
13. **i18n:** message catalogues, RTL mirroring, locale formatting (ICU is
    the heavy reference; take slices), plural rules.
14. **Icons/printing:** SVG icon rendering (ThorVG/resvg/librsvg paths),
    print/PDF via Cairo-style recording surfaces if ever needed.
15. **Footprint/startup:** arena allocation/no-malloc layout (Clay),
    single-header/tiny cores (Nuklear, microui), AOT-compiled declarative UI
    (Qt for MCUs, Slint), static-link friendliness (FLTK, Guichan).
16. **Lua seam:** attribute-table APIs (IUP/IupLua — verify PUC Lua 5.5, not
    LuaJIT), prototype objects fitting Lua tables (Self/Morphic, IUP),
    backend-as-table-of-functions (Monomer), effects-as-data + ports (Elm)
    for the compositor scripting boundary, live inspectability (Morphic,
    Makepad live design) with bounded power (NeWS warning).
17. **Testing/tools:** headless test driver + software renderer (Fyne),
    deterministic executor (GPUI), introspection (GTK, Tk widget commands),
    hot reload/preview/LSP (Slint, Flutter, Dioxus subsecond), designer/
    builder generating data not code (GtkBuilder, FLUID, fdesign, TAE
    WorkBench, GUIX/LVGL designers).
18. **Docs/examples/security:** runnable examples per widget, capability/
    permission manifests for embedded/web content (Tauri), sandboxing
    (WebKitGTK bubblewrap), no same-context native access (NW.js anti-model).

## Category standouts (why they are in the catalog)

- **A:** FLTK (lean, native Wayland, static-friendly), Tk (script-first +
  canvas), IUP (Lua-native attribute API), EFL (embedded scene graph +
  software fallback), Lazarus LCL (widgetset/backend split), libui-ng
  (tiny C ABI). Qt/GTK above.
- **B:** libadwaita/libhandy (adaptive containers), Kirigami (PageRow),
  libcosmic (Elm MVU + applet model + softbuffer), Phosh (shell-as-Wayland-
  client split), Silica (covers/pulley menus, proprietary), Qt for MCUs
  (AOT declarative, commercial-only).
- **C:** Slint (compiled declarative DSL, embedded→desktop, licence trap),
  Iced/egui (Elm vs immediate in Rust), Xilem/Masonry (view diff over
  retained tree), Gio (op-list, caller-owned state), GPUI (actions/tests),
  Flutter (embedder seam), Avalonia (DRM fallback, new Wayland), Elm
  (effects-as-data origin).
- **D:** Dear ImGui (draw-list seam), Nuklear/microui (tiny C), Clay
  (layout-only arena engine — outstanding Ta fit as an idea), LVGL
  (embedded→Wayland bridge), Agar (toolkit-as-WM), RmlUi (HTML/CSS without
  a browser, Lua plugin), DVUI is in C (low-framerate immediate), Notcurses
  (damage/diff planes for tam-last).
- **E:** Tauri (Tao/Wry/Tauri separation + permissions), WPE WebKit
  (GTK-free webview), Chromium Views/Aura/Ozone (layering tam-pane must
  satisfy), WebUI (browser-as-GUI for utilities), Ladybird/Servo (engine
  hopes, honestly labelled alpha/prototype).
- **F:** CLIM presentations, Plan 9 libdraw minimalism, Arcan/Durden
  (Lua compositor cousin), OPEN LOOK pushpins/Adjust, NeXTSTEP Services +
  live objects, Morphic/Self prototypes-for-Lua, Garnet constraints,
  Fresco over-abstraction warning, Haiku kits/threaded windows.
- **G:** EGL/GLX/Vulkan WSI (presentation glue), Pixman (regions/damage),
  HarfBuzz+FriBidi+FreeType+Fontconfig (text floor), AccessKit/AT-SPI,
  portal/libdecor/layer-shell (shell contracts), wlroots/Smithay/Mir
  (compositor comparators, not toolkits), Mesa/libglvnd/GBM/libdrm/
  libinput/libseat/libxkbcommon/libwayland (keep-list plumbing).

## Comparison of the big few (unbenchmarked)

Footprint numbers are **not** given: no sourced, like-for-like accounting
(full dependency closure, warm/cold RSS, same app) was found in this pass,
and inventing a table would mislead. "Lean/heavy" below is qualitative
architecture, not measurement.

| Toolkit | Model | Language(s) | Wayland | Licence | Qualitative weight |
|---|---|---|---|---|---|
| Qt Widgets | Retained tree | C++ | Yes (plugin) | Commercial/LGPL-3/GPL-2 per module | Heavy, complete |
| Qt Quick/QML | Declarative scene graph | C++/QML/JS | Yes | LGPL-3/commercial, some GPL-3 modules | Heavy, GPU-leaning |
| GTK 4 + libadwaita | Retained tree, GSK snapshots | C/GObject, CSS | Native reference | LGPL-2.1+ | Heavy, GNOME-shaped |
| EFL/Elementary | Retained scene graph | C | Yes + DRM/fb | Mixed BSD/LGPL/GPL | Lean for its class, niche |
| FLTK | Retained, self-drawn | C++ | Native since 1.4 | LGPL + exceptions | Lean |
| Slint | Compiled declarative DSL | Rust core, .slint | winit/Qt/linuxkms | GPL-3 / royalty-free / commercial | Lean-to-mid, embedded story |
| Iced | Elm MVU | Rust | winit; tiny-skia fallback | MIT | Mid; wgpu default heavy |
| egui | Immediate mode | Rust | eframe/winit | MIT/Apache | Lean core, redraw cost |
| Flutter | Declarative, own renderer | Dart + C++ engine | GTK3 embedder | BSD-3 | Heavy engine/VM |
| Electron | Web (bundled Chromium) | JS/TS + C++ | Ozone/Wayland | MIT + Chromium terms | Heaviest |
| Tauri | Web (system webview) | Rust + JS | WebKitGTK | MIT/Apache | Mid; webview is the weight |

## Lessons / proposals for Ta (labelled proposals, not decisions)

1. **Steal Clay's separation, not a toolkit:** a small C layout engine
   (arena-allocated, render-primitive output) under Lua-declared trees,
   with tam-pane/Ta owning rendering and damage. Nuklear/microui/Gio show
   the same seam at widget level.
2. **Two state models, consciously:** retained tree for real applications
   (accessibility, IME, text editing live there), immediate mode for
   tam-pane debug/overlay/tool panels (Dear ImGui/egui/DVUI pattern,
   damage-gated so idle costs nothing).
3. **Presentations for Tamlinux output:** CLIM's typed clickable output in
   tam-last, file and tag views — output objects remember what they are.
4. **Adaptive layout rules as data:** libadwaita breakpoints / Kirigami
   PageRow / libhandy containers, expressed in Lua tables, for small
   old-laptop screens and whole-set window switching.
5. **Accessibility and IME are floor, not features:** AccessKit→AT-SPI and
   text-input-v3/input-method-v2 from the first Ta widget, because
   retrofitting either is where custom toolkits die.
6. **Keep the G list boring:** EGL/Mesa/libglvnd/GBM/libdrm/libinput/
   libseat/libxkbcommon/libwayland/HarfBuzz/FreeType/Fontconfig/FriBidi —
   reimplementing solved plumbing is how lean projects get heavy.
7. **Licence hygiene as design:** per-module traps (Qt, Slint, JUCE) are a
   redistribution risk for a small desktop; permissive or clearly-LGPL
   components only, verified per component, if anything is ever adopted.
8. **Live inspectability, bounded:** Morphic/Makepad-style inspect-and-tweak
   for the desktop itself, with Elm ports/effects-as-data discipline at the
   Lua↔compositor boundary (NeWS is the warning label).

## Open questions for Fred

1. Should Ta's primary model be retained-tree with an immediate-mode
   overlay mode (proposal 2), or immediate-first with retained text/
   accessibility islands?
2. Is a Clay-like layout-only C core under Lua declarations attractive, or
   should layout live entirely in Lua?
3. How much web content must Tamlinux host natively — WPE WebKit embedder,
   WebKitGTK dependency, browser-as-GUI (WebUI pattern), or none?
4. Which historical ideas deserve a prototype first: CLIM presentations,
   OPEN LOOK pushpins/Adjust, Silica covers, or Morphic live inspection?
5. Any category to deepen next (e.g. text/IME/accessibility toolkits only,
   or embedded designers/codegen), or names you expected that are missing?

## Methodology and limitations

- Five worker researchers fanned out by category (A+B, C, D, E+F, G),
  verifying against primary sources (official sites/repos) via web search/
  fetch on 2026-12-19; the coordinator deduplicated (Dear ImGui, Clay,
  Agar, Motif each appeared twice), pruned tangential rows (pure bindings,
  mobile-only bridges, duplicate signal libraries), spot-checked missing
  repos (Qt qtbase, IUP SourceForge SVN, Lazarus GitLab; FOX has tarball
  distribution with no verified public repo), and wrote both deliverables.
- Status/licence/version claims are as found that day; several projects
  report 2026 releases that could not be independently run-checked.
  Partial-verification flags (102 rows) mark exactly where confidence ends.
- Long tail sampled, not census; nothing run-tested under tam-pane;
  performance/footprint unbenchmarked; licence summaries are research
  notes, not legal advice. No adoption or decision by Fred is claimed.

## Sources (selection; full per-row URLs are in the CSV)

- Qt Widgets docs/licensing: https://doc.qt.io/Qt-6.12/qtwidgets-index.html
- Qt base source (qtbase log): https://code.qt.io/cgit.cgi/qt/qtbase.git/log/?id=6b5c8c3e99696cbaef1aa6d8689b5456dcf3502f
- GTK: https://www.gtk.org · https://gitlab.gnome.org/GNOME/gtk
- libadwaita: https://gitlab.gnome.org/GNOME/libadwaita.git
- EFL: https://github.com/Enlightenment/efl
- FLTK: https://github.com/fltk/fltk
- IUP: https://sourceforge.net/p/iup/iup/
- Lazarus: https://gitlab.com/freepascal.org/lazarus/lazarus
- Slint: https://github.com/slint-ui/slint · https://slint.rs
- Iced: https://github.com/iced-rs/iced · egui: https://github.com/emilk/egui
- Clay: https://github.com/nicbarker/clay · Dear ImGui: https://github.com/ocornut/imgui
- LVGL: https://github.com/lvgl/lvgl/
- Electron: https://github.com/electron/electron · Tauri: https://github.com/tauri-apps/tauri
- Ladybird: https://github.com/LadybirdBrowser/ladybird · Servo: https://github.com/servo/servo
- WebKitGTK: https://webkitgtk.org · WPE: https://wpewebkit.org/about/faq.html
- Arcan: https://github.com/letoram/arcan · Haiku: https://github.com/haiku/haiku
- EGL registry: https://registry.khronos.org/EGL/ · https://www.khronos.org/egl/
- Vulkan WSI: https://docs.vulkan.org/guide/latest/wsi.html
- SDL: https://github.com/libsdl-org/SDL · GLFW: https://github.com/glfw/glfw
- Skia: https://github.com/google/skia · Cairo: https://gitlab.freedesktop.org/cairo/cairo
- Pixman: https://gitlab.freedesktop.org/pixman/pixman
- HarfBuzz: https://github.com/harfbuzz/harfbuzz · Pango: https://gitlab.gnome.org/GNOME/pango
- AccessKit: https://github.com/AccessKit/accesskit · AT-SPI: https://gitlab.gnome.org/GNOME/at-spi2-core
- Portal: https://github.com/flatpak/xdg-desktop-portal
- wlroots: https://gitlab.freedesktop.org/wlroots/wlroots · Smithay: https://github.com/Smithay/smithay · Mir: https://github.com/canonical/mir
- Mesa: https://gitlab.freedesktop.org/mesa/mesa · libwayland: https://gitlab.freedesktop.org/wayland/wayland
