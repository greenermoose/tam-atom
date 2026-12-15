# P04: Desktop surfaces (0.4.x)

**Status:** In progress. Layer surfaces, popups, hover and tooltips are built
through 0.4.17, and tam-dock uses them daily. Exact opaque regions and the bar
sample remain.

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
    Keyboard interactivity is always 0 here; 0.4.1 adds explicit exclusive focus.
  - `atom_wl_display_open()` no longer requires xdg_wm_base; toplevels
    still report a clear error when it is missing.
  - `sandbox/layer-smoke.c` is the smallest example and the headless
    fixture.
- **0.4.1** Transient layer focus and surface clicks.
  - Explicit exclusive keyboard focus for transient overlays.
  - Observe blank-area clicks using a window callback that reports
    the hit widget and logical coordinates.
- **0.4.2** Anchored xdg popups with widget contents and seat grabs.
  The tam-dock Go preview proves inward placement and dismissal.
- **0.4.4** Opt-in ARGB8888 layer buffers with premultiplied drawing.
  tam-dock uses them for shortcut menus with a transparent backdrop.
- **0.4.5** Surface pointer entry and departure callbacks. The dock uses
  them to reveal inactive indicators on the hovered output.
- **0.4.6** Multiline layer tooltips. Hover uses `atom_tooltip_set`.
  `atom_tooltip_show` displays immediate passive text at the hovered
  anchor without replacing its hint.
- **Next** Opaque regions and a bar sample.
  - Compute opaque regions from the widget tree so tam-pane can skip
    drawing under opaque parts.
  - A sample bar in `sandbox/` with a clock label and a popup.

## Acceptance

- Headless tests: a layer surface maps on the headless tam-pane, a popup
  opens and closes, the opaque region matches the drawn area.
  - 0.4.0: `make test` and `make sanitize` pass; tam-pane logs
    `layer surface mapped: org.tamlinux.layer-smoke (layer 2, excl 32,
    kb 0)`. Wire opcodes are checked against the copied XML.
- Fred tries the sample bar on one monitor when it is ready.

## Dependencies

Adds none (more hand-written protocol requests).

## Risks

- **Privileged globals.** tam-pane only offers layer shell to same-uid,
  non-sandboxed clients. Mitigation: clear error when the global is
  missing.

## Open points

- None yet; the bar host question is P08's.
