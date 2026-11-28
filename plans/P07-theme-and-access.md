# P07: Theme integration and accessibility (0.7.x)

**Status:** not started (draft for Fred's review)

## Goal

Make tam-atom follow the Tamlinux theme the moment it changes, offer
light, dark and high-contrast variants, honour text scale and reduced
motion, and choose with Fred how assistive technology reaches tam-atom
apps.

## Versions

- **0.7.0** Theme integration
  - A tam-theme-set adapter (in tamlinux) that writes tam-atom's
    `theme.ini` from `tamarack.toml`, as it already does for GTK and
    others.
  - Live reload: running apps watch the theme file (inotify through the
    main loop) and relayout once.
  - The built-in Tamarack light variant.
- **0.7.1** Preferences
  - High contrast variant; text scale factor; reduced motion flag.
- **0.7.2** Accessibility
  - Decide with Fred: AT-SPI needs D-Bus (libtam has a D-Bus client in
    libtam-portal), which is a new dependency for tam-atom apps.
    Alternatives: an accessibility tree exported over a Tamlinux socket
    for our own screen reader, or keyboard-and-zoom only for now.
  - Build the first step of the chosen approach.

## Acceptance

- Changing the theme with tam-theme-set restyles a running atom-demo
  within one frame.
- Light and high-contrast variants pass a contrast check (WCAG AA for
  text) in a unit test over the palette.

## Dependencies

Possibly libtam-portal (D-Bus) for AT-SPI, only if Fred chooses it.

## Risks

- **Complex scripts.** Without a shaper, Arabic, Indic and similar
  scripts are not drawn correctly. Record as a known limit; revisit with
  Fred if a need appears.

## Open points

- The accessibility approach (above).
- Complex-script shaping: out of scope, or a small shaper later?
