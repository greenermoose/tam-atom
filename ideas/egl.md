# EGL — boundary layer, not a toolkit

Catalog category G (boundary), given its own file because the
2026-12-19 research doc named it must-not-miss. Evidence: catalog row
"EGL" and the research doc's EGL section
(`linux-graphical-toolkits-research-2026-12-19.md`), checked against
common knowledge of the Khronos registry structure; the registry home
is https://registry.khronos.org/EGL/ — inspect it before acting on
any EGL detail below. This file is a boundary explainer, not a
toolkit report: EGL has no widgets, layout, text, or input.

## What it is

- **Language:** C API defined by a Khronos specification; the Linux
  implementation is normally Mesa behind libglvnd dispatch.
- **License:** royalty-free Khronos spec; implementations vary
  (Mesa is MIT-class). Tamlinux keeps Mesa/libglvnd as-is.
- **Scope:** the adapter plug between a rendering API (OpenGL ES /
  OpenGL, and by extension other APIs) and the native
  windowing/buffer system. Four jobs: context creation
  (`eglCreateContext`, `eglMakeCurrent`), framebuffer config
  selection (`eglChooseConfig`), surface binding (a Wayland
  `wl_surface` via `EGL_PLATFORM_WAYLAND_KHR`, an X11 window, a GBM
  buffer for KMS scanout, or surfaceless/headless), and presentation
  and synchronisation (`eglSwapBuffers`, fence sync, `EGLImage` /
  dma-buf import-export — the mechanism under Wayland
  `zwp_linux_dmabuf_v1`).

## Ideas worth taking

- **Keep EGL boring** (adopt, standing). tam-pane and every GL
  client depend on Mesa/libglvnd EGL; reimplementing it buys nothing.
  tam-atom itself does not use EGL — it is software-only over shm
  (PH01) — so this is a compositor/platform decision, recorded here
  so toolkit reports stop mistaking EGL for a toolkit choice.
- **The design surface is above EGL** (consider, P04/P06 context).
  What matters for Tamlinux is what sits beside it: dmabuf/syncobj
  handling so clients present without copies or tearing, and damage
  tracking above the present call. Those are compositor concerns;
  toolkit reports should cite them as boundary contracts, not
  features to copy.
- **Relatives worth naming correctly** (consider, reference). GLX is
  the X11-only equivalent (relevant only via XWayland clients);
  Vulkan WSI (`VK_KHR_wayland_surface`, swapchains) is the explicit
  Vulkan counterpart; ANGLE re-implements EGL/GLES on other APIs;
  GBM allocates the buffers EGL binds on Linux. See the G rows in the
  catalog CSV.

## Things to avoid

- **Treating EGL (or GLX/Vulkan WSI) as a toolkit candidate.** It
  puts nothing on screen by itself; a toolkit chooses it or not at
  the rendering layer.
- **Reimplementing solved plumbing.** EGL/Mesa/libglvnd/GBM and the
  rest of the G keep-list stay boring dependencies of the platform,
  per the research doc's proposal 6.

## Where to look

- Khronos EGL registry: https://registry.khronos.org/EGL/
- Vulkan WSI guide: https://docs.vulkan.org/guide/latest/wsi.html
- Research doc EGL section:
  `linux-graphical-toolkits-research-2026-12-19.md` ("EGL, thoroughly")
- Catalog: `linux-graphical-toolkits-2026-12-19.csv` rows "EGL", "GLX",
  "Vulkan WSI", "ANGLE", "GBM (libgbm)"
