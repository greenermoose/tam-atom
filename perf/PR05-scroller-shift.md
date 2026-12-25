# PR05: Scrolling any scroller by moving its pixels (SP05)

- **Date:** 2026-12-25, 10:56 UTC
- **Build:** 0.6.16 against 0.6.13 (commit d3dfaef); GCC 16.2.1, `-O2 -g`
- **Machine:** AMD Ryzen 7 5700U, performance governor
- **Tool:** `build/tests/bench` from 0.6.16 in both builds, three runs of
  each, in turn

## Summary

An up and down scroll step takes 79 to 94% less time, also with one
scroller inside another. A sideways step takes 16 to 29% less. Every pixel
sum is the same, and the other rows changed by 1% or less.

## Against 0.6.13

Milliseconds, least of three runs, 0.6.13 then 0.6.16.

| Work | 1x | 1.25x | 2x |
|---|---|---|---|
| Scroller scroll step | 0.656 / 0.037 | 0.724 / 0.053 | 1.987 / 0.404 |
| Nested scroll step | 0.594 / 0.042 | 0.640 / 0.058 | 1.517 / 0.316 |
| Sideways scroll step | 0.477 / 0.403 | 0.510 / 0.419 | 0.897 / 0.641 |
| List scroll step | 0.061 / 0.061 | 0.079 / 0.078 | 0.327 / 0.331 |
| Whole window | 1.210 / 1.226 | 1.671 / 1.675 | 4.072 / 4.105 |

A sideways step gains least. The likely reason, not profiled, is that the
strip it uncovers crosses every line of text.

## What the first timings found

0.6.14 gained nothing in the nested row. Its check for a plain background
refused a scroller directly inside another, with no card between them.
0.6.16 accepts it. The sideways row had never scrolled, because its content
fitted the window; the benchmark's window is now narrower.

## Limits

- Other programs were running; the load average was 6 to 8, partly left
  from the test suites that had just ended. An earlier set of runs of the
  same change, at a load of 2 to 3, agreed within 2 points.
- The compositor still takes the whole view as changed.
- There is still no MacBook5,1 result.
