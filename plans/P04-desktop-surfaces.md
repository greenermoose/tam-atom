# P04: Desktop surfaces (0.4.x)

**Status:** not started (draft for Fred's review)

## Goal

Give tam-atom the surfaces desktop pieces need, beyond ordinary windows:
layer-shell surfaces bound to an output (bars, panels, launchers),
popups anchored to a widget on them, tooltips, keyboard focus only when
asked for, and translucent surfaces with exact opaque regions. These are
what the fred.* bar apps stand on.

## Versions

- **0.4.0** Layer shell
  - `atom_layer_add(output, layer, anchor, size)`: zwlr_layer_shell_v1
    (privileged under tam-pane; same-uid clients only).
  - Outputs: wl_output names and scales, so a surface binds to a monitor
    (fred.workspaces and the bar are per output).
  - Exclusive zones and margins.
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
- Fred tries the sample bar on one monitor.

## Dependencies

Adds none (more hand-written protocol requests).

## Risks

- **Privileged globals.** tam-pane only offers layer shell to same-uid,
  non-sandboxed clients. Mitigation: clear error when the global is
  missing.

## Open points

- None yet; the bar host question is P08's.
