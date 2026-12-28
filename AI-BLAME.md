# AI blame

This file says how tam-atom records which AI did what: which harness and
model did each piece of work, what it was asked, and which commits came
of it. The repository follows the
[Tamlinux AI blame standard](https://github.com/greenermoose/tamlinux/blob/main/work/ai-blame-standard.md).

Work is handed from session to session in `work/`, as `work/README-work`
describes:

- `work/WHATNOW` says what was just done and what comes next, in detail.
  A new session reads it first.
- Each work session has one plain-text record, `work/W<number>-<name>`.
  It names the AI harness and model with the version checked at the
  time, quotes the prompts that steered the work, lists its commits, and
  says what failed.
- Commits made with AI help carry `Co-authored-by:`, `AI-Tool:` and
  `AI-Model:` trailers, so `git log` and `git blame` show which AI wrote
  each line.
- Transcripts are kept privately by the author.

## Milestones

| Work | Record |
|---|---|
| 0.6.26 Preserve panel hover across resizes | [W58](work/W58-panel-hover) |
| 0.2.1 scroller, virtualized list, and table | [W3](work/W3-scrolling-and-lists) |
| Sandbox games and demos | [W4](work/W4-sandbox-play) |
| 0.2.2 text entry and Signal Decoder | [W5](work/W5-text-entry) |
| 0.2.3 split panes, popups, confirmation, and sandbox updates | [W6](work/W6-popups-and-splits) |
| 0.2.4 styles, cursor feedback, and shortcut capture | [W7](work/W7-tam-keys-widget-set) |
| 0.3.2 and 0.3.3 buffer reuse (B1) and label clip (B2) fixes | [W10](work/W10-stale-pixels-b1) |
| 0.3.4 scroller drag responsiveness (B3) | [W11](work/W11-scroll-drag) |
| PH02 and PH03 desktop trials | [W13](work/W13-desktop-trials) |
| 0.4.0 layer-shell surfaces | [W14](work/W14-layer-shell) |
| 0.4.1 transient layer focus and surface clicks | [W15](work/W15-dock-surface-input) |
| Centered box child and opt-in event loop lifetime | [W16](work/W16-dock-layout) |
| 0.4.3 box fit and window layout preparation | [W18](work/W18-box-fit) |
| 0.4.5 Surface hover observer | [W20](work/W20-surface-hover) |
| 0.4.6 Passive multiline layer tooltips | [W21](work/W21-layer-tooltips) |
| 0.4.7 Button-aware surface press | [W22](work/W22-button-press) |
| 0.4.11 Polygon drawing and canvas widget | [W23](work/W23-canvas) |
| 0.4.12 Popup layout before configure and keypad digits | [W24](work/W24-popup-layout-and-keypad) |
| 0.4.17 Per-widget hover observer, hover grab serial, overflowing label text top-aligns | [W26](work/W26-widget-hover-observer) |
| 0.5.0 Symbols font role and ordered icon fallbacks | [W28](work/W28-symbols-font-fallback) |
| 0.5.2 Report a closed compositor connection | Claude Code 2.1.352 | claude-opus-5-5 | [W31](work/W31-display-closed) |
| 0.6.0–0.6.2 Shared Compose matcher from libtam | Claude Code 2.1.353 | claude-opus-5-5 | [W34](work/W34-shared-compose) |
| 0.6.3 End dead keys cleanly in entries | Claude Code 2.1.353 | claude-opus-5-5 | [W35](work/W35-dead-key-cancel) |
| 0.6.6 Find the icon font in Gentoo's folder | Claude Code 2.1.356 | claude-opus-5-6 | [W41](work/W41-gentoo-fonts) |
| 0.6.7 Do not redraw plain containers on hover | Claude Code 2.1.357 | claude-opus-5-6 | [W42](work/W42-quiet-containers) |
| 0.6.8 Send a layer window its settings before asking for its size | Claude Code 2.1.357 | claude-opus-5-6 | [W43](work/W43-one-first-size) |
| 0.6.9 Speed slices planned; time the drawing | Claude Code 2.1.358 | claude-opus-5-6 | [W44](work/W44-drawing-benchmark) |
