/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The long runs of a pixel row, four pixels at a time with SSE2. Each
 * call does whole groups of four from the start of the run and returns how
 * many pixels that was; the caller's plain loop does the rest. Without
 * SSE2, or with ATOM_NO_SIMD (make plain), each returns 0 and the plain
 * loop does everything. The pixels are the same either way.
 *
 * Blending works in 16-bit lanes, one per channel. With the colour's alpha
 * lane set to 255, one formula gives all four channels:
 * (c * a + dst * (255 - a) + 127) / 255, which for x = c * a + dst * (255
 * - a) + 128 is exactly (x + (x >> 8)) >> 8 and never leaves 16 bits. */
#ifndef ATOM_DRAW_SIMD_H
#define ATOM_DRAW_SIMD_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "atom/draw.h"

#if defined(__SSE2__) && !defined(ATOM_NO_SIMD)
#include <emmintrin.h>

/* x / 255 rounded, in each lane, where x already has 128 added. */
static inline __m128i simd_div255(__m128i x)
{
	return _mm_srli_epi16(_mm_add_epi16(x, _mm_srli_epi16(x, 8)), 8);
}

/* Set n pixels to v. */
static inline int simd_fill(uint32_t *row, int n, uint32_t v)
{
	__m128i four = _mm_set1_epi32((int)v);
	int i = 0;
	for (; i + 4 <= n; i += 4)
		_mm_storeu_si128((__m128i *)(row + i), four);
	return i;
}

/* Blend c into n pixels at its own alpha, which is neither 0 nor 255. */
static inline int simd_blend(uint32_t *row, int n, atom_color c, bool argb)
{
	__m128i zero = _mm_setzero_si128();
	__m128i a = _mm_set1_epi16((short)ATOM_ALPHA(c));
	__m128i ia = _mm_sub_epi16(_mm_set1_epi16(255), a);
	__m128i col = _mm_unpacklo_epi8(
		_mm_set1_epi32((int)(c | 0xff000000u)), zero);
	__m128i add = _mm_add_epi16(_mm_mullo_epi16(col, a),
		_mm_set1_epi16(128));
	__m128i solid = _mm_set1_epi32(argb ? 0 : (int)0xff000000u);
	int i = 0;
	for (; i + 4 <= n; i += 4) {
		__m128i d = _mm_loadu_si128((const __m128i *)(row + i));
		__m128i lo = simd_div255(_mm_add_epi16(add,
			_mm_mullo_epi16(_mm_unpacklo_epi8(d, zero), ia)));
		__m128i hi = simd_div255(_mm_add_epi16(add,
			_mm_mullo_epi16(_mm_unpackhi_epi8(d, zero), ia)));
		_mm_storeu_si128((__m128i *)(row + i),
			_mm_or_si128(_mm_packus_epi16(lo, hi), solid));
	}
	return i;
}

/* Blend c into n pixels through the coverage bytes m. A pixel whose
 * resulting alpha is 0 keeps every byte it had. */
static inline int simd_mask(uint32_t *row, const uint8_t *m, int n,
	atom_color c, bool argb)
{
	__m128i zero = _mm_setzero_si128();
	__m128i full = _mm_set1_epi16(255);
	__m128i half = _mm_set1_epi16(128);
	__m128i ca = _mm_set1_epi16((short)ATOM_ALPHA(c));
	__m128i opaque = _mm_set1_epi32((int)(c | 0xff000000u));
	__m128i col = _mm_unpacklo_epi8(opaque, zero);
	__m128i solid = _mm_set1_epi32(argb ? 0 : (int)0xff000000u);
	int i = 0;
	for (; i + 4 <= n; i += 4) {
		uint32_t cover;
		memcpy(&cover, m + i, sizeof(cover));
		if (cover == 0)
			continue;
		if (cover == 0xffffffffu && ATOM_ALPHA(c) == 255) {
			_mm_storeu_si128((__m128i *)(row + i), opaque);
			continue;
		}
		/* Four alphas, then each one repeated over its channels. */
		__m128i a = simd_div255(_mm_add_epi16(half, _mm_mullo_epi16(ca,
			_mm_unpacklo_epi8(_mm_cvtsi32_si128((int)cover), zero))));
		__m128i none = _mm_cmpeq_epi32(_mm_unpacklo_epi16(a, zero), zero);
		__m128i twice = _mm_unpacklo_epi16(a, a);
		__m128i alo = _mm_unpacklo_epi32(twice, twice);
		__m128i ahi = _mm_unpackhi_epi32(twice, twice);
		__m128i d = _mm_loadu_si128((const __m128i *)(row + i));
		__m128i lo = simd_div255(_mm_add_epi16(half, _mm_add_epi16(
			_mm_mullo_epi16(col, alo), _mm_mullo_epi16(
				_mm_unpacklo_epi8(d, zero),
				_mm_sub_epi16(full, alo)))));
		__m128i hi = simd_div255(_mm_add_epi16(half, _mm_add_epi16(
			_mm_mullo_epi16(col, ahi), _mm_mullo_epi16(
				_mm_unpackhi_epi8(d, zero),
				_mm_sub_epi16(full, ahi)))));
		__m128i out = _mm_or_si128(_mm_packus_epi16(lo, hi), solid);
		_mm_storeu_si128((__m128i *)(row + i), _mm_or_si128(
			_mm_and_si128(none, d), _mm_andnot_si128(none, out)));
	}
	return i;
}

#else

static inline int simd_fill(uint32_t *row, int n, uint32_t v)
{
	(void)row, (void)n, (void)v;
	return 0;
}

static inline int simd_blend(uint32_t *row, int n, atom_color c, bool argb)
{
	(void)row, (void)n, (void)c, (void)argb;
	return 0;
}

static inline int simd_mask(uint32_t *row, const uint8_t *m, int n,
	atom_color c, bool argb)
{
	(void)row, (void)m, (void)n, (void)c, (void)argb;
	return 0;
}

#endif
#endif
