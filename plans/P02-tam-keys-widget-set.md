# P02: tam-keys widget set (0.2.x)

**Status:** in progress (0.2.3 implemented, 0.2.4 next)

## Goal

Provide every widget, input path and Wayland protocol that tam-keys uses
today through EFL, so PH03 can move tam-keys over without losing a
feature. The list comes from a census of tam-keys 0.1.9 `src/ui.c`
(EFL calls by count) and its `src/inhibit.c` and `src/hidpi.c`.

## The census

| tam-keys uses (EFL) | tam-atom provides |
|---|---|
| `elm_box` (25), `elm_table` (8) | box (P01), table with spans |
| `elm_button` (18) | button (P01) |
| `elm_label`, markup to UTF-8 | label (P01) with simple inline styles (bold, colour) |
| `elm_entry` single and multi-line, scrollable | entry, text view |
| `elm_scroller` (policy, region show, bounce off) | scroller with themed scrollbars |
| `elm_list` (select mode, item selected) | list (virtualized, single selection) |
| `elm_hoversel` | dropdown on an xdg_popup |
| `elm_panes` (left size) | panes (draggable split) |
| `elm_object_tooltip_text_set` | tooltip |
| confirmation prompt | dialog (modal box in the window) |
| `evas_object_rectangle` + colour | the theme's card and badge styles |
| `elm_object_focus_set`, key filters | focus, accelerators, key events with keysyms |
| `inhibit.c` (keyboard-shortcuts-inhibit) | `atom_win_inhibit_shortcuts()` |
| `hidpi.c` (fractional scale + viewporter) | done in P01 (no work-around needed) |
| xkbcommon keysym names | keysym names table in `atom_keys` |
| `wl-copy` for the clipboard | `atom_clipboard_set()` (data device, lifted) |

## Versions

- **0.2.0** Text and input foundations (done 2026-11-28)
  - GPOS pair kerning (formats 1 and 2, the `kern` feature), with a
    fuzz test; `kern` table support for fonts that have one.
  - Key repeat from `wl_keyboard.repeat_info`, on a loop timer that
    runs only while a key is held.
  - Keysym names compatible with xkbcommon's for the keys tam-keys
    shows and matches (letters, digits, punctuation, F-keys, navigation,
    media), so tam-keys can drop xkbcommon.
  - Accelerators with a scope (window, widget subtree), checked before
    focused-widget keys; Escape layering helpers.
  - Arrow-key focus moves within boxes and tables (EFL's directional
    focus, `efl_ui_focus_manager_calc.c`).
- **0.2.1** Scrolling and lists (implemented 2026-11-28)
  - Scroller: wheel and smooth axis (v120), scrollbars drawn in the
    theme's colours (the sage-gray thumb tam-keys wanted), region show.
  - List: count plus fill callback, recycled row widgets (GTK's list
    item manager), single selection, keyboard navigation (Up, Down,
    PageUp, PageDown, Home, End).
  - Table: cells with column and row spans, per-column expand.
- **0.2.2** Text entry (implemented 2026-11-28)
  - Entry: single line, cursor, selection with Shift, word moves with
    Ctrl, clipboard copy/cut/paste (Ctrl+C/X/V), primary selection,
    placeholder text, search style.
  - Text view: multi-line entry with wrapping, scrolled.
  - text-input-v3 enables the focused editable field and sends surrounding
    text and caret geometry. Compose works with the compiled keyboard layouts.
  - Gallery and Signal Decoder smoke tests pass on headless tam-pane.
    Fred's desktop trial is pending.
- **0.2.3** Popups and splits (implemented 2026-11-28)
  - Dropdown on xdg_popup (needs xdg_positioner requests).
  - Tooltip on xdg_popup after a hover delay, with no timer while idle.
  - Panes: horizontal and vertical splits with a draggable handle.
  - Confirmation dialog in the parent window, with Cancel as default.
  - The gallery and Signal Decoder exercise the widgets. Offscreen, wire
    and headless popup checks pass. Fred's desktop trial is pending.
- **0.2.4** tam-keys finish
  - Label styles badge, pill and keycap (mono font, raised).
  - Keyboard shortcuts inhibit (privileged global under tam-pane).
  - Cursor shapes for text and resize handles.
  - Census check: every row above is ticked off in this plan.

## Acceptance

- Each widget has unit tests on an offscreen window (layout, input,
  drawing) and appears in `sandbox/` (a widget gallery app).
- `make sanitize` is clean; fuzz tests cover GPOS and any new parser.
- The headless check exercises a popup (dropdown open and close).
- Fred tries the gallery on tam-pane.

## Dependencies

Adds none. xdg_popup and keyboard-shortcuts-inhibit requests are hand
written, as the existing ones are (`protocols/` gains the XML files).

## Risks

- **Entry is the largest widget.** Text editing has many details
  (grapheme clusters, IME preedit, selection). Mitigation: Latin-first
  with code points, preedit shown but not styled, and tests for every
  key binding in `keys/keybindings.md`.
- **Popups under tam-pane.** Positioner rules differ across compositors.
  Mitigation: test under the headless tam-pane first.

## Open points

- Should tam-atom provide a small inline markup for labels (bold,
  colour spans), or only whole-label styles? tam-keys uses EFL markup in
  a few places.
