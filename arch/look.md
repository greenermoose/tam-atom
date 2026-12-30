# The look

Tamlinux apps should look like EFL apps: dark, flat, compact and crisp,
professional rather than decorated. Where Qt or GTK have a better idea
it is blended in (GTK's spacing discipline, Qt's palette roles). There
is no gaudy eye candy: no glows, shadows or gradients on controls, and
motion only where it explains a change.

## What makes it look like EFL

- **Dark, layered surfaces.** A deep background with slightly lighter
  surfaces and cards, as Elementary's `:bg-dark`, `:bg` and `:bg-light`
  layers do.
- **Thin borders, small radii.** One-pixel borders, 4-pixel corners.
- **One strong highlight colour.** EFL uses a single blue `:selected`
  for selection and focus. tam-atom uses Tamarack's `focus`
  (#7fb3c2) for focus rings and selection, and keeps the gold `accent`
  for the main action.
- **Dim secondary text.** Muted labels in Tamarack's `muted` grey-green.
- **Compact spacing.** 6-pixel spacing, 10-pixel padding, buttons 5 by
  12 pixels around their text: denser than GTK's Adwaita, as EFL is.

## Where it differs from EFL, on purpose

- **Focus is shown only on focused widgets, as a ring outside the
  border**, not by glow. A click does not take focus (GTK's habit), so
  rings appear only for keyboard users.
- **Palette roles** (Qt's QPalette): styles name a role (`fg`, `muted`,
  `accent`), so light and high-contrast variants (P07) are palette
  changes only.
- **Tamarack colours**, not EFL's greys and blue.

## The theme file

A theme is INI text (`include/atom/theme.h`, built-in in
`src/theme/tamarack.c`):

```ini
[palette]          ; core colours: EFL's ":bg"-style variables
bg = #0f1410
surface = #18201a
card = #202a23
fg = #e4e6d8
muted = #9aa391
accent = #e2b44a
focus = #7fb3c2

[metrics]          ; core sizes, logical pixels
spacing = 6
padding = 10
radius = 4
font = 14

[style]            ; class[.style][:state].property = value
button.bg = surface
button:hover.bg = card
button.accent.fg = accent
button.accent:hover.bg = #4d4321
label.muted.fg = muted
```

A lookup for a button styled `accent` while hovered tries
`button.accent:hover.bg`, then `button.accent.bg`, then
`button:hover.bg`, then `button.bg`. A value is a colour, a number, or
the name of a palette colour or metric, so changing `accent` in the
palette changes every style that names it (EFL's colour classes that
map to palette variables).

States, in priority order: `disabled`, `pressed` (pressed while the
pointer is over it), `hover`, `focus`.

## Fonts

| Role | Font (first installed) | Used for |
|---|---|---|
| sans | Noto Sans, Liberation Sans, DejaVu Sans | all text |
| sans bold | the same families, bold | titles and headings |
| mono | JetBrains Mono, DejaVu Sans Mono | code, keycaps |
| icons | TamlinuxIcons | our own marks, as glyphs |
| symbols | Symbols Nerd Font Mono | Nerd Font icons, as glyphs |

Hosts that still have the full JetBrains Mono Nerd Font use it for mono
and symbols when the plain fonts are missing.

Text faces fall back to the icon, symbol and mono fonts, in that order,
for characters they lack, so an icon code point in a label just works.
Our marks share code points with some Nerd Font icons, so TamlinuxIcons
comes first. Sizes: 14 pixels for
text, 12 for small, 17 for titles (logical).

Every program window starts with the same header, `atom_win_header_add()`:
what the window shows at the left, and at the right the name in the accent
colour, the version in the muted one, and the close X of the panels. A
program draws no other close button and shows its version nowhere else in
the window. A program that draws its own header, as `tam-last` does, puts
the same things in the same places and draws the X with `atom_draw_close()`.

## Checking the look

`build/atom-demo --screenshot out.ppm` draws the demo window offscreen;
`--scale 125` shows it at 1.25x. Fred reviews the look on tam-pane
(P01 0.1.1).
