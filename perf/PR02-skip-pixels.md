# PR02: Skipping pixels that need no work (SP02)

- **Date:** 2026-12-24, 11:48 UTC
- **Build:** 0.6.9 (commit 3d015e5) against 0.6.10, both built clean; GCC
  16.2.1, `-O2 -g`
- **Machine:** AMD Ryzen 7 5700U, performance governor
- **Tool:** `build/tests/bench`, three runs of each, in turn

## Summary

A whole window draws 30 to 32% faster at all three scales. A rounded border
call takes about a fortieth of the time, and an opaque rounded fill about a
quarter. Every pixel sum is the same as before.

## Results

Milliseconds, least of three runs, 0.6.9 then 0.6.10.

| Work | 1x | 1.25x | 2x |
|---|---|---|---|
| Whole window | 2.290 / 1.609 | 3.204 / 2.184 | 7.873 / 5.401 |
| List | 0.910 / 0.675 | 1.224 / 0.841 | 3.462 / 2.592 |
| Text | 0.146 / 0.136 | 0.171 / 0.151 | 0.270 / 0.219 |
| Search field | 0.271 / 0.044 | 0.414 / 0.063 | 1.024 / 0.139 |
| List scroll step | 1.446 / 1.202 | 1.784 / 1.371 | 4.067 / 3.176 |
| Scroller scroll step | 0.989 / 0.833 | 1.241 / 0.964 | 3.090 / 2.635 |
| Call: rounded fill | 0.060 / 0.016 | 0.094 / 0.025 | 0.239 / 0.064 |
| Call: rounded border | 0.231 / 0.006 | 0.361 / 0.009 | 0.962 / 0.021 |

Plain fill, blend and glyph mask changed by 4% or less.

## Observations

- The search field was mostly border: it now takes a seventh of the time.
- The 0.6.9 figures agree with PR01's least times within 30%.
- One copy of the 0.6.9 benchmark binary ran the border and search field
  rows 4 to 5 times slower than byte-identical copies of itself, in every
  run. The cause is unknown. Its figures are not used here.

## Limits

- The machine was busy, with a load average near 8.
- There is still no MacBook5,1 result.
- The compositor's share is not measured here.
