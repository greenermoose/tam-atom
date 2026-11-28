# P05: Controls and forms (0.5.x)

**Status:** not started (draft for Fred's review)

## Goal

Add the controls the fred.* apps use (from their QML: toggle switches,
DDC brightness sliders, filter chips, meters and progress bars, settings
forms, a month calendar) in the same flat, compact look.

## Versions

- **0.5.0** Choices
  - Check box, switch, radio group, chip (toggle and filter), spinner
    (number with steps). Each is focusable and keyboard driven.
- **0.5.1** Values
  - Slider (horizontal and vertical, keyboard steps, page steps).
  - Progress bar and meter (with thresholds coloured from the theme:
    primary, accent, danger), as fred.agents shows limits and pace.
- **0.5.2** Structure
  - Card (raised surface with header), section header, separator
    variants, form layout (label and field columns, Qt's QFormLayout),
    settings rows that a plugin schema can generate.
- **0.5.3** Calendar
  - Month grid with week numbers optional, today and selection, up to
    four event dots per day, wheel and keys to change month (fred.clock).

## Acceptance

- Unit tests per control; a gallery page per version in `sandbox/`.
- Every control works with keyboard alone (Tab, arrows, Space, Enter).

## Dependencies

None.

## Risks

- **Scope creep.** Only controls a planned app uses are added; others
  wait for a request.

## Open points

- Should forms be generated from a small schema (as fred.* plugin
  settings are today), or written in code by each app?
