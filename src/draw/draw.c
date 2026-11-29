/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Rectangles, rounded rectangles, borders and mask blits. */
#include "atom/draw.h"

#include <math.h>
#include <string.h>

void atom_surface_init(struct atom_surface *s, uint32_t *px, int w, int h,
	int stride)
{
	s->px = px;
	s->w = w;
	s->h = h;
	s->stride = stride;
	s->argb = false;
	s->clip = (struct atom_rect){ 0, 0, w, h };
}

bool atom_rect_empty(struct atom_rect r)
{
	return r.w <= 0 || r.h <= 0;
}

struct atom_rect atom_rect_intersect(struct atom_rect a, struct atom_rect b)
{
	int x0 = a.x > b.x ? a.x : b.x;
	int y0 = a.y > b.y ? a.y : b.y;
	int x1 = a.x + a.w < b.x + b.w ? a.x + a.w : b.x + b.w;
	int y1 = a.y + a.h < b.y + b.h ? a.y + a.h : b.y + b.h;
	if (x1 <= x0 || y1 <= y0)
		return (struct atom_rect){ 0, 0, 0, 0 };
	return (struct atom_rect){ x0, y0, x1 - x0, y1 - y0 };
}

struct atom_rect atom_rect_union(struct atom_rect a, struct atom_rect b)
{
	if (atom_rect_empty(a))
		return b;
	if (atom_rect_empty(b))
		return a;
	int x0 = a.x < b.x ? a.x : b.x;
	int y0 = a.y < b.y ? a.y : b.y;
	int x1 = a.x + a.w > b.x + b.w ? a.x + a.w : b.x + b.w;
	int y1 = a.y + a.h > b.y + b.h ? a.y + a.h : b.y + b.h;
	return (struct atom_rect){ x0, y0, x1 - x0, y1 - y0 };
}

bool atom_rect_contains(struct atom_rect r, int x, int y)
{
	return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

struct atom_rect atom_rect_inset(struct atom_rect r, int d)
{
	r.x += d;
	r.y += d;
	r.w -= 2 * d;
	r.h -= 2 * d;
	if (r.w < 0)
		r.w = 0;
	if (r.h < 0)
		r.h = 0;
	return r;
}

struct atom_rect atom_draw_clip(struct atom_surface *s, struct atom_rect r)
{
	struct atom_rect old = s->clip;
	s->clip = atom_rect_intersect(r, (struct atom_rect){ 0, 0, s->w, s->h });
	return old;
}

/* dst blended with c at coverage a (0..255), c's own alpha included. */
static inline uint32_t blend(uint32_t dst, atom_color c, unsigned a, bool argb)
{
	a = (a * ATOM_ALPHA(c) + 127) / 255;
	if (a == 0)
		return dst;
	if (a >= 255)
		return 0xff000000u | (c & 0xffffffu);
	unsigned ia = 255 - a;
	unsigned r = (((c >> 16) & 0xff) * a + ((dst >> 16) & 0xff) * ia + 127) / 255;
	unsigned g = (((c >> 8) & 0xff) * a + ((dst >> 8) & 0xff) * ia + 127) / 255;
	unsigned b = ((c & 0xff) * a + (dst & 0xff) * ia + 127) / 255;
	unsigned out_a = argb ? a + (ATOM_ALPHA(dst) * ia + 127) / 255 : 255;
	return (out_a << 24) | (r << 16) | (g << 8) | b;
}

void atom_draw_clear(struct atom_surface *s, struct atom_rect r)
{
	r = atom_rect_intersect(r, s->clip);
	if (atom_rect_empty(r))
		return;
	for (int y = r.y; y < r.y + r.h; y++)
		memset(s->px + (size_t)y * (size_t)s->stride + r.x, 0,
			(size_t)r.w * sizeof(*s->px));
}

void atom_draw_fill(struct atom_surface *s, struct atom_rect r, atom_color c)
{
	r = atom_rect_intersect(r, s->clip);
	if (atom_rect_empty(r) || ATOM_ALPHA(c) == 0)
		return;
	for (int y = r.y; y < r.y + r.h; y++) {
		uint32_t *row = s->px + (size_t)y * (size_t)s->stride;
		if (ATOM_ALPHA(c) == 255) {
			uint32_t v = 0xff000000u | (c & 0xffffffu);
			for (int x = r.x; x < r.x + r.w; x++)
				row[x] = v;
		} else {
			for (int x = r.x; x < r.x + r.w; x++)
				row[x] = blend(row[x], c, 255, s->argb);
		}
	}
}

/* Coverage (0..255) of the pixel (px, py) by a rounded rectangle, for a
 * pixel inside a corner square. cx, cy is the corner circle's centre. */
static unsigned corner_cover(float px, float py, float cx, float cy,
	float rad)
{
	/* 4x4 supersampling: exact enough at small radii, cheap because
	 * only corner pixels come here. */
	unsigned in = 0;
	for (int sy = 0; sy < 4; sy++) {
		for (int sx = 0; sx < 4; sx++) {
			float dx = px + (sx + 0.5f) / 4.0f - cx;
			float dy = py + (sy + 0.5f) / 4.0f - cy;
			if (dx * dx + dy * dy <= rad * rad)
				in++;
		}
	}
	return in * 255u / 16u;
}

/* Coverage of pixel (x, y) by rounded rect r with radius rad. */
static unsigned rrect_cover(struct atom_rect r, int rad, int x, int y)
{
	if (rad <= 0)
		return 255;
	int lx = x - r.x, ly = y - r.y;
	int rx = r.x + r.w - 1 - x, ry = r.y + r.h - 1 - y;
	bool left = lx < rad, right = rx < rad, top = ly < rad, bottom = ry < rad;
	if (!((left || right) && (top || bottom)))
		return 255;
	float cx = left ? (float)(r.x + rad) : (float)(r.x + r.w - rad);
	float cy = top ? (float)(r.y + rad) : (float)(r.y + r.h - rad);
	return corner_cover((float)x, (float)y, cx, cy, (float)rad);
}

static int clamp_radius(struct atom_rect r, int radius)
{
	if (radius < 0)
		radius = 0;
	if (radius * 2 > r.w)
		radius = r.w / 2;
	if (radius * 2 > r.h)
		radius = r.h / 2;
	return radius;
}

void atom_draw_rrect(struct atom_surface *s, struct atom_rect r, int radius,
	atom_color c)
{
	radius = clamp_radius(r, radius);
	if (radius == 0) {
		atom_draw_fill(s, r, c);
		return;
	}
	struct atom_rect v = atom_rect_intersect(r, s->clip);
	if (atom_rect_empty(v) || ATOM_ALPHA(c) == 0)
		return;
	for (int y = v.y; y < v.y + v.h; y++) {
		uint32_t *row = s->px + (size_t)y * (size_t)s->stride;
		bool corner_row = y < r.y + radius || y >= r.y + r.h - radius;
		for (int x = v.x; x < v.x + v.w; x++) {
			unsigned a = corner_row ? rrect_cover(r, radius, x, y) : 255;
			row[x] = blend(row[x], c, a, s->argb);
		}
	}
}

void atom_draw_rrect_border(struct atom_surface *s, struct atom_rect r,
	int radius, int width, atom_color c)
{
	if (width <= 0)
		return;
	radius = clamp_radius(r, radius);
	struct atom_rect in = atom_rect_inset(r, width);
	int in_radius = radius > width ? radius - width : 0;
	struct atom_rect v = atom_rect_intersect(r, s->clip);
	if (atom_rect_empty(v) || ATOM_ALPHA(c) == 0)
		return;
	for (int y = v.y; y < v.y + v.h; y++) {
		uint32_t *row = s->px + (size_t)y * (size_t)s->stride;
		for (int x = v.x; x < v.x + v.w; x++) {
			unsigned outer = rrect_cover(r, radius, x, y);
			unsigned inner = 0;
			if (!atom_rect_empty(in) && atom_rect_contains(in, x, y))
				inner = rrect_cover(in, in_radius, x, y);
			unsigned a = outer > inner ? outer - inner : 0;
			if (a > 0)
				row[x] = blend(row[x], c, a, s->argb);
		}
	}
}

void atom_draw_mask(struct atom_surface *s, int x, int y, const uint8_t *mask,
	int w, int h, int mstride, atom_color c)
{
	struct atom_rect v = atom_rect_intersect((struct atom_rect){ x, y, w, h },
		s->clip);
	if (atom_rect_empty(v))
		return;
	for (int py = v.y; py < v.y + v.h; py++) {
		uint32_t *row = s->px + (size_t)py * (size_t)s->stride;
		const uint8_t *m = mask + (size_t)(py - y) * (size_t)mstride;
		for (int px = v.x; px < v.x + v.w; px++) {
			unsigned a = m[px - x];
			if (a)
				row[px] = blend(row[px], c, a, s->argb);
		}
	}
}

static int hexval(char ch)
{
	if (ch >= '0' && ch <= '9')
		return ch - '0';
	if (ch >= 'a' && ch <= 'f')
		return ch - 'a' + 10;
	if (ch >= 'A' && ch <= 'F')
		return ch - 'A' + 10;
	return -1;
}

bool atom_color_parse(const char *text, atom_color *c)
{
	if (text == NULL || text[0] != '#')
		return false;
	size_t n = strlen(text + 1);
	if (n != 3 && n != 6 && n != 8)
		return false;
	int v[8];
	for (size_t i = 0; i < n; i++)
		if ((v[i] = hexval(text[1 + i])) < 0)
			return false;
	unsigned r, g, b, a = 255;
	if (n == 3) {
		r = (unsigned)v[0] * 17;
		g = (unsigned)v[1] * 17;
		b = (unsigned)v[2] * 17;
	} else {
		r = (unsigned)(v[0] * 16 + v[1]);
		g = (unsigned)(v[2] * 16 + v[3]);
		b = (unsigned)(v[4] * 16 + v[5]);
		if (n == 8)
			a = (unsigned)(v[6] * 16 + v[7]);
	}
	*c = (a << 24) | (r << 16) | (g << 8) | b;
	return true;
}

atom_color atom_color_mix(atom_color a, atom_color b, unsigned t)
{
	if (t > 255)
		t = 255;
	unsigned it = 255 - t;
	uint32_t out = 0;
	for (int shift = 0; shift < 32; shift += 8) {
		unsigned ca = (a >> shift) & 0xff, cb = (b >> shift) & 0xff;
		out |= ((ca * it + cb * t + 127) / 255) << shift;
	}
	return out;
}

/* Damage. */

void atom_damage_reset(struct atom_damage *d, int w, int h)
{
	d->n = 0;
	d->full = false;
	d->bounds = (struct atom_rect){ 0, 0, w, h };
}

void atom_damage_all(struct atom_damage *d)
{
	d->full = true;
	d->n = 0;
}

static long area(struct atom_rect r)
{
	return (long)r.w * (long)r.h;
}

void atom_damage_add(struct atom_damage *d, struct atom_rect r)
{
	if (d->full)
		return;
	r = atom_rect_intersect(r, d->bounds);
	if (atom_rect_empty(r))
		return;
	/* Merge with an existing rectangle when the union wastes little:
	 * at most a quarter more than the two areas together. */
	for (int i = 0; i < d->n; i++) {
		struct atom_rect u = atom_rect_union(d->r[i], r);
		if (area(u) * 4 <= (area(d->r[i]) + area(r)) * 5) {
			d->r[i] = d->r[d->n - 1];
			d->n--;
			atom_damage_add(d, u);
			return;
		}
	}
	if (d->n >= ATOM_DAMAGE_MAX) {
		atom_damage_all(d);
		return;
	}
	d->r[d->n++] = r;
}

void atom_damage_merge(struct atom_damage *d, const struct atom_damage *src)
{
	if (src->full) {
		atom_damage_all(d);
		return;
	}
	for (int i = 0; i < src->n; i++)
		atom_damage_add(d, src->r[i]);
}

bool atom_damage_empty(const struct atom_damage *d)
{
	return !d->full && d->n == 0;
}

int atom_damage_rects(const struct atom_damage *d, const struct atom_rect **out)
{
	if (d->full) {
		*out = &d->bounds;
		return atom_rect_empty(d->bounds) ? 0 : 1;
	}
	*out = d->r;
	return d->n;
}
