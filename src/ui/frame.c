/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copy-forward between a window's two buffers (frame.h). */
#include "frame.h"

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

struct atom_damage atom__frames_prepare(struct atom_frames *f,
	struct atom_buffer bufs[2], int idx, const struct atom_damage *damage)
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
		if (f->good_gen[1 - idx] == o->gen && o->width == b->width &&
		    o->height == b->height)
			copy_rects(b, o, &f->missing[idx]);
		else
			atom_damage_all(&draw);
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
