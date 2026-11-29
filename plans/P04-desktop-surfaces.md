# P04: Desktop surfaces (0.4.x)

**Status:** 0.4.0 done (headless layer check passed); 0.4.1 and 0.4.2 planned

## Goal

Give tam-atom the surfaces desktop pieces need, beyond ordinary windows:
layer-shell surfaces bound to an output (bars, panels, launchers),
popups anchored to a widget on them, tooltips, keyboard focus only when
asked for, and translucent surfaces with exact opaque regions. These are
what the fred.* bar apps stand on.

## Versions

- **0.4.0** Layer shell — done (2026-11-28).
  - `atom_layer_add(namespace, output, layer, anchor, w, h)` maps a
    zwlr_layer_shell_v1 surface (privileged under tam-pane; same-uid
    clients only). Layers are `ATOM_LAYER_*`, anchors are `ATOM_ANCHOR_*`
    bit flags; an omitted dimension pins both opposite edges.
  - `atom_outputs()` lists wl_output ids, names, scales and sizes, so a
    surface binds to a monitor (fred.workspaces and the bar are per
    output). An output id of 0 lets the compositor choose.
  - `atom_layer_exclusive_zone_set()` and `atom_layer_margin_set()`.
    Keyboard interactivity is always 0 here; 0.4.1 adds it on demand.
  - `atom_wl_display_open()` no longer requires xdg_wm_base; toplevels
    still report a clear error when it is missing.
  - `sandbox/layer-smoke.c` is the smallest example and the headless
    fixture.
- **0.4.1** Popups and focus
  - Popups anchored to a widget on a layer surface (xdg_popup with a
    layer parent), dismissed by a click outside or Escape.
  - Keyboard interactivity on demand: a panel takes the keyboard only
    while it needs typing (tam-pane's keyboard focus is per seat).
  - Tooltips on layer surfaces, as the fred.* hover messages need.
- **0.4.2** Translucency
  - ARGB8888 buffers with premultiplied drawing, and wl_region opaque
    regions computed from the widget tree (tam-pane skips drawing under
    opaque parts; a wrong region leaves stale pixels).
  - A sample bar in `sandbox/` with a clock label and a popup.

## Acceptance

- Headless tests: a layer surface maps on the headless tam-pane, a popup
  opens and closes, the opaque region matches the drawn area.
  - 0.4.0: `make test` and `make sanitize` pass; tam-pane logs
    `layer surface mapped: org.tamlinux.layer-smoke (layer 2, excl 32,
    kb 0)`. Wire opcodes are checked against the copied XML.
- Fred tries the sample bar on one monitor (0.4.2, not yet).

## Dependencies

Adds none (more hand-written protocol requests).

## Risks

- **Privileged globals.** tam-pane only offers layer shell to same-uid,
  non-sandboxed clients. Mitigation: clear error when the global is
  missing.

## Open points

- None yet; the bar host question is P08's.
