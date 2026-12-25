/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Keeping a window's two buffers current. Each buffer remembers what
 * changed since it was last drawn; before a frame goes into it, those
 * rectangles are copied across from the other buffer, which holds the
 * newest frame (buffer age). The buffers need not alternate: the
 * compositor may hand the same one back many frames in a row. */
#ifndef ATOM_UI_FRAME_H
#define ATOM_UI_FRAME_H

#include "atom/draw.h"
#include "atom/shm.h"

struct atom_frames {
	struct atom_damage missing[2]; /* changed since buffer i was drawn */
	unsigned good_gen[2];          /* buffer i holds a whole frame */
};

/* Pixels that only moved since the last frame: view's go right by dx or
 * down by dy (left or up when negative). One of the two is zero. */
struct atom_shift {
	struct atom_rect view;
	int dx, dy;
};

/* The part of view that moving the pixels leaves to be painted. */
struct atom_rect atom__shift_strip(const struct atom_shift *shift);
/* Move view's pixels from src into dst. Both are width x height with no
 * padding, and may be the same. */
void atom__shift_pixels(uint32_t *dst, const uint32_t *src, int width,
	int height, const struct atom_shift *shift);

/* Forget both buffers' contents; the next frame into each is drawn whole. */
void atom__frames_reset(struct atom_frames *f, int w, int h);
/* Make bufs[idx] current apart from damage, and return what to paint:
 * damage, or everything when bufs[idx] cannot be brought up to date.
 * With a shift (or NULL), its view is moved from the newest frame, and
 * damage must cover the strip that uncovers. */
struct atom_damage atom__frames_prepare(struct atom_frames *f,
	struct atom_buffer bufs[2], int idx, const struct atom_damage *damage,
	const struct atom_shift *shift);
/* Record that the frame with this damage went into bufs[idx]. The damage
 * here is all that changed, a shifted view included. */
void atom__frames_done(struct atom_frames *f, const struct atom_buffer bufs[2],
	int idx, const struct atom_damage *damage);

#endif
