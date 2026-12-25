/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copy-forward between two buffers (src/ui/frame.c): whatever order the
 * compositor hands the buffers back in, the one drawn into must end up
 * equal to the scene. Regression test for B1: frames went A, A, A, B and
 * B showed pixels from frames it had missed. */
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "frame.h"

enum { W = 64, H = 48 };

static uint32_t scene[W * H];
static uint32_t pixels[2][W * H];
static struct atom_buffer bufs[2];
static struct atom_frames frames;
static uint32_t ink = 1;

static void reset(void)
{
	memset(scene, 0, sizeof(scene));
	for (int i = 0; i < 2; i++) {
		/* Garbage, as in a fresh shm buffer we must not trust. */
		for (int p = 0; p < W * H; p++)
			pixels[i][p] = 0xdeadbeefu;
		bufs[i] = (struct atom_buffer){ .id = 1, .pixels = pixels[i],
			.width = W, .height = H, .gen = 100 + (unsigned)i };
	}
	atom__frames_reset(&frames, W, H);
}

/* Change the scene inside r, and add r to the damage. */
static void change(struct atom_damage *d, struct atom_rect r)
{
	r = atom_rect_intersect(r, (struct atom_rect){ 0, 0, W, H });
	ink++;
	for (int y = r.y; y < r.y + r.h; y++)
		for (int x = r.x; x < r.x + r.w; x++)
			scene[y * W + x] = ink;
	atom_damage_add(d, r);
}

static void change_all(struct atom_damage *d)
{
	change(d, (struct atom_rect){ 0, 0, W, H });
	atom_damage_all(d);
}

/* Draw one frame into bufs[idx] as the window does: prepare, paint the
 * scene inside the returned rectangles only, done. True when the buffer
 * then equals the scene. */
static bool frame(int idx, const struct atom_damage *d)
{
	struct atom_damage draw = atom__frames_prepare(&frames, bufs, idx, d,
		NULL);
	const struct atom_rect *rects;
	int n = atom_damage_rects(&draw, &rects);
	for (int i = 0; i < n; i++)
		for (int y = rects[i].y; y < rects[i].y + rects[i].h; y++)
			memcpy(pixels[idx] + y * W + rects[i].x, scene + y * W + rects[i].x,
				(size_t)rects[i].w * sizeof(uint32_t));
	atom__frames_done(&frames, bufs, idx, d);
	return memcmp(pixels[idx], scene, sizeof(scene)) == 0;
}

static struct atom_damage fresh(void)
{
	struct atom_damage d;
	atom_damage_reset(&d, W, H);
	return d;
}

/* B1 exactly: a relayout lands only in A, then B is used. */
static void test_reused_buffer(void)
{
	reset();
	struct atom_damage d = fresh();
	change_all(&d);
	CHECK(frame(0, &d));          /* A: first frame */
	d = fresh();
	change(&d, (struct atom_rect){ 4, 4, 10, 10 });
	CHECK(frame(1, &d));          /* B: first frame, drawn whole */
	d = fresh();
	change_all(&d);               /* relayout */
	CHECK(frame(0, &d));          /* A */
	d = fresh();
	change(&d, (struct atom_rect){ 30, 20, 8, 8 });
	CHECK(frame(0, &d));          /* A again: B now two frames behind */
	d = fresh();
	change(&d, (struct atom_rect){ 40, 30, 6, 6 });
	CHECK(frame(0, &d));          /* A again */
	d = fresh();
	change(&d, (struct atom_rect){ 1, 40, 5, 5 });
	CHECK(frame(1, &d));          /* B: must catch up on all of it */
}

/* An empty frame (nothing changed) never needs a copy. */
static void test_same_buffer(void)
{
	reset();
	struct atom_damage d = fresh();
	change_all(&d);
	CHECK(frame(0, &d));
	for (int i = 0; i < 5; i++) {
		d = fresh();
		change(&d, (struct atom_rect){ i * 7, i * 5, 9, 9 });
		CHECK(frame(0, &d));
	}
	CHECK(!atom_damage_empty(&frames.missing[1]));
	CHECK(atom_damage_empty(&frames.missing[0]));
}

/* A recreated buffer (new gen) is drawn whole, and so is a buffer whose
 * partner cannot be trusted. */
static void test_new_buffer(void)
{
	reset();
	struct atom_damage d = fresh();
	change_all(&d);
	CHECK(frame(0, &d));
	d = fresh();
	change(&d, (struct atom_rect){ 2, 2, 3, 3 });
	CHECK(frame(1, &d));
	bufs[0].gen = 200;                 /* A recreated */
	for (int p = 0; p < W * H; p++)
		pixels[0][p] = 0xdeadbeefu;
	d = fresh();
	change(&d, (struct atom_rect){ 10, 10, 3, 3 });
	CHECK(frame(0, &d));
	bufs[0].gen = 201;                 /* A recreated again, unused */
	d = fresh();
	change(&d, (struct atom_rect){ 20, 10, 3, 3 });
	CHECK(frame(1, &d));               /* B behind A, A untrusted */
}

/* More separate rectangles than the damage list holds. */
static void test_overflow(void)
{
	reset();
	struct atom_damage d = fresh();
	change_all(&d);
	CHECK(frame(0, &d));
	d = fresh();
	change(&d, (struct atom_rect){ 0, 0, 1, 1 });
	CHECK(frame(1, &d));
	for (int i = 0; i < ATOM_DAMAGE_MAX + 4; i++) {
		d = fresh();
		change(&d, (struct atom_rect){ (i * 13) % W, (i * 11) % H, 1, 1 });
		CHECK(frame(0, &d));
	}
	d = fresh();
	CHECK(frame(1, &d));
}

/* A full repaint is about to replace even the pixels this buffer missed.
 * Preparing it must not copy the previous frame first. */
static void test_full_repaint(void)
{
	reset();
	struct atom_damage d = fresh();
	change_all(&d);
	CHECK(frame(0, &d));
	change_all(&d);
	CHECK(frame(1, &d));
	uint32_t before = pixels[0][0];
	CHECK(before != pixels[1][0]);
	change_all(&d);
	struct atom_damage draw = atom__frames_prepare(&frames, bufs, 0, &d,
		NULL);
	CHECK(draw.full);
	CHECK(pixels[0][0] == before);
	CHECK(frame(0, &d));
}

/* Random scenes and random buffer order. */
static void test_random(void)
{
	reset();
	srand(1);
	struct atom_damage d = fresh();
	change_all(&d);
	CHECK(frame(0, &d));
	int bad = 0;
	for (int f = 0; f < 2000; f++) {
		d = fresh();
		int n = rand() % 4;
		if (rand() % 50 == 0)
			change_all(&d);
		for (int i = 0; i < n; i++)
			change(&d, (struct atom_rect){ rand() % W, rand() % H,
				1 + rand() % 20, 1 + rand() % 20 });
		int idx = rand() % 5 == 0 ? 1 : 0;   /* mostly A, as on tam-pane */
		if (!frame(idx, &d))
			bad++;
	}
	CHECK(bad == 0);
}

/* The view's pixels move, in either buffer, while other things change. */
static void test_shift(void)
{
	reset();
	srand(2);
	struct atom_damage d = fresh();
	change_all(&d);
	CHECK(frame(0, &d));
	int bad = 0;
	for (int f = 0; f < 4000; f++) {
		struct atom_shift shift = { { 4 + rand() % 8, 3 + rand() % 8,
			30, 20 }, 0, 0 };
		if (rand() % 2 == 0)
			shift.dx = rand() % 59 - 29;
		else
			shift.dy = rand() % 39 - 19;
		struct atom_rect v = shift.view;
		atom__shift_pixels(scene, scene, W, H, &shift);
		struct atom_damage paint = fresh();
		change(&paint, atom__shift_strip(&shift));
		if (rand() % 3 == 0)
			change(&paint, (struct atom_rect){ rand() % W,
				rand() % H, 1 + rand() % 20, 1 + rand() % 20 });
		struct atom_damage changed = paint;
		atom_damage_add(&changed, v);
		int idx = rand() % 3 == 0 ? 1 : 0;
		struct atom_damage draw = atom__frames_prepare(&frames, bufs,
			idx, &paint, &shift);
		const struct atom_rect *rects;
		int n = atom_damage_rects(&draw, &rects);
		for (int i = 0; i < n; i++)
			for (int y = rects[i].y; y < rects[i].y + rects[i].h; y++)
				memcpy(pixels[idx] + y * W + rects[i].x,
					scene + y * W + rects[i].x,
					(size_t)rects[i].w * sizeof(uint32_t));
		atom__frames_done(&frames, bufs, idx, &changed);
		if (memcmp(pixels[idx], scene, sizeof(scene)) != 0)
			bad++;
	}
	CHECK(bad == 0);
}

int main(void)
{
	test_shift();
	test_reused_buffer();
	test_same_buffer();
	test_new_buffer();
	test_overflow();
	test_full_repaint();
	test_random();
	CHECK_DONE("test_frames");
}
