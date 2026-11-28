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

## Dependencies

tam-last gains tam-atom (static); loses nothing external.

## Risks

- **Coupling tam-last to a toolkit.** tam-last needs only the lower
  layers; the archive's static linking keeps the widget code out of
  tam-last's binary.

## Open points

- Whether the wire layer belongs in libtam (shared with tam-pane's
  future client code) rather than tam-atom.
