# P09: One stack (0.9.x–1.0)

**Status:** in progress. Fred settled where the low-level code lives on
2026-12-25. KB18, LG02, LG03, LG05 and LG06 are done. Fred tried
LG06 on 2026-12-25.

## Goal

End with one copy of each layer and a stable API. The low-level layers
are in libtam, and tam-atom and tam-last both build on them. The API is
reviewed and frozen at 1.0, and tam-atom is ready to
join `tam-gooee` in the Tamlinux 1.0 consolidation (D269).

## Decision

Fred, 2026-12-25: "yes, put the low-level code in libtam and update P09".

- **libtam:** the Wayland wire, TrueType and filling, and keymaps.
- **tam-atom:** windows, text layout, themes and widgets.

This replaces the plan of 2026-11-28, in which tam-last took all of these
from tam-atom. The cost is porting tam-atom and tam-last to `libtam-wire.a`,
whose API differs from their own codec.

## Versions

- **0.6.17 onward** Low-level code moves to libtam. The slices are in
  [libtam's P11](https://github.com/greenermoose/libtam/blob/dev/plans/P11-low-level-graphics.md);
  two of them are work here:
  - **LG02** TrueType and filling from `libtam-font.a`. Done in 0.6.17
    ([W51](../work/W51-libtam-font)).
  - **LG05** `src/wl/conn.c` and `src/wl/proto.c` replaced by
    `libtam-wire.a`. Done in 0.6.19 ([W53](../work/W53-libtam-wire)):
    `conn.c` is gone and `proto.c` only names the requests.
  - **LG03** keyboard state and layouts from libtam's `tam_kbd`. Done in
    0.6.18 ([W52](../work/W52-libtam-keyboard)).

- **0.9.0** tam-last without copies (LG06). Done early, in tam-last 0.3.27
  with tam-atom 0.6.20 ([W54](../work/W54-window-waits)).
  - tam-last links `libtam-wire.a` and `libtam-vte.a`, which already has its
    cell-grid font, box drawing and xterm and kitty encoders.
  - Its window and shared-memory code comes from tam-atom.
  - Fixes made in either copy since the lift are reconciled first
    (UPSTREAM.md records the tam-last version taken).
- **0.9.1** API review
  - Every public header reviewed for names, ownership and error
    reporting; man pages (`man3`) for the widget API; examples.
- **1.0.0** Freeze
  - The API is versioned; later changes are additions.

## Acceptance

- tam-last's and tam-atom's tests pass on the shared layers; one copy of
  the code.
- A program written against 1.0 builds unchanged against 1.x.

## Keyboard layout

This slice does not wait for the rest of P09. It follows Tamlinux P39.

## Slices

One prompt does one slice. Take the first `todo` slice whose needs are done.
The [slice
order](https://github.com/greenermoose/tamlinux/blob/dev/plans/P40-keyboard-actions.md#slice-order)
covers the other repositories. If other work has taken a version, use the
next free one and keep the KB number.

### KB18 — Follow the session keyboard layout (0.6.11)

- **Status:** done (2026-12-24, 0.6.11, [W46](../work/W46-session-layout))
- **Who:** agent
- **Needs:** KB16
- **Order:** when KB16 lands, after the speed slice in hand
  ([P06](P06-drawing-and-motion.md#speed-slices)). US typing must not
  change; Fred types on a US layout.
- **Claim:** src/keys/, src/wl/, src/ui/, layouts/, tests/, arch/
- **Do:** Take the compositor's keymap when it arrives or changes. Follow
  the active group. Clear pending accents on a change. Shortcuts keep their
  physical positions, as today. Unknown keymap: keep US and log it once.
  Remove the duplicate layout files after they match.
- **Check:** make test. Compare every key and level of each layout with
  libtam-keymap.
- **Done when:** Letters match on every built-in layout. Shortcuts are
  unchanged. With the engine off, Menu ' e gives one é. A string commit
  lands once in the focused entry, and password entries give no surrounding
  text.

## Dependencies

tam-atom gained `libtam-font.a` and `libtam-wire.a`. tam-last
gained tam-atom, for the window code only. All are static.

## Risks

- **The wire port changes how requests are written.** Port tam-atom first,
  try it on the desktop, then port tam-last. Keep the previous build of each
  installable.
- **Coupling tam-last to a toolkit.** tam-last takes only the window code,
  and static linking keeps the widgets out of its binary.

## Open points

- Settled in LG06: tam-last takes tam-atom's window code. Nine tenths of
  its own was the same.
