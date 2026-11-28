/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Separators: a one-pixel line across the box they sit in, with a little
 * space on each side. */
#include "internal.h"

static void separator_measure(atom_widget *w, enum atom_orient o,
	int for_size, int *min, int *nat)
{
	(void)for_size;
	enum atom_orient dir = atom__box_dir(w->parent);
	if (o != dir) {
		*min = *nat = 0; /* it stretches across */
		return;
	}
	int line = atom__px(w, atom_theme_core_metric(atom__theme(), "border"));
	if (line < 1)
		line = 1;
	*min = *nat = line + 2 * atom__metric(w, "margin");
}

static void separator_draw(atom_widget *w, struct atom_surface *s)
{
	enum atom_orient dir = atom__box_dir(w->parent);
	int line = atom__px(w, atom_theme_core_metric(atom__theme(), "border"));
	if (line < 1)
		line = 1;
	struct atom_rect r = w->geom;
	if (dir == ATOM_VERTICAL) {
		r.y += (r.h - line) / 2;
		r.h = line;
	} else {
		r.x += (r.w - line) / 2;
		r.w = line;
	}
	atom_draw_fill(s, r, atom__color(w, "fg"));
}

const struct atom_class atom__separator_class = {
	.name = "separator",
	.measure = separator_measure,
	.draw = separator_draw,
};

atom_widget *atom_separator_add(atom_widget *parent)
{
	return atom__new(&atom__separator_class, parent, 0);
}
