# P08: The fred.* apps on tam-atom (0.8.x)

**Status:** not started (draft for Fred's review)

## Goal

Rewrite the nine fred.* apps, first written for Omarchy as Quickshell
bar plugins, as tam-atom programs, keeping each one's function and
improving on the Omarchy UI rather than copying it.

## The apps

| App | Today | tam-atom needs |
|---|---|---|
| fred.tamversion | bar label, tooltip, notes popup | label, tooltip, popup (P04) |
| fred.sysinfo | bar icon, summary tooltip, 33 label/value pairs, power profile buttons | form rows (P05), popup |
| fred.clock | label, countdown badge, month grid with dots, agenda, chips, event editor | calendar (P05), entry (P02), chips |
| fred.weather | label, temperature curve, 48-hour timeline, 10-day grid, settings | plot (P06), scroller, form |
| fred.tides | label, tide curve with gradient and scrubbing, high/low timeline | plot with scrub (P06) |
| fred.agents | icon, hero, chips, meters, progress bars, lists | meters (P05), list (P02) |
| fred.workspaces | per-output row of buttons, window-list tooltips, settings | layer surface per output (P04) |
| fred.monitor | per-display cards, DDC sliders, dropdowns, switch, rollback | cards, sliders, switch (P05) |
| fred.keyboard | keyboard drawing with tinted keys, search, capture | folded into tam-keys' board (tam-keys PH02) |

## Versions

- **0.8.0** Host and first apps
  - Decide with Fred how the apps appear: one tam-atom bar program
    hosting the apps as modules (a Quickshell replacement), or each app
    as its own layer-shell program next to the existing bar. Record the
    decision; build it.
  - fred.tamversion, then fred.sysinfo.
- **0.8.1** fred.clock, fred.weather, fred.tides.
- **0.8.2** fred.agents, fred.workspaces.
- **0.8.3** fred.monitor; fred.keyboard's function lives in tam-keys.

## Acceptance

- Each app reaches parity with its Quickshell version on a written
  checklist, and Fred uses it for a fair window before the next.
- The fred.* security design carries over: a closed environment for
  anything the app runs, bounded input, deadlines and private caches.
- Idle CPU of each app is zero between updates.

## Dependencies

None in tam-atom. The apps keep their own data sources.

## Risks

- **Where the code lives.** fred.* plugins are Tamlinux product code
  (D130) in `tamlinux/src/desktop/plugins/`. The rewritten apps' home
  is part of the host decision.

## Open points

- The bar host (above).
- Whether fred.* names stay, or the rewritten apps take tam-* names.
