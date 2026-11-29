/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Drawing: fills, clipping, rounded corners, borders, mask blits,
 * colours and the damage list. */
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

	CHECK_DONE("test_draw");
}
