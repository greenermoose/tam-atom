/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The close X of every Tamlinux panel and window: one shape, one weight,
 * one highlight, whoever draws the rest of the header. */
#include "atom/draw.h"

static atom_color with_alpha(atom_color c, uint8_t alpha)
{
	return (c & 0x00ffffffu) | ((uint32_t)alpha << 24);
}

static int scaled(int logical, unsigned scale120)
{
	return (int)(((long)logical * (long)scale120 + 60) / 120);
}

void atom_draw_close(struct atom_surface *s, struct atom_rect r,
	unsigned scale120, atom_color fg, bool bright, bool hover, bool pressed)
{
	if (hover)
		atom_draw_rrect(s, r, scaled(6, scale120),
			with_alpha(fg, pressed ? 40 : 26));

	float cx = (float)r.x + (float)r.w * 0.5f;
	float cy = (float)r.y + (float)r.h * 0.5f;
	float sc = (float)scaled(100, scale120) / 100.0f;
	if (sc < 1.0f)
		sc = 1.0f;
	atom_color ic = bright || hover || pressed ? fg : with_alpha(fg, 210);

	float d = 5.2f * sc;
	float stroke = 2.0f * sc;
	float d1[4] = { cx - d, cy - d, cx + d, cy + d };
	float d2[4] = { cx + d, cy - d, cx - d, cy + d };
	atom_draw_polyline(s, d1, 2, stroke, ic);
	atom_draw_polyline(s, d2, 2, stroke, ic);

	float cap = stroke * 0.48f;
	atom_draw_disc(s, cx - d, cy - d, cap, ic);
	atom_draw_disc(s, cx + d, cy + d, cap, ic);
	atom_draw_disc(s, cx + d, cy - d, cap, ic);
	atom_draw_disc(s, cx - d, cy + d, cap, ic);
}
