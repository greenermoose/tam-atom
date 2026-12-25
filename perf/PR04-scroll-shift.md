# PR04: Scrolling a list by moving its pixels (SP04)

- **Date:** 2026-12-25, 04:18 UTC
- **Build:** 0.6.13 against 0.6.12 (commit 6e177c5); GCC 16.2.1, `-O2 -g`
- **Machine:** AMD Ryzen 7 5700U, performance governor
- **Tool:** `build/tests/bench`, three runs of each, in turn

## Summary

A list scroll step takes 86 to 94% less time. The target was half. Every
pixel sum is the same, and the other rows changed by 1% or less.

## Against 0.6.12

Milliseconds, least of three runs, 0.6.12 then 0.6.13.

| Work | 1x | 1.25x | 2x |
|---|---|---|---|
| List scroll step | 1.005 / 0.059 | 1.091 / 0.077 | 2.503 / 0.340 |
| List redraw | 0.487 / 0.491 | 0.570 / 0.575 | 1.985 / 1.987 |
| Scroller scroll step | 0.654 / 0.651 | 0.726 / 0.721 | 1.990 / 2.002 |
| Whole window | 1.204 / 1.206 | 1.657 / 1.651 | 4.074 / 4.068 |

## Why a step cost more than a redraw

A profile of 0.6.12 showed each step measuring the text of every visible
row again. A row that stays in view now just moves.

## The copy between two buffers

The benchmark draws into one buffer, so its step includes moving the rows
within that buffer. When the compositor hands back the other buffer, the
window copies the rows across instead. `atom__frames_prepare` alone,
least of 3000 calls on the benchmark's list, with a second run where it
differed by more than 0.01:

| Case | 1x | 1.25x | 2x |
|---|---|---|---|
| Other buffer, 0.6.12 (straight copy) | 0.029, 0.038 | 0.158 | 0.763, 0.802 |
| Other buffer, 0.6.13 (shifted copy) | 0.028, 0.038 | 0.155, 0.195 | 0.708, 0.703 |
| Same buffer, 0.6.13 (move in place) | 0.022 | 0.045, 0.054 | 0.490, 0.480 |

So the shifted copy costs no more than the copy it replaces. These calls
touch two cold buffers, which is why a move can read slower here than the
whole step does above.

## Limits

- Other programs were running; the load average was 2 to 4.
- The compositor still takes the whole list as changed.
- Lists only. Scrollers are SP05.
- There is still no MacBook5,1 result.
