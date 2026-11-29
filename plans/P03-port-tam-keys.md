# P03: tam-keys on tam-atom (0.3.x)

**Status:** 0.3.2 done. The Ta port reached parity and passed the desktop
trial on 2026-11-28 (W13); the opt-in EFL build remains pending Fred's
choice as a fallback.

## Goal

Move tam-keys from EFL to tam-atom with every feature intact, so its
dependencies shrink to libc, libm and libtam, and its EFL work-arounds
(bugs B1 to B4, `arch/hidpi.md`, `ELM_ACCEL`, dmabuf and efreetd
suppression) go away. Most of the work is in the tam-keys repository;
tam-atom fixes what the port finds.

## Versions

- **0.3.0** Port begins
  - In tam-keys: a new `src/ui_atom.c` beside `src/ui.c`, chosen with
    `make UI=Ta`. EFL remains the default during the port.
    tam-keys' pure model (`model.c`, `catalog.c`, `macros.c`,
    `backend.c`) is unchanged.
  - The preview covers shortcuts and macro browsing, including filters,
    the inspector, the availability table, and clipboard copy. The
    tam-keys parity checklist tracks each 0.1.9 workflow and its evidence.
  - The preview passed its live desktop trial on 2026-11-28 (W13).
- **0.3.1** Parity
  - Shortcut capture, macro recording, and the macro editor are wired.
    The toolkit supplies base keysyms and opt-in keyboard scrolling.
  - Every checklist row passes on tam-pane at 1x and fractional scale.
  - EFL, wayland-client, wayland-protocols and xkbcommon leave tam-keys'
    Makefile; `readelf -d` shows libc and libm only.
  - Capture and recording use Ta keysyms and physical key codes.
  - Done 2026-11-28. `readelf -d` on the Ta binary shows only libc and
    libm; the live trial covered search, section switching, the macro
    editor, reload and clean close (W13).
- **0.3.2** Review
  - Fred's review fixes; tam-keys' EFL-specific bugs closed with a note.
  - Memory and start-up time compared with the EFL build and recorded.
  - Done 2026-11-28. Fred checked divider drags, hover tooltips,
    Availability thumb drag and output moves, then confirmed all looked
    good (W13). The opt-in EFL build is kept, pending Fred's decision.

## Acceptance

- tam-keys parity checklist complete; Fred used the tam-atom build on
  2026-11-28 and confirmed "Everything looked good" (W13).
- tam-keys `make test` passes, including its headless tam-pane checks;
  `make UI=efl` still builds.
- Start-up time and resident memory are no worse than the EFL build;
  the comparison is recorded in tam-keys `plans/P05-ta-parity.md`.

## Dependencies

tam-keys removes efl, wayland-client, wayland-protocols, libxkbcommon.
tam-atom adds none.

## Risks

- **Feature drift during the port.** tam-keys keeps evolving.
  Mitigation: claim tam-keys paths per tam-work while porting; keep the
  EFL build until parity.

## Open points

- Does Fred want the EFL build kept for a release as a fallback, or
  removed now that parity is reached? It still builds with `make UI=efl`.
  This is a product decision, not an unfinished trial.
