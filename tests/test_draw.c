/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Drawing: fills, clipping, rounded corners, borders, mask blits,
 * colours and the damage list. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "atom/draw.h"

#define W 32
#define H 24

static uint32_t px[W * H];
static struct atom_surface s;

static uint32_t at(int x, int y)
{
	return px[y * W + x] & 0xffffffu;
}

static void clear(void)
{
	memset(px, 0, sizeof(px));
	atom_surface_init(&s, px, W, H, W);
}

/* The loops as they were before 0.6.10, which tested or blended every
 * pixel. The faster ones must leave the same pixels. */

static uint32_t old_blend(uint32_t dst, atom_color c, unsigned a, bool argb)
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

static unsigned old_cover(struct atom_rect r, int rad, int x, int y)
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
	unsigned in = 0;
	for (int sy = 0; sy < 4; sy++) {
		for (int sx = 0; sx < 4; sx++) {
			float dx = (float)x + (sx + 0.5f) / 4.0f - cx;
			float dy = (float)y + (sy + 0.5f) / 4.0f - cy;
			if (dx * dx + dy * dy <= (float)rad * (float)rad)
				in++;
		}
	}
	return in * 255u / 16u;
}

static int old_radius(struct atom_rect r, int radius)
{
	if (radius < 0)
		radius = 0;
	if (radius * 2 > r.w)
		radius = r.w / 2;
	if (radius * 2 > r.h)
		radius = r.h / 2;
	return radius;
}

/* width 0 fills; more draws a border. */
static void old_shape(struct atom_surface *d, struct atom_rect r, int radius,
	int width, atom_color c)
{
	radius = old_radius(r, radius);
	struct atom_rect in = atom_rect_inset(r, width);
	int in_radius = radius > width ? radius - width : 0;
	struct atom_rect v = atom_rect_intersect(r, d->clip);
	if (atom_rect_empty(v) || ATOM_ALPHA(c) == 0)
		return;
	for (int y = v.y; y < v.y + v.h; y++) {
		for (int x = v.x; x < v.x + v.w; x++) {
			unsigned a = old_cover(r, radius, x, y);
			if (width > 0 && !atom_rect_empty(in) &&
			    atom_rect_contains(in, x, y)) {
				unsigned inner = old_cover(in, in_radius, x, y);
				a = a > inner ? a - inner : 0;
			}
			uint32_t *p = &d->px[y * d->stride + x];
			*p = old_blend(*p, c, a, d->argb);
		}
	}
}

#define RW 48
#define RH 40
#define RSTRIDE 53

static uint32_t seed = 0x2545f491u;

static uint32_t rnd(void)
{
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return seed;
}

static int between(int lo, int hi)
{
	return lo + (int)(rnd() % (uint32_t)(hi - lo + 1));
}

/* Random shapes over random pixels, clips and colours. */
static void compare_shapes(int rounds)
{
	static uint32_t got[RSTRIDE * RH], want[RSTRIDE * RH];
	int differ = 0;
	for (int i = 0; i < rounds; i++) {
		for (int k = 0; k < RSTRIDE * RH; k++)
			got[k] = want[k] = rnd();
		struct atom_surface a, b;
		atom_surface_init(&a, got, RW, RH, RSTRIDE);
		atom_surface_init(&b, want, RW, RH, RSTRIDE);
		a.argb = b.argb = (rnd() & 1) != 0;
		if (rnd() & 1) {
			struct atom_rect clip = { between(-4, RW), between(-4, RH),
				between(0, RW), between(0, RH) };
			atom_draw_clip(&a, clip);
			atom_draw_clip(&b, clip);
		}
		struct atom_rect r = { between(-12, RW), between(-12, RH),
			between(-2, RW + 8), between(-2, RH + 8) };
		int radius = between(-2, rnd() & 1 ? 8 : 40);
		int width = between(0, rnd() & 1 ? 3 : 30);
		atom_color c = rnd();
		if (rnd() & 1)
			c |= 0xff000000u;
		if (width == 0)
			atom_draw_rrect(&a, r, radius, c);
		else
			atom_draw_rrect_border(&a, r, radius, width, c);
		old_shape(&b, r, radius, width, c);
		if (memcmp(got, want, sizeof(got)) != 0 && differ++ == 0)
			fprintf(stderr, "differs: round %d, %dx%d at %d,%d, radius %d, "
				"width %d, colour %08x\n", i, r.w, r.h, r.x, r.y, radius,
				width, (unsigned)c);
	}
	CHECK(differ == 0);
}

/* Long runs are drawn several pixels at once (src/draw/simd.h). They must
 * match the one-pixel formula in old_blend. */

/* Every colour alpha over every destination value and channel value. */
static void compare_blends(void)
{
	static uint32_t got[256], want[256];
	int differ = 0;
	for (int argb = 0; argb < 2; argb++) {
		for (unsigned a = 0; a < 256; a++) {
			for (unsigned v = 0; v < 256; v++) {
				atom_color c = (a << 24) | (v << 16) |
					((255 - v) << 8) | (v ^ 0x5au);
				for (unsigned k = 0; k < 256; k++) {
					got[k] = k * 0x01010101u;
					want[k] = old_blend(got[k], c, 255,
						argb != 0);
				}
				struct atom_surface d;
				atom_surface_init(&d, got, 256, 1, 256);
				d.argb = argb != 0;
				atom_draw_fill(&d,
					(struct atom_rect){ 0, 0, 256, 1 }, c);
				differ += memcmp(got, want, sizeof(got)) != 0;
			}
		}
	}
	CHECK(differ == 0);
}

/* Every coverage with every colour alpha, through a mask. */
static void compare_coverage(void)
{
	static uint32_t got[256], want[256];
	static uint8_t mask[256];
	int differ = 0;
	for (int argb = 0; argb < 2; argb++) {
		for (unsigned a = 0; a < 256; a++) {
			for (int round = 0; round < 32; round++) {
				atom_color c = (a << 24) | (rnd() & 0xffffffu);
				/* Rising, falling, then runs of four alike. */
				for (unsigned k = 0; k < 256; k++) {
					mask[k] = (uint8_t)(round == 0 ? k :
						round == 1 ? 255 - k :
						round == 2 ? (k / 4) % 2 * 255 :
						rnd());
					got[k] = rnd();
					want[k] = old_blend(got[k], c, mask[k],
						argb != 0);
				}
				struct atom_surface d;
				atom_surface_init(&d, got, 256, 1, 256);
				d.argb = argb != 0;
				atom_draw_mask(&d, 0, 0, mask, 256, 1, 256, c);
				differ += memcmp(got, want, sizeof(got)) != 0;
			}
		}
	}
	CHECK(differ == 0);
}

/* Every row start within 16 bytes and every short width, for fills and
 * masks, with the pixels around the run left alone. The mask is allocated
 * to size, so make sanitize sees a read past it. */
static void compare_runs(void)
{
	enum { LEN = 64 };
	static uint32_t got[LEN], want[LEN];
	int differ = 0;
	for (int argb = 0; argb < 2; argb++) {
		for (int start = 0; start < 8; start++) {
			for (int n = 1; n <= 40; n++) {
				uint8_t *mask = malloc((size_t)n);
				CHECK(mask != NULL);
				if (mask == NULL)
					return;
				for (int kind = 0; kind < 4; kind++) {
					atom_color c = rnd();
					if (kind & 1)
						c |= 0xff000000u;
					for (int k = 0; k < LEN; k++)
						got[k] = want[k] = rnd();
					for (int k = 0; k < n; k++) {
						uint32_t r = rnd() % 4;
						mask[k] = (uint8_t)(r == 0 ? 0 :
							r == 1 ? 255 : rnd());
						want[start + k] = old_blend(
							want[start + k], c,
							kind < 2 ? 255 : mask[k],
							argb != 0);
					}
					struct atom_surface d;
					atom_surface_init(&d, got, LEN, 1, LEN);
					d.argb = argb != 0;
					if (kind < 2)
						atom_draw_fill(&d,
							(struct atom_rect){ start,
								0, n, 1 }, c);
					else
						atom_draw_mask(&d, start, 0, mask,
							n, 1, n, c);
					differ += memcmp(got, want,
						sizeof(got)) != 0;
				}
				free(mask);
			}
		}
	}
	CHECK(differ == 0);
}

/* A lower header, such as tam-last's, gives the X a smaller square. The X
 * itself is the same, pixel for pixel, at every scale. */
static void test_close_x(void)
{
	enum { N = 72 };
	static uint32_t big[N * N], small[N * N];
	static const unsigned scales[] = { 120, 150, 180, 200, 240 };
	const atom_color fg = ATOM_RGB(220, 230, 240);
	for (size_t i = 0; i < sizeof scales / sizeof *scales; i++) {
		int side = (int)((28 * scales[i] + 60) / 120);
		int lit = 0;
		struct atom_surface a, b;
		memset(big, 0, sizeof big);
		memset(small, 0, sizeof small);
		atom_surface_init(&a, big, N, N, N);
		atom_surface_init(&b, small, N, N, N);
		atom_draw_close(&a, (struct atom_rect){ 4, 4, side, side },
			scales[i], fg, false, false, false);
		atom_draw_close(&b, (struct atom_rect){ 6, 6, side - 4, side - 4 },
			scales[i], fg, false, false, false);
		for (size_t p = 0; p < N * N; p++)
			lit += (big[p] & 0xffffffu) != 0;
		CHECK(lit > 0 && memcmp(big, small, sizeof big) == 0);

		/* The pointer fills the square, with round corners. */
		int mid = 4 + side / 2;
		atom_draw_close(&a, (struct atom_rect){ 4, 4, side, side },
			scales[i], fg, false, true, false);
		CHECK((big[5 * N + mid] & 0xffffffu) != 0);
		CHECK((big[4 * N + 4] & 0xffffffu) == 0);
	}
}

int main(void)
{
	clear();
	atom_draw_fill(&s, (struct atom_rect){ 2, 2, 4, 3 }, ATOM_RGB(255, 0, 0));
	CHECK(at(2, 2) == 0xff0000 && at(5, 4) == 0xff0000);
	CHECK(at(6, 2) == 0 && at(2, 5) == 0 && at(1, 2) == 0);
	/* Off the surface is clipped, not written. */
	atom_draw_fill(&s, (struct atom_rect){ -10, -10, 1000, 12 },
		ATOM_RGB(0, 255, 0));
	CHECK(at(0, 0) == 0x00ff00 && at(W - 1, 1) == 0x00ff00 && at(0, 2) == 0);

	/* The clip limits drawing and comes back. */
	clear();
	struct atom_rect old = atom_draw_clip(&s, (struct atom_rect){ 4, 4, 2, 2 });
	atom_draw_fill(&s, (struct atom_rect){ 0, 0, W, H }, ATOM_RGB(0, 0, 255));
	CHECK(at(4, 4) == 0x0000ff && at(5, 5) == 0x0000ff);
	CHECK(at(3, 4) == 0 && at(6, 5) == 0);
	s.clip = old;

	/* Half-transparent white over black is mid grey. */
	clear();
	atom_draw_fill(&s, (struct atom_rect){ 0, 0, 1, 1 }, 0x80ffffffu);
	CHECK(at(0, 0) == 0x808080);

	/* ARGB blends in premultiplied space and clears within the clip. */
	clear();
	s.argb = true;
	atom_draw_fill(&s, (struct atom_rect){ 0, 0, 2, 1 }, 0x80ff0000u);
	CHECK(px[0] == 0x80800000u && px[1] == 0x80800000u);
	atom_draw_fill(&s, (struct atom_rect){ 0, 0, 1, 1 }, 0x8000ff00u);
	CHECK(px[0] == 0xc0408000u);
	atom_draw_clip(&s, (struct atom_rect){ 0, 0, 1, 1 });
	atom_draw_clear(&s, (struct atom_rect){ 0, 0, 2, 1 });
	CHECK(px[0] == 0 && px[1] == 0x80800000u);

	/* Rounded corners: the corner pixel is empty, an edge pixel near
	 * the corner partly covered, the middle full. */
	clear();
	atom_draw_rrect(&s, (struct atom_rect){ 0, 0, 16, 16 }, 6,
		ATOM_RGB(255, 255, 255));
	CHECK(at(0, 0) == 0);
	unsigned edge = at(1, 2) & 0xff;
	CHECK(edge > 0 && edge < 255);
	CHECK(at(8, 8) == 0xffffff && at(8, 0) == 0xffffff);
	CHECK(at(15, 15) == 0);
	/* A radius larger than the box is limited to half of it. */
	clear();
	atom_draw_rrect(&s, (struct atom_rect){ 0, 0, 4, 4 }, 50,
		ATOM_RGB(255, 255, 255));
	CHECK(at(2, 2) != 0);

	/* A border leaves the inside alone. */
	clear();
	atom_draw_rrect_border(&s, (struct atom_rect){ 0, 0, 12, 12 }, 0, 1,
		ATOM_RGB(255, 255, 255));
	CHECK(at(0, 5) == 0xffffff && at(11, 5) == 0xffffff);
	CHECK(at(5, 0) == 0xffffff && at(5, 11) == 0xffffff);
	CHECK(at(5, 5) == 0 && at(1, 1) == 0);

	/* Mask blits blend by coverage, clipped. */
	clear();
	uint8_t mask[4] = { 0, 255, 128, 255 };
	atom_draw_mask(&s, W - 1, 0, mask, 2, 2, 2, ATOM_RGB(255, 255, 255));
	CHECK(at(W - 1, 0) == 0);
	CHECK((at(W - 1, 1) & 0xff) == 128);

	/* Colours. */
	atom_color c;
	CHECK(atom_color_parse("#0f1410", &c) && c == 0xff0f1410u);
	CHECK(atom_color_parse("#fff", &c) && c == 0xffffffffu);
	CHECK(atom_color_parse("#11223344", &c) && c == 0x44112233u);
	CHECK(!atom_color_parse("0f1410", &c));
	CHECK(!atom_color_parse("#12345", &c));
	CHECK(!atom_color_parse("#gggggg", &c));
	CHECK(atom_color_mix(0xff000000u, 0xffffffffu, 255) == 0xffffffffu);
	CHECK(atom_color_mix(0xff000000u, 0xffffffffu, 0) == 0xff000000u);

	/* Polygons: an axis-aligned square covers whole pixels exactly, a
	 * half-pixel edge gives half coverage, and the clip still holds. */
	clear();
	const float square[] = { 4, 4, 10, 4, 10, 10, 4, 10 };
	CHECK(atom_draw_polygon(&s, square, 4, ATOM_RGB(255, 255, 255)) == 0);
	CHECK(at(4, 4) == 0xffffff && at(9, 9) == 0xffffff);
	CHECK(at(3, 4) == 0 && at(10, 4) == 0 && at(4, 10) == 0);
	clear();
	const float half[] = { 2.5f, 2, 6, 2, 6, 4, 2.5f, 4 };
	CHECK(atom_draw_polygon(&s, half, 4, ATOM_RGB(255, 255, 255)) == 0);
	CHECK(at(3, 2) == 0xffffff && (at(2, 2) & 0xff) > 100 &&
		(at(2, 2) & 0xff) < 156 && at(1, 2) == 0);
	/* The opposite winding covers the same pixels. */
	clear();
	const float reversed[] = { 4, 4, 4, 10, 10, 10, 10, 4 };
	CHECK(atom_draw_polygon(&s, reversed, 4, ATOM_RGB(255, 255, 255)) == 0);
	CHECK(at(4, 4) == 0xffffff && at(9, 9) == 0xffffff && at(10, 9) == 0);
	/* A right triangle covers about half its square. */
	clear();
	const float triangle[] = { 0, 0, 16, 0, 0, 16 };
	CHECK(atom_draw_polygon(&s, triangle, 3, ATOM_RGB(255, 255, 255)) == 0);
	unsigned total = 0;
	for (int y = 0; y < 16; y++)
		for (int x = 0; x < 16; x++)
			total += at(x, y) & 0xff;
	CHECK(total > 255 * 120 && total < 255 * 136);
	/* Far-off and clipped shapes draw only inside the clip. */
	clear();
	old = atom_draw_clip(&s, (struct atom_rect){ 0, 0, 8, 8 });
	const float huge[] = { -1e9f, -1e9f, 1e9f, -1e9f, 1e9f, 1e9f, -1e9f, 1e9f };
	CHECK(atom_draw_polygon(&s, huge, 4, ATOM_RGB(255, 255, 255)) == 0);
	s.clip = old;
	CHECK(at(0, 0) == 0xffffff && at(7, 7) == 0xffffff && at(8, 8) == 0);
	/* Bad input is refused without drawing. */
	clear();
	const float nan_points[] = { 0, 0, 10, 0, 0, NAN };
	CHECK(atom_draw_polygon(&s, nan_points, 3, ATOM_RGB(255, 255, 255)) == -1);
	CHECK(atom_draw_polygon(&s, square, 2, ATOM_RGB(255, 255, 255)) == -1);
	CHECK(atom_draw_polygon(&s, square, ATOM_DRAW_POINTS_MAX + 1,
		ATOM_RGB(255, 255, 255)) == -1);
	CHECK(atom_draw_polyline(&s, square, 2, 0, ATOM_RGB(255, 255, 255)) == -1);
	CHECK(at(4, 4) == 0);

	/* A polyline two pixels wide stays in its band and joins without
	 * gaps; a disc covers its middle and not its bounding corners. */
	clear();
	const float zigzag[] = { 2, 12, 10, 6, 18, 12, 26, 6 };
	CHECK(atom_draw_polyline(&s, zigzag, 4, 2, ATOM_RGB(255, 255, 255)) == 0);
	CHECK((at(6, 9) & 0xff) > 200 && (at(14, 9) & 0xff) > 200 &&
		(at(10, 6) & 0xff) > 60);
	CHECK(at(10, 12) == 0 && at(6, 2) == 0 && at(6, 15) == 0);
	clear();
	CHECK(atom_draw_disc(&s, 16, 12, 5, ATOM_RGB(255, 255, 255)) == 0);
	CHECK(at(16, 12) == 0xffffff && at(12, 12) == 0xffffff &&
		at(11, 7) == 0 && at(21, 17) == 0);
	CHECK(atom_draw_disc(&s, 16, 12, -1, ATOM_RGB(255, 255, 255)) == -1);

	/* Damage: nearby rectangles merge, distant ones stay apart, a full
	 * list becomes everything, and nothing leaves the bounds. */
	struct atom_damage d;
	const struct atom_rect *r;
	atom_damage_reset(&d, 100, 100);
	CHECK(atom_damage_empty(&d));
	atom_damage_add(&d, (struct atom_rect){ 0, 0, 10, 10 });
	atom_damage_add(&d, (struct atom_rect){ 5, 0, 10, 10 });
	CHECK(atom_damage_rects(&d, &r) == 1 && r[0].w == 15);
	atom_damage_add(&d, (struct atom_rect){ 80, 80, 10, 10 });
	CHECK(atom_damage_rects(&d, &r) == 2);
	atom_damage_add(&d, (struct atom_rect){ 95, 95, 50, 50 });
	int n = atom_damage_rects(&d, &r);
	for (int i = 0; i < n; i++)
		CHECK(r[i].x + r[i].w <= 100 && r[i].y + r[i].h <= 100);
	for (int i = 0; i < 40; i++)
		atom_damage_add(&d, (struct atom_rect){ (i % 8) * 12, (i / 8) * 20,
			2, 2 });
	CHECK(d.full && atom_damage_rects(&d, &r) == 1 && r[0].w == 100);

	compare_shapes(200000);
	compare_blends();
	compare_coverage();
	compare_runs();
	test_close_x();

	CHECK_DONE("test_draw");
}
