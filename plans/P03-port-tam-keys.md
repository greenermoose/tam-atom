# P03: tam-keys on tam-atom (0.3.x)

**Status:** not started (draft for Fred's review)

## Goal

Move tam-keys from EFL to tam-atom with every feature intact, so its
dependencies shrink to libc, libm and libtam, and its EFL work-arounds
(bugs B1 to B4, `arch/hidpi.md`, `ELM_ACCEL`, dmabuf and efreetd
suppression) go away. Most of the work is in the tam-keys repository;
tam-atom fixes what the port finds.

## Versions

- **0.3.0** Port begins
  - In tam-keys: a new `src/ui_atom.c` beside `src/ui.c`, chosen with
    `make UI=atom`, so the EFL build keeps working during the port.
    tam-keys' pure model (`model.c`, `catalog.c`, `macros.c`,
    `backend.c`) is unchanged.
  - A parity checklist in tam-keys' plan, one row per feature of 0.1.9
    (Shortcuts tab, filters, inspector, availability table, capture
    mode, macros tab and editor, keyboard bindings, CLI modes).
- **0.3.1** Parity
  - Every checklist row passes on tam-pane at 1x and fractional scale.
  - EFL, wayland-client, wayland-protocols and xkbcommon leave tam-keys'
    Makefile; `readelf -d` shows libc and libm only.
  - tam-keys' unit tests no longer link xkbcommon (tam-atom keysyms).
- **0.3.2** Review
  - Fred's review fixes; tam-keys' EFL-specific bugs closed with a note.
  - Memory and start-up time compared with the EFL build and recorded.

## Acceptance

- tam-keys parity checklist complete; Fred has used the tam-atom build.
- tam-keys `make test` passes, including its headless tam-pane checks.
- Start-up time and resident memory are no worse than the EFL build.

## Dependencies

tam-keys removes efl, wayland-client, wayland-protocols, libxkbcommon.
tam-atom adds none.

## Risks

- **Feature drift during the port.** tam-keys keeps evolving.
  Mitigation: claim tam-keys paths per tam-work while porting; keep the
  EFL build until parity.

## Open points

- Does Fred want the EFL build kept for a release as a fallback, or
  removed as soon as parity is reached?
