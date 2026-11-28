/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <math.h>

#include "atom/keys.h"
#include "atom/proto.h"
#include "internal.h"

struct panes {
	enum atom_orient axis;
	double ratio;
	int drag_offset;
};

static const struct atom_class panes_class;

static struct atom_rect slot_clip(const atom_widget *w)
{
	return w->geom;
}

static const struct atom_class slot_class = {
	.name = "box",
	.internal_slot = true,
	.child_clip = slot_clip,
	.container = true,
	.single_child = true,
};

static int length(struct atom_rect r, enum atom_orient axis)
{
	return axis == ATOM_HORIZONTAL ? r.w : r.h;
}

static int start(struct atom_rect r, enum atom_orient axis)
{
	return axis == ATOM_HORIZONTAL ? r.x : r.y;
}

static int handle_size(const atom_widget *w)
{
	return atom__px(w, 8);
}

static void side_measure(atom_widget *slot, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	*min = *nat = 0;
	if (slot->first != NULL && slot->first->visible)
		atom__measure(slot->first, axis, for_size, min, nat);
}

static void panes_measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	const struct panes *p = w->priv;
	int left_min, left_nat, right_min, right_nat;
	side_measure(w->first, axis, axis == p->axis ? for_size : -1,
		&left_min, &left_nat);
	side_measure(w->last, axis, axis == p->axis ? for_size : -1,
		&right_min, &right_nat);
	if (axis == p->axis) {
		*min = left_min + right_min + handle_size(w);
		*nat = left_nat + right_nat + handle_size(w);
	} else {
		*min = left_min > right_min ? left_min : right_min;
		*nat = left_nat > right_nat ? left_nat : right_nat;
	}
}

static void place_axis(atom_widget *w, struct atom_rect rect, enum atom_orient axis,
	int offset, int size)
{
	if (axis == ATOM_HORIZONTAL) {
		rect.x += offset;
		rect.w = size;
	} else {
		rect.y += offset;
		rect.h = size;
	}
	atom__place(w, rect);
	if (w->cls == &slot_class && w->first != NULL)
		atom__place(w->first, rect);
}

static void panes_allocate(atom_widget *w)
{
	const struct panes *p = w->priv;
	int total = length(w->geom, p->axis);
	int handle = handle_size(w);
	if (handle > total)
		handle = total;
	int available = total - handle;
	int first = (int)round(available * p->ratio);
	int left_min, right_min, nat;
	int cross = p->axis == ATOM_HORIZONTAL ? w->geom.h : w->geom.w;
	side_measure(w->first, p->axis, cross, &left_min, &nat);
	side_measure(w->last, p->axis, cross, &right_min, &nat);
	if (left_min <= available && right_min <= available - left_min) {
		if (first < left_min)
			first = left_min;
		if (first > available - right_min)
			first = available - right_min;
	}
	place_axis(w->first, w->geom, p->axis, 0, first);
	place_axis(w->first->next, w->geom, p->axis, first, handle);
	place_axis(w->last, w->geom, p->axis, first + handle, available - first);
}

static void divider_draw(atom_widget *w, struct atom_surface *s)
{
	const struct panes *p = w->parent->priv;
	struct atom_rect line = w->geom;
	if (p->axis == ATOM_HORIZONTAL) {
		line.x += line.w / 2;
		line.w = 1;
	} else {
		line.y += line.h / 2;
		line.h = 1;
	}
	atom_draw_fill(s, line, atom_theme_color(atom__theme(), "button", "",
		w->hover || w->pressed || w->focused ? "focus" : NULL,
		w->hover || w->pressed || w->focused ? "ring" : "border"));
}

static bool divider_event(atom_widget *w, const struct atom_event *ev)
{
	atom_widget *parent = w->parent;
	struct panes *p = parent->priv;
	bool horizontal = p->axis == ATOM_HORIZONTAL;
	int pos = horizontal ? ev->x : ev->y;
	int available = length(parent->geom, p->axis) - length(w->geom, p->axis);
	if (ev->type == ATOM_EV_PRESS) {
		p->drag_offset = pos - start(w->geom, p->axis);
		atom_focus(w);
		return true;
	}
	if (ev->type == ATOM_EV_MOTION && w->pressed && available > 0) {
		int offset = pos - start(parent->geom, p->axis) - p->drag_offset;
		atom_panes_ratio_set(parent, (double)offset / available);
		return true;
	}
	if (ev->type == ATOM_EV_KEY && ev->mods == 0 && available > 0) {
		uint32_t previous = horizontal ? ATOM_KEY_LEFT : ATOM_KEY_UP;
		uint32_t next = horizontal ? ATOM_KEY_RIGHT : ATOM_KEY_DOWN;
		if (ev->key == previous || ev->key == next) {
			int current = start(w->geom, p->axis) - start(parent->geom, p->axis);
			atom_panes_ratio_set(parent, (double)current / available +
				(ev->key == next ? 0.05 : -0.05));
			return true;
		}
	}
	return false;
}

static uint32_t divider_cursor(const atom_widget *w)
{
	const struct panes *p = w->parent->priv;
	return p->axis == ATOM_HORIZONTAL ? ATOM_CURSOR_SHAPE_COL_RESIZE :
		ATOM_CURSOR_SHAPE_ROW_RESIZE;
}

static const struct atom_class divider_class = {
	.cursor = divider_cursor,
	.name = "separator", .draw = divider_draw, .event = divider_event,
	.focusable = true, .internal_slot = true,
};

static const struct atom_class panes_class = {
	.name = "panes", .internal_children = true, .measure = panes_measure, .allocate = panes_allocate,
	.container = true,
};

atom_widget *atom_panes_add(atom_widget *parent, enum atom_orient axis)
{
	if (axis != ATOM_HORIZONTAL && axis != ATOM_VERTICAL)
		return NULL;
	atom_widget *w = atom__new(&panes_class, parent, sizeof(struct panes));
	if (w == NULL)
		return NULL;
	*(struct panes *)w->priv = (struct panes){ .axis = axis, .ratio = 0.5 };
	atom_widget *first = atom__new(&slot_class, w, 0);
	atom_widget *divider = atom__new(&divider_class, w, 0);
	atom_widget *second = atom__new(&slot_class, w, 0);
	atom_widget *left = first != NULL ? atom_box_add(first, ATOM_VERTICAL) : NULL;
	atom_widget *right = second != NULL ? atom_box_add(second, ATOM_VERTICAL) : NULL;
	if (left == NULL || divider == NULL || right == NULL) {
		atom_del(w);
		return NULL;
	}
	atom_box_padding_set(left, 0);
	atom_box_padding_set(right, 0);
	return w;
}

atom_widget *atom_panes_first(const atom_widget *w)
{
	return w != NULL && !w->dead && w->cls == &panes_class ? w->first->first : NULL;
}

atom_widget *atom_panes_second(const atom_widget *w)
{
	return w != NULL && !w->dead && w->cls == &panes_class ? w->last->first : NULL;
}

void atom_panes_ratio_set(atom_widget *w, double ratio)
{
	if (w == NULL || w->dead || w->cls != &panes_class || !isfinite(ratio))
		return;
	struct panes *p = w->priv;
	p->ratio = fmin(1.0, fmax(0.0, ratio));
	atom__relayout(w);
}

double atom_panes_ratio_get(const atom_widget *w)
{
	return w != NULL && !w->dead && w->cls == &panes_class ?
		((const struct panes *)w->priv)->ratio : 0;
}
