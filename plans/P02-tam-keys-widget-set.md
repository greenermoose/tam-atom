# P02: tam-keys widget set (0.2.x)

**Status:** 0.2.4 done. Desktop trial passed on 2026-11-28 (W13).

## Goal

Provide every widget, input path and Wayland protocol that tam-keys uses
today through EFL, so P03 can move tam-keys over without losing a
feature. The list comes from a census of tam-keys 0.1.9 `src/ui.c`
(EFL calls by count) and its `src/inhibit.c` and `src/hidpi.c`.

## The census

| tam-keys uses (EFL) | Toolkit coverage in 0.2.4 |
|---|---|
| `elm_box` (25), `elm_table` (8) | `atom_box_add()`, `atom_table_cell_add()` with spans |
| `elm_button` (18) | `atom_button_add()` |
| `elm_label`, markup to UTF-8 | `atom_label_add()`, wrapping and whole-label styles. Compose the capture heading and listening status, and the popular-shortcuts examples from separate labels in P03. |
| `elm_entry` single and multi-line, scrollable | `atom_entry_add()`, `atom_text_view_add()`, and plain UTF-8 getters |
| `elm_scroller` (policy, region show, bounce off) | `atom_scroller_policy_set()`, `atom_scroller_region_show()`, themed scrollbars |
| `elm_list` (select mode, item selected) | `atom_list_add()`, virtualized rows and single selection |
| `elm_hoversel` | `atom_dropdown_add()` on an xdg_popup |
| `elm_panes` (left size) | `atom_panes_add()`, draggable split and resize cursors |
| `elm_object_tooltip_text_set` | `atom_tooltip_set()` |
| confirmation prompt | `atom_confirm()`, modal in the window |
| `evas_object_rectangle` + colour | Themed card boxes and badge, pill and keycap labels |
| `elm_object_focus_set`, key filters | `atom_focus()`, accelerators, and `atom_win_key_filter_set()` with physical press and release, modifiers and keysyms |
| `inhibit.c` (keyboard-shortcuts-inhibit) | `atom_win_inhibit_shortcuts()` and compositor-confirmed active state |
| `hidpi.c` (fractional scale + viewporter) | Built-in fractional scaling, completed in P01 |
| xkbcommon keysym names | `atom_kbd_keysym_name()` under the compiled layouts |
| `wl-copy` for the clipboard | `atom_clipboard_set()` via the Wayland data device |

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
    On the live desktop, the agent drove a gallery counter, Ctrl+R
    confirmation plus Escape, and Signal Decoder search for "cho"
    (ÉCHO). Fred confirmed the result (W13).
- **0.2.3** Popups and splits (implemented 2026-11-28)
  - Dropdown on xdg_popup (needs xdg_positioner requests).
  - Tooltip on xdg_popup after a hover delay, with no timer while idle.
  - Panes: horizontal and vertical splits with a draggable handle.
  - Confirmation dialog in the parent window, with Cancel as default.
  - The gallery and Signal Decoder exercise the widgets. Offscreen, wire
    and headless popup checks pass. On the live desktop the agent drove
    the dropdown popup and list refilter; Fred checked divider drags,
    hover tooltips and output moves, then confirmed all looked good
    (W13).
- **0.2.4** tam-keys finish (implemented 2026-11-28)
  - Badge, pill and raised monospace keycap labels, plus themed card boxes.
  - Keyboard shortcuts inhibit (privileged global under tam-pane).
  - Cursor shapes for text and resize handles.
  - Physical key filter for shortcut capture and macro recording.
  - The census maps each use to a toolkit API. P03 verifies app parity.
  - Badge, pill and keycap styles, capture paths and resize cursors were
    seen in the gallery and current-build Ta desktop trial (W13).

## Acceptance

- Each widget has unit tests on an offscreen window (layout, input,
  drawing) and appears in `sandbox/` (a widget gallery app).
- `make sanitize` is clean; fuzz tests cover GPOS and any new parser.
- The headless check exercises a popup (dropdown open and close).
- Fred tried the gallery and Signal Decoder on live tam-pane on
  2026-11-28 and confirmed "Everything looked good" (W13).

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

## Label styling decision

Fred chose whole-label styles. The port will compose mixed-style
layouts from separate labels and pass user text as plain UTF-8.
