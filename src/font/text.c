/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Measuring, fitting, drawing and breaking UTF-8 text. Pen positions are
 * kept in 1/64 pixel so widths add up exactly. */
#include "atom/font.h"

#include <tam_uni.h>

#define ELLIPSIS "\xe2\x80\xa6" /* U+2026 */

/* The next code point at s[*pos], advancing *pos; U+FFFD for bad bytes. */
static uint32_t next_cp(const char *s, size_t len, size_t *pos)
{
	uint32_t cp;
	size_t n = tam_utf8_decode(s + *pos, len - *pos, &cp);
	if (n == 0) {
		*pos += 1;
		return 0xfffd;
	}
	*pos += n;
	return cp;
}

static int32_t advance(struct atom_font *f, uint32_t cp)
{
	const struct atom_glyph *g = atom_font_glyph(f, cp, 0);
	return g != NULL ? g->adv64 : 0;
}

int atom_text_width(struct atom_font *f, const char *s, size_t len)
{
	int64_t pen = 0;
	size_t pos = 0;
	while (pos < len) {
		uint32_t cp = next_cp(s, len, &pos);
		if (cp == '\n')
			break;
		pen += advance(f, cp);
	}
	return (int)((pen + 63) / 64);
}

size_t atom_text_fit(struct atom_font *f, const char *s, size_t len, int maxw)
{
	int64_t pen = 0, limit = (int64_t)maxw * 64;
	size_t pos = 0;
	while (pos < len) {
		size_t at = pos;
		uint32_t cp = next_cp(s, len, &pos);
		pen += advance(f, cp);
		if (pen > limit)
			return at;
	}
	return len;
}

int atom_text_draw(struct atom_surface *dst, struct atom_font *f, int x,
	int y, const char *s, size_t len, atom_color c)
{
	int64_t pen = (int64_t)x * 64;
	size_t pos = 0;
	while (pos < len) {
		uint32_t cp = next_cp(s, len, &pos);
		if (cp == '\n')
			break;
		int64_t q = pen * ATOM_FONT_PHASES / 64;
		int px = (int)(q / ATOM_FONT_PHASES);
		unsigned phase = (unsigned)(q - (int64_t)px * ATOM_FONT_PHASES);
		const struct atom_glyph *g = atom_font_glyph(f, cp, phase);
		if (g == NULL)
			break;
		if (g->mask != NULL)
			atom_draw_mask(dst, px + g->left, y + g->top, g->mask, g->w,
				g->h, g->w, c);
		pen += g->adv64;
	}
	return (int)((pen + 63) / 64);
}

void atom_text_draw_fit(struct atom_surface *dst, struct atom_font *f, int x,
	int y, const char *s, size_t len, int maxw, atom_color c)
{
	if (maxw <= 0)
		return;
	if (atom_text_width(f, s, len) <= maxw) {
		atom_text_draw(dst, f, x, y, s, len, c);
		return;
	}
	int ew = atom_text_width(f, ELLIPSIS, sizeof(ELLIPSIS) - 1);
	size_t n = ew < maxw ? atom_text_fit(f, s, len, maxw - ew) : 0;
	/* No dangling space before the ellipsis. */
	while (n > 0 && s[n - 1] == ' ')
		n--;
	int end = atom_text_draw(dst, f, x, y, s, n, c);
	if (ew <= maxw)
		atom_text_draw(dst, f, end, y, ELLIPSIS, sizeof(ELLIPSIS) - 1, c);
}

size_t atom_text_break(struct atom_font *f, const char *s, size_t len,
	int maxw, size_t *next)
{
	int64_t pen = 0, limit = (int64_t)(maxw > 0 ? maxw : 1) * 64;
	size_t pos = 0;
	size_t last_space = (size_t)-1; /* byte offset of a breakable space */
	while (pos < len) {
		size_t at = pos;
		uint32_t cp = next_cp(s, len, &pos);
		if (cp == '\n') {
			*next = pos;
			return at;
		}
		pen += advance(f, cp);
		if (cp == ' ') {
			last_space = at;
			continue;
		}
		if (pen > limit) {
			if (last_space != (size_t)-1) {
				size_t end = last_space, n = last_space;
				while (n < len && s[n] == ' ')
					n++;
				*next = n;
				return end;
			}
			/* A word wider than the line: break inside it, but
			 * always take at least one character. */
			if (at == 0)
				at = pos;
			*next = at;
			return at;
		}
	}
	*next = len;
	return len;
}
