/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Boxes: children in a row or a column. Space is shared as GTK shares it
 * (minimums first, then towards natural sizes evenly, so one more pixel
 * never makes a jump), and what is left goes by expand weight as in EFL's
 * box (ideas/gtk.md, ideas/efl.md). */
#include <stdlib.h>

#include "internal.h"

struct box {
	enum atom_orient dir;
	int spacing, padding; /* logical; -1 for the theme's */
};

#define BOX_CHILDREN_MAX 256

void atom__box_measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat, enum atom_orient dir, int spacing, int padding)
{
	int n = 0, lo = 0, hi = 0;
	int inner = for_size >= 0 ? for_size - 2 * padding : -1;
	if (for_size >= 0 && inner < 0)
		inner = 0;
	for (atom_widget *c = w->first; c != NULL; c = c->next) {
		if (!c->visible || c->dead || c->overlay)
			continue;
		n++;
		/* A column asked its height for a known width passes the
		 * width on, so wrapped labels can say how tall they get. A
		 * row cannot know its children's widths yet. */
		int cf = o == ATOM_VERTICAL && dir == ATOM_VERTICAL ? inner : -1;
		int cmin, cnat;
		atom__measure(c, o, cf, &cmin, &cnat);
		if (o == dir) {
			lo += cmin;
			hi += cnat;
		} else {
			lo = cmin > lo ? cmin : lo;
			hi = cnat > hi ? cnat : hi;
		}
	}
	if (o == dir && n > 1) {
		lo += spacing * (n - 1);
		hi += spacing * (n - 1);
	}
	*min = lo + 2 * padding;
	*nat = hi + 2 * padding;
}

struct share {
	atom_widget *w;
	int min, nat, size;
};

static int cmp_gap(const void *a, const void *b)
{
	const struct share *x = *(struct share *const *)a;
	const struct share *y = *(struct share *const *)b;
	int gx = x->nat - x->min, gy = y->nat - y->min;
	return (gx > gy) - (gx < gy);
}

void atom__box_allocate(atom_widget *w, enum atom_orient dir, int spacing,
	int padding)
{
	struct share sh[BOX_CHILDREN_MAX];
	struct share *order[BOX_CHILDREN_MAX];
	int n = 0;
	struct atom_rect in = atom_rect_inset(w->geom, padding);
	int along = dir == ATOM_HORIZONTAL ? in.w : in.h;
	int across = dir == ATOM_HORIZONTAL ? in.h : in.w;
	for (atom_widget *c = w->first; c != NULL; c = c->next) {
		if (!c->visible || c->dead || c->overlay) {
			c->geom = (struct atom_rect){ in.x, in.y, 0, 0 };
			continue;
		}
		if (n >= BOX_CHILDREN_MAX) {
			c->geom = (struct atom_rect){ in.x, in.y, 0, 0 };
			continue;
		}
		sh[n].w = c;
		/* A column's children know their width, so ask their height
		 * for it (wrapped text). */
		atom__measure(c, dir, dir == ATOM_VERTICAL ? across : -1,
			&sh[n].min, &sh[n].nat);
		sh[n].size = sh[n].min;
		order[n] = &sh[n];
		n++;
	}
	if (n == 0)
		return;
	int space = along - spacing * (n - 1);
	for (int i = 0; i < n; i++)
		space -= sh[i].min;
	/* Towards natural sizes, smallest gaps first, evenly (GTK's
	 * gtk_distribute_natural_allocation). */
	if (space > 0) {
		qsort(order, (size_t)n, sizeof(order[0]), cmp_gap);
		for (int i = 0; i < n && space > 0; i++) {
			int left = n - i;
			int glue = (space + left - 1) / left;
			int gap = order[i]->nat - order[i]->min;
			int give = gap < glue ? gap : glue;
			order[i]->size += give;
			space -= give;
		}
	}
	/* The rest by expand weight. */
	if (space > 0) {
		long total = 0;
		for (int i = 0; i < n; i++)
			total += dir == ATOM_HORIZONTAL ? sh[i].w->expand_x :
				sh[i].w->expand_y;
		if (total > 0) {
			int given = 0, last = -1;
			for (int i = 0; i < n; i++) {
				int wt = dir == ATOM_HORIZONTAL ? sh[i].w->expand_x :
					sh[i].w->expand_y;
				if (wt <= 0)
					continue;
				int extra = (int)((long)space * wt / total);
				sh[i].size += extra;
				given += extra;
				last = i;
			}
			if (last >= 0)
				sh[last].size += space - given;
			space = 0;
		}
	}
	/* Nobody expands: the children sit at the start (EFL centres them;
	 * GTK keeps them at the start, which reads better in forms). */
	int pos = dir == ATOM_HORIZONTAL ? in.x : in.y;
	for (int i = 0; i < n; i++) {
		struct atom_rect r;
		if (dir == ATOM_HORIZONTAL)
			r = (struct atom_rect){ pos, in.y, sh[i].size, across };
		else
			r = (struct atom_rect){ in.x, pos, across, sh[i].size };
		atom__place(sh[i].w, r);
		/* Along the box a child fills its share: alignment only acts
		 * across, or when the child stays below its share. */
		pos += sh[i].size + spacing;
	}
}

static int box_spacing(const atom_widget *w)
{
	const struct box *b = w->priv;
	return b->spacing >= 0 ? atom__px(w, b->spacing) :
		atom__metric(w, "spacing");
}

static int box_padding(const atom_widget *w)
{
	const struct box *b = w->priv;
	return b->padding >= 0 ? atom__px(w, b->padding) :
		atom__metric(w, "padding");
}

static void box_measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat)
{
	const struct box *b = w->priv;
	atom__box_measure(w, o, for_size, min, nat, b->dir, box_spacing(w),
		box_padding(w));
}

static void box_allocate(atom_widget *w)
{
	const struct box *b = w->priv;
	atom__box_allocate(w, b->dir, box_spacing(w), box_padding(w));
}

static void box_draw(atom_widget *w, struct atom_surface *s)
{
	atom_draw_rrect(s, w->geom, atom__metric(w, "radius"), atom__color(w, "bg"));
}

const struct atom_class atom__box_class = {
	.name = "box",
	.measure = box_measure,
	.allocate = box_allocate,
	.draw = box_draw,
	.container = true,
};

atom_widget *atom_box_add(atom_widget *parent, enum atom_orient o)
{
	atom_widget *w = atom__new(&atom__box_class, parent, sizeof(struct box));
	if (w == NULL)
		return NULL;
	struct box *b = w->priv;
	b->dir = o;
	b->spacing = -1;
	b->padding = -1;
	return w;
}

void atom_box_spacing_set(atom_widget *w, int spacing)
{
	if (w == NULL || w->cls != &atom__box_class)
		return;
	((struct box *)w->priv)->spacing = spacing < 0 ? -1 : spacing;
	atom__relayout(w);
}

void atom_box_padding_set(atom_widget *w, int padding)
{
	if (w == NULL || w->cls != &atom__box_class)
		return;
	((struct box *)w->priv)->padding = padding < 0 ? -1 : padding;
	atom__relayout(w);
}

enum atom_orient atom__box_dir(const atom_widget *w)
{
	if (w != NULL && w->cls == &atom__box_class)
		return ((const struct box *)w->priv)->dir;
	return ATOM_VERTICAL; /* windows are columns */
}
