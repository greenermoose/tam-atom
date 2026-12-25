/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copy-forward between a window's two buffers (frame.h). */
#include "frame.h"

#include <stdlib.h>
#include <string.h>

void atom__frames_reset(struct atom_frames *f, int w, int h)
{
	for (int i = 0; i < 2; i++) {
		atom_damage_reset(&f->missing[i], w, h);
		atom_damage_all(&f->missing[i]);
		f->good_gen[i] = 0;
	}
}

static void copy_rects(struct atom_buffer *dst, const struct atom_buffer *src,
	const struct atom_damage *d)
{
	const struct atom_rect *rects;
	int n = atom_damage_rects(d, &rects);
	for (int i = 0; i < n; i++) {
		struct atom_rect r = atom_rect_intersect(rects[i],
			(struct atom_rect){ 0, 0, dst->width, dst->height });
		for (int y = r.y; y < r.y + r.h; y++)
			memcpy(dst->pixels + (size_t)y * (size_t)dst->width + (size_t)r.x,
				src->pixels + (size_t)y * (size_t)src->width + (size_t)r.x,
				(size_t)r.w * sizeof(uint32_t));
	}
}

struct atom_rect atom__shift_strip(const struct atom_shift *shift)
{
	struct atom_rect v = shift->view;
	if (shift->dx != 0) {
		int n = abs(shift->dx) < v.w ? abs(shift->dx) : v.w;
		return (struct atom_rect){
			shift->dx > 0 ? v.x : v.x + v.w - n, v.y, n, v.h };
	}
	int n = abs(shift->dy) < v.h ? abs(shift->dy) : v.h;
	return (struct atom_rect){ v.x, shift->dy > 0 ? v.y : v.y + v.h - n,
		v.w, n };
}

void atom__shift_pixels(uint32_t *dst, const uint32_t *src, int width,
	int height, const struct atom_shift *shift)
{
	struct atom_rect v = atom_rect_intersect(shift->view,
		(struct atom_rect){ 0, 0, width, height });
	int dx = shift->dx, dy = shift->dy;
	int rows = v.h - abs(dy), cols = v.w - abs(dx);
	if (atom_rect_empty(v) || rows <= 0 || cols <= 0 ||
	    (dst == src && dx == 0 && dy == 0))
		return;
	int top = v.y + (dy > 0 ? dy : 0);
	int left = v.x + (dx > 0 ? dx : 0);
	/* Moving down within one buffer, start at the bottom. */
	for (int i = 0; i < rows; i++) {
		int y = dy > 0 ? top + rows - 1 - i : top + i;
		memmove(dst + (size_t)y * (size_t)width + (size_t)left,
			src + (size_t)(y - dy) * (size_t)width +
				(size_t)(left - dx),
			(size_t)cols * sizeof(uint32_t));
	}
}

/* Copy what d lists outside skip: above, below, left and right of it. */
static void copy_around(struct atom_buffer *dst, const struct atom_buffer *src,
	const struct atom_damage *d, struct atom_rect skip)
{
	const struct atom_rect *rects;
	int n = atom_damage_rects(d, &rects);
	int right = skip.x + skip.w, bottom = skip.y + skip.h;
	const struct atom_rect around[4] = {
		{ 0, 0, dst->width, skip.y },
		{ 0, bottom, dst->width, dst->height - bottom },
		{ 0, skip.y, skip.x, skip.h },
		{ right, skip.y, dst->width - right, skip.h },
	};
	for (int i = 0; i < n; i++) {
		for (int j = 0; j < 4; j++) {
			struct atom_damage part;
			atom_damage_reset(&part, dst->width, dst->height);
			atom_damage_add(&part,
				atom_rect_intersect(rects[i], around[j]));
			copy_rects(dst, src, &part);
		}
	}
}

struct atom_damage atom__frames_prepare(struct atom_frames *f,
	struct atom_buffer bufs[2], int idx, const struct atom_damage *damage,
	const struct atom_shift *shift)
{
	struct atom_damage draw = *damage;
	struct atom_buffer *b = &bufs[idx];
	const struct atom_buffer *o = &bufs[1 - idx];
	if (draw.full)
		return draw;
	if (f->good_gen[idx] != b->gen) {
		atom_damage_all(&draw);
	} else if (!atom_damage_empty(&f->missing[idx])) {
		/* Frames went into the other buffer since b was drawn, so it
		 * holds the newest one. */
		if (f->good_gen[1 - idx] != o->gen || o->width != b->width ||
		    o->height != b->height) {
			atom_damage_all(&draw);
		} else if (shift == NULL) {
			copy_rects(b, o, &f->missing[idx]);
		} else {
			/* The view comes across already moved. */
			copy_around(b, o, &f->missing[idx], shift->view);
			atom__shift_pixels(b->pixels, o->pixels, b->width,
				b->height, shift);
		}
	} else if (shift != NULL) {
		atom__shift_pixels(b->pixels, b->pixels, b->width, b->height,
			shift);
	}
	return draw;
}

void atom__frames_done(struct atom_frames *f, const struct atom_buffer bufs[2],
	int idx, const struct atom_damage *damage)
{
	const struct atom_buffer *b = &bufs[idx];
	atom_damage_reset(&f->missing[idx], b->width, b->height);
	if (f->missing[1 - idx].bounds.w != b->width ||
	    f->missing[1 - idx].bounds.h != b->height) {
		atom_damage_reset(&f->missing[1 - idx], b->width, b->height);
		atom_damage_all(&f->missing[1 - idx]);
	} else {
		atom_damage_merge(&f->missing[1 - idx], damage);
	}
	f->good_gen[idx] = b->gen;
}
