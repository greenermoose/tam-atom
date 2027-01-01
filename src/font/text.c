/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Measuring, fitting, drawing and breaking UTF-8 text. Pen positions are
 * kept in 1/64 pixel so widths add up exactly. */
#include "pen.h"

#include <math.h>
#include <tam_uni.h>
#include <tam.h>
/* The blocks of a document came in libtam 0.60.0. */
#if TAM_VERSION_MAJOR == 0 && TAM_VERSION_MINOR < 64
#error "tam-atom needs libtam 0.64.0 or later"
#endif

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

static int64_t adjustment(struct atom_font *f, const struct atom__pen *p,
	const struct atom_glyph *g)
{
	if (p->gid == 0 || p->face != g->face_index)
		return 0;
	const struct atom_face *face = p->face ? &f->fallback[p->face - 1] : &f->face;
	return lroundf((float)tam_ttf_kern(&face->ttf, p->gid, g->gid) *
		face->sx * 64);
}

void atom__pen_step(struct atom_font *f, struct atom__pen *p, uint32_t cp,
	struct atom_surface *dst, int y, atom_color color)
{
	const struct atom_glyph *g = atom_font_glyph(f, cp, 0);
	if (g == NULL)
		return;
	p->x += adjustment(f, p, g);
	p->face = g->face_index;
	p->gid = g->gid;
	int64_t x = p->x;
	p->x += g->adv64;
	if (dst == NULL)
		return;
	int64_t px = x / 64;
	int64_t frac = x % 64;
	if (frac < 0) {
		px--;
		frac += 64;
	}
	unsigned phase = (unsigned)(frac * ATOM_FONT_PHASES / 64);
	if (phase != 0)
		g = atom_font_glyph(f, cp, phase);
	if (g != NULL && g->mask != NULL)
		atom_draw_mask(dst, (int)px + g->left, y + g->top, g->mask,
			g->w, g->h, g->w, color);
}

static void run(struct atom_font *f, struct atom__pen *p, const char *s, size_t len,
	struct atom_surface *dst, int y, atom_color color)
{
	size_t pos = 0;
	while (pos < len) {
		uint32_t cp = next_cp(s, len, &pos);
		if (cp == '\n')
			break;
		atom__pen_step(f, p, cp, dst, y, color);
	}
}

static int round_up(int64_t x)
{
	return (int)(x / 64 + (x % 64 > 0));
}

int atom_text_width(struct atom_font *f, const char *s, size_t len)
{
	struct atom__pen p = {0};
	run(f, &p, s, len, NULL, 0, 0);
	return round_up(p.x);
}

size_t atom_text_fit(struct atom_font *f, const char *s, size_t len, int maxw)
{
	struct atom__pen p = {0};
	int64_t limit = (int64_t)maxw * 64;
	size_t pos = 0, last = 0;
	while (pos < len) {
		uint32_t cp = next_cp(s, len, &pos);
		if (cp == '\n')
			break;
		atom__pen_step(f, &p, cp, NULL, 0, 0);
		if (p.x <= limit)
			last = pos;
	}
	return last;
}

/* First overflow marks the wrapping point. Unlike fitting an ellipsis,
 * wrapping calls this repeatedly on the remainder of a paragraph. */
size_t atom__text_fit_row(struct atom_font *f, const char *s, size_t len, int maxw)
{
	struct atom__pen p = {0};
	int64_t limit = (int64_t)maxw * 64;
	for (size_t pos = 0; pos < len;) {
		size_t at = pos;
		atom__pen_step(f, &p, next_cp(s, len, &pos), NULL, 0, 0);
		if (p.x > limit)
			return at;
	}
	return len;
}

int atom_text_draw(struct atom_surface *dst, struct atom_font *f, int x,
	int y, const char *s, size_t len, atom_color c)
{
	struct atom__pen p = {.x = (int64_t)x * 64};
	run(f, &p, s, len, dst, y, c);
	return round_up(p.x);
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
	struct atom__pen p = {0};
	size_t n = 0, pos = 0;
	int64_t limit = (int64_t)maxw * 64;
	while (pos < len) {
		uint32_t cp = next_cp(s, len, &pos);
		if (cp == '\n')
			break;
		atom__pen_step(f, &p, cp, NULL, 0, 0);
		if (cp == ' ')
			continue;
		struct atom__pen with_suffix = p;
		atom__pen_step(f, &with_suffix, 0x2026, NULL, 0, 0);
		if (with_suffix.x <= limit)
			n = pos;
	}
	if (n == 0 && atom_text_width(f, ELLIPSIS, sizeof(ELLIPSIS) - 1) > maxw)
		return;
	p = (struct atom__pen){.x = (int64_t)x * 64};
	run(f, &p, s, n, dst, y, c);
	atom__pen_step(f, &p, 0x2026, dst, y, c);
}

size_t atom_text_break(struct atom_font *f, const char *s, size_t len,
	int maxw, size_t *next)
{
	struct atom__pen p = {0};
	int64_t limit = (int64_t)(maxw > 0 ? maxw : 1) * 64;
	size_t pos = 0;
	size_t last_space = (size_t)-1; /* byte offset of a breakable space */
	while (pos < len) {
		size_t at = pos;
		uint32_t cp = next_cp(s, len, &pos);
		if (cp == '\n') {
			*next = pos;
			return at;
		}
		atom__pen_step(f, &p, cp, NULL, 0, 0);
		if (cp == ' ') {
			last_space = at;
			continue;
		}
		if (p.x > limit) {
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
