# P09: One stack (0.9.x–1.0)

**Status:** not started (draft for Fred's review)

## Goal

End with one copy of each layer and a stable API: tam-last builds on
tam-atom's `atom_wl`, `atom_font` and `atom_keys` instead of its own
copies, the API is reviewed and frozen at 1.0, and tam-atom is ready to
join `tam-gooee` in the Tamlinux 1.0 consolidation (D269).

## Versions

- **0.9.0** tam-last on tam-atom
  - tam-last links `libatom.a` for the wire, window, shm, TrueType and
    keyboard layers; its cell-grid font, box drawing and xterm and kitty
    encoders stay in tam-last.
  - Fixes made in either copy since the lift are reconciled first
    (UPSTREAM.md records the tam-last version taken).
- **0.9.1** API review
  - Every public header reviewed for names, ownership and error
    reporting; man pages (`man3`) for the widget API; examples.
- **1.0.0** Freeze
  - The API is versioned; later changes are additions.
  - If tam-pane's own-the-stack plan (its P6) starts, the wire layer
    may move into libtam at this point (arch/libtam-boundary.md).

## Acceptance

- tam-last's tests pass on tam-atom's layers; one copy of the code.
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

tam-last gains tam-atom (static); loses nothing external.

## Risks

- **Coupling tam-last to a toolkit.** tam-last needs only the lower
  layers; the archive's static linking keeps the widget code out of
  tam-last's binary.

## Open points

- Whether the wire layer belongs in libtam (shared with tam-pane's
  future client code) rather than tam-atom.
