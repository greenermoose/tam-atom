# PR03: Drawing several pixels at once (SP03)

- **Date:** 2026-12-25, 01:38 UTC
- **Build:** 0.6.12 against 0.6.11 and against 0.6.9 (commit 3d015e5), all
  built clean; GCC 16.2.1, `-O2 -g`
- **Machine:** AMD Ryzen 7 5700U, performance governor
- **Tool:** `build/tests/bench`, three runs of each, in turn

## Summary

A whole window draws 24 to 27% faster than 0.6.11. Plain fills take a
quarter of the time, translucent blends a fifth, and glyph masks 10 to
14% less. Every pixel sum is the same.

SP02 and SP03 together cut the whole window by 47 to 49% against 0.6.9.
The target was 50%, so it is narrowly missed.

## Against 0.6.11

Milliseconds, least of three runs, 0.6.11 then 0.6.12.

| Work | 1x | 1.25x | 2x |
|---|---|---|---|
| Whole window | 1.679 / 1.226 | 2.192 / 1.672 | 5.621 / 4.142 |
| List | 0.668 / 0.489 | 0.849 / 0.617 | 2.702 / 1.977 |
| Text | 0.135 / 0.113 | 0.151 / 0.116 | 0.219 / 0.147 |
| Search field | 0.044 / 0.029 | 0.063 / 0.041 | 0.139 / 0.080 |
| List scroll step | 1.198 / 1.015 | 1.403 / 1.160 | 3.284 / 2.504 |
| Scroller scroll step | 0.842 / 0.660 | 0.984 / 0.759 | 2.651 / 2.011 |
| Call: fill | 0.014 / 0.003 | 0.021 / 0.005 | 0.054 / 0.015 |
| Call: blend | 0.091 / 0.018 | 0.142 / 0.027 | 0.363 / 0.068 |
| Call: rounded fill | 0.016 / 0.006 | 0.025 / 0.010 | 0.064 / 0.025 |
| Call: glyph mask | 0.055 / 0.049 | 0.085 / 0.076 | 0.217 / 0.195 |

The rounded border changed by 2% or less.

## Against 0.6.9

| Work | 1x | 1.25x | 2x |
|---|---|---|---|
| Whole window | 2.333 / 1.228 | 3.268 / 1.663 | 7.953 / 4.134 |
| Change | -47% | -49% | -48% |

## Observations

- The benchmark's mask is mostly short mixed runs, so it gains least.
  Text in the window gains 16 to 33%.

## Limits

- Other programs were running; the load average was 2 to 3.
- There is still no MacBook5,1 result. Its gain may differ.
- The compositor's share is not measured here.
