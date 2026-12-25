/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Rectangles, rounded rectangles, borders, mask blits and polygons. */
#include "atom/draw.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "atom/raster.h"
#include "simd.h"

#define ATOM_PI 3.14159265358979f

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

/* Blend c into row[x0..x1) at full coverage. */
static void span(uint32_t *row, int x0, int x1, atom_color c, bool argb)
{
	if (ATOM_ALPHA(c) == 255) {
		uint32_t v = 0xff000000u | (c & 0xffffffu);
		for (int x = x0 + simd_fill(row + x0, x1 - x0, v); x < x1; x++)
			row[x] = v;
	} else if (ATOM_ALPHA(c) != 0) {
		for (int x = x0 + simd_blend(row + x0, x1 - x0, c, argb);
		    x < x1; x++)
			row[x] = blend(row[x], c, 255, argb);
	}
}

void atom_draw_fill(struct atom_surface *s, struct atom_rect r, atom_color c)
{
	r = atom_rect_intersect(r, s->clip);
	if (atom_rect_empty(r) || ATOM_ALPHA(c) == 0)
		return;
	for (int y = r.y; y < r.y + r.h; y++)
		span(s->px + (size_t)y * (size_t)s->stride, r.x, r.x + r.w, c,
			s->argb);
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

static int min_int(int a, int b)
{
	return a < b ? a : b;
}

static int max_int(int a, int b)
{
	return a > b ? a : b;
}

/* Blend row y of rounded rect r between x0 and x1, which lie inside r.
 * Only the pixels in the corner squares need their coverage worked out. */
static void rrect_row(uint32_t *row, struct atom_rect r, int radius, int y,
	int x0, int x1, atom_color c, bool argb)
{
	if (y >= r.y + radius && y < r.y + r.h - radius) {
		span(row, x0, x1, c, argb);
		return;
	}
	int left = r.x + radius, right = r.x + r.w - radius;
	for (int x = x0; x < min_int(x1, left); x++)
		row[x] = blend(row[x], c, rrect_cover(r, radius, x, y), argb);
	span(row, max_int(x0, left), min_int(x1, right), c, argb);
	for (int x = max_int(x0, right); x < x1; x++)
		row[x] = blend(row[x], c, rrect_cover(r, radius, x, y), argb);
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
	for (int y = v.y; y < v.y + v.h; y++)
		rrect_row(s->px + (size_t)y * (size_t)s->stride, r, radius, y,
			v.x, v.x + v.w, c, s->argb);
}

/* The border's part of row y between x0 and x1, where the pixels also lie
 * in the inner rounded rect: what the outer one covers and it does not. */
static void border_corner(uint32_t *row, struct atom_rect r, int radius,
	struct atom_rect in, int in_radius, int y, int x0, int x1,
	atom_color c, bool argb)
{
	for (int x = x0; x < x1; x++) {
		unsigned outer = rrect_cover(r, radius, x, y);
		unsigned inner = rrect_cover(in, in_radius, x, y);
		if (outer > inner)
			row[x] = blend(row[x], c, outer - inner, argb);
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
	int end = v.x + v.w;
	for (int y = v.y; y < v.y + v.h; y++) {
		uint32_t *row = s->px + (size_t)y * (size_t)s->stride;
		if (atom_rect_empty(in) || y < in.y || y >= in.y + in.h) {
			rrect_row(row, r, radius, y, v.x, end, c, s->argb);
			continue;
		}
		/* Left and right of the inner rect the border is the outer
		 * shape. Within it, only its corners let any colour through. */
		bool corner_row = y < in.y + in_radius ||
			y >= in.y + in.h - in_radius;
		int k = corner_row ? in_radius : 0;
		int in_end = in.x + in.w;
		rrect_row(row, r, radius, y, v.x, min_int(end, in.x), c, s->argb);
		border_corner(row, r, radius, in, in_radius, y,
			max_int(v.x, in.x), min_int(end, in.x + k), c, s->argb);
		border_corner(row, r, radius, in, in_radius, y,
			max_int(v.x, in_end - k), min_int(end, in_end), c, s->argb);
		rrect_row(row, r, radius, y, max_int(v.x, in_end), end, c,
			s->argb);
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
		int done = simd_mask(row + v.x, m + (v.x - x), v.w, c, s->argb);
		for (int px = v.x + done; px < v.x + v.w; px++) {
			unsigned a = m[px - x];
			if (a)
				row[px] = blend(row[px], c, a, s->argb);
		}
	}
}

static bool points_valid(const float *xy, size_t n, size_t least, size_t most)
{
	if (xy == NULL || n < least || n > most)
		return false;
	for (size_t i = 0; i < 2 * n; i++)
		if (!isfinite(xy[i]))
			return false;
	return true;
}

int atom_draw_polygon(struct atom_surface *s, const float *xy, size_t n,
	atom_color c)
{
	if (!points_valid(xy, n, 3, ATOM_DRAW_POINTS_MAX))
		return -1;
	float x0 = xy[0], x1 = xy[0], y0 = xy[1], y1 = xy[1];
	for (size_t i = 1; i < n; i++) {
		x0 = fminf(x0, xy[2 * i]);
		x1 = fmaxf(x1, xy[2 * i]);
		y0 = fminf(y0, xy[2 * i + 1]);
		y1 = fmaxf(y1, xy[2 * i + 1]);
	}
	/* Clip in float space first so huge coordinates never reach int. */
	struct atom_rect k = s->clip;
	x0 = fmaxf(floorf(x0), (float)k.x);
	y0 = fmaxf(floorf(y0), (float)k.y);
	x1 = fminf(ceilf(x1) + 1, (float)(k.x + k.w));
	y1 = fminf(ceilf(y1), (float)(k.y + k.h));
	if (x1 <= x0 || y1 <= y0)
		return 0;
	struct atom_rect r = { (int)x0, (int)y0, (int)x1 - (int)x0, (int)y1 - (int)y0 };
	uint8_t *mask = malloc((size_t)r.w * (size_t)r.h);
	if (mask == NULL)
		return -1;
	int status = atom_raster_polygon(xy, n, (float)-r.x, (float)-r.y, mask, r.w, r.h);
	if (status == 0)
		atom_draw_mask(s, r.x, r.y, mask, r.w, r.h, r.w, c);
	free(mask);
	return status;
}

int atom_draw_polyline(struct atom_surface *s, const float *xy, size_t n,
	float width, atom_color c)
{
	if (!points_valid(xy, n, 2, ATOM_DRAW_POINTS_MAX / 2) || !isfinite(width) ||
	    width <= 0)
		return -1;
	float *ring = malloc(4 * n * sizeof(float));
	float *dir = malloc(2 * n * sizeof(float));
	if (ring == NULL || dir == NULL) {
		free(ring);
		free(dir);
		return -1;
	}
	/* Unit direction of each segment; a zero-length one borrows the last. */
	float lx = 1, ly = 0;
	for (size_t i = 0; i + 1 < n; i++) {
		float dx = xy[2 * i + 2] - xy[2 * i], dy = xy[2 * i + 3] - xy[2 * i + 1];
		float len = hypotf(dx, dy);
		if (len > 1e-6f) {
			lx = dx / len;
			ly = dy / len;
		}
		dir[2 * i] = lx;
		dir[2 * i + 1] = ly;
	}
	float half = width / 2;
	for (size_t i = 0; i < n; i++) {
		size_t a = i > 0 ? i - 1 : 0, b = i + 1 < n ? i : n - 2;
		float tx = dir[2 * a] + dir[2 * b], ty = dir[2 * a + 1] + dir[2 * b + 1];
		float len = hypotf(tx, ty);
		if (len < 1e-6f) {
			tx = dir[2 * b];
			ty = dir[2 * b + 1];
			len = 1;
		}
		tx /= len;
		ty /= len;
		/* The miter grows as the turn sharpens; cap it at four. */
		float cosine = tx * dir[2 * b] + ty * dir[2 * b + 1];
		float reach = half / fmaxf(fabsf(cosine), 0.25f);
		float nx = -ty * reach, ny = tx * reach;
		ring[2 * i] = xy[2 * i] + nx;
		ring[2 * i + 1] = xy[2 * i + 1] + ny;
		size_t back = 2 * n - 1 - i;
		ring[2 * back] = xy[2 * i] - nx;
		ring[2 * back + 1] = xy[2 * i + 1] - ny;
	}
	int status = atom_draw_polygon(s, ring, 2 * n, c);
	free(ring);
	free(dir);
	return status;
}

int atom_draw_disc(struct atom_surface *s, float cx, float cy, float r,
	atom_color c)
{
	if (!isfinite(cx) || !isfinite(cy) || !isfinite(r) || r <= 0 || r > 4096)
		return -1;
	float xy[2 * 64];
	int n = (int)ceilf(2 * ATOM_PI * r / 2);
	n = n < 12 ? 12 : n > 64 ? 64 : n;
	for (int i = 0; i < n; i++) {
		float t = 2 * ATOM_PI * (float)i / (float)n;
		xy[2 * i] = cx + r * cosf(t);
		xy[2 * i + 1] = cy + r * sinf(t);
	}
	return atom_draw_polygon(s, xy, (size_t)n, c);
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
