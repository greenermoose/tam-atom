# PR01: Drawing before the speed slices

- **Date:** 2026-12-24, 11:43 UTC
- **Build:** tam-atom 0.6.9, which draws as 0.6.8 did; GCC, `-O2 -g`
- **Machine:** AMD Ryzen 7 5700U
- **Tool:** `build/tests/bench`, three runs

## Summary

A whole tam-keys-sized window takes 2.9 ms to draw at 1 times scale and
9.0 ms at 2. A 60 Hz frame is 16.7 ms. A scroll step costs more than drawing
the list again.

## Results

Milliseconds: least of three runs / middle of the three medians.

| Work | 1x | 1.25x | 2x |
|---|---|---|---|
| Whole window | 2.915 / 3.618 | 4.262 / 5.020 | 9.018 / 10.160 |
| List | 1.025 / 1.467 | 1.747 / 2.394 | 4.259 / 5.367 |
| Text | 0.147 / 0.168 | 0.172 / 0.189 | 0.273 / 0.320 |
| Search field | 0.273 / 0.339 | 0.429 / 0.496 | 1.077 / 1.250 |
| List scroll step | 1.636 / 2.028 | 2.233 / 2.787 | 4.842 / 5.295 |
| Scroller scroll step | 1.336 / 1.733 | 1.381 / 2.114 | 3.608 / 4.093 |
| Call: fill | 0.014 / 0.015 | 0.021 / 0.025 | 0.053 / 0.056 |
| Call: blend | 0.088 / 0.098 | 0.138 / 0.149 | 0.352 / 0.374 |
| Call: rounded fill | 0.060 / 0.068 | 0.095 / 0.109 | 0.239 / 0.261 |
| Call: rounded border | 0.238 / 0.268 | 0.362 / 0.432 | 0.945 / 1.033 |
| Call: glyph mask | 0.062 / 0.074 | 0.088 / 0.114 | 0.224 / 0.288 |

Pixel sums, the same in all three runs:

| Scale | Window | Calls |
|---|---|---|
| 1x | 75612e79965e89be | c3067e002b015701 |
| 1.25x | d1e0088097564be4 | 1b52bf071d43c2fa |
| 2x | bd6b9cb9c25f37d3 | 88a36b77229b7d51 |

## Observations

- A rounded border costs about 17 times a plain fill of the same area,
  though it colours only the edge. It tests every pixel inside.
- An opaque rounded fill costs about 4 times a plain fill. It blends every
  pixel, though only the corners need it.
- A list scroll step costs 0.5 to 0.6 ms more than drawing the list, at every
  scale. It does not grow with the pixels, so placing and filling rows is
  the likely cause. This has not been profiled.

## Limits

- The machine was busy, with a load average near 10. The medians vary more
  than the least times.
- There is no MacBook5,1 result yet. The machine was off.
- The compositor's share is not measured here.
