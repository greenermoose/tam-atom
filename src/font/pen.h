/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Placing one character after another, with kerning, for code that mixes
 * fonts and colours in one line. Not installed. */
#ifndef ATOM_FONT_PEN_H
#define ATOM_FONT_PEN_H

#include "atom/font.h"

struct atom__pen {
	int64_t x;    /* 1/64 pixel */
	uint16_t gid; /* the last glyph, 0 at the start or after a font change */
	uint8_t face;
};

/* Put cp at the pen and move it on. dst may be NULL, to measure. */
void atom__pen_step(struct atom_font *f, struct atom__pen *p, uint32_t cp,
	struct atom_surface *dst, int y, atom_color color);

#endif
