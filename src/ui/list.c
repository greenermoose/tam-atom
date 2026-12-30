/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>

#include "atom/evdev.h"
#include "scroll.h"
#include "win.h"

struct row {
	atom_widget *widget;
	size_t index;
	int y;           /* where it was placed */
	uint64_t placed; /* by which call of place */
};

struct list {
	struct atom_scroll scroll; /* first, as in the scroller */
	struct row *rows;
	size_t count, selected, pressed_row;
	size_t pooled, capacity;
	int logical_height, height;
	uint64_t pass;  /* calls of place */
	int64_t offset; /* the rows are placed for */
	bool reveal;
	atom_cb build;
	atom_list_fill_cb fill;
	void *data;
};

static void measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	(void)for_size;
	struct list *p = w->priv;
	*min = atom__px(w, axis == ATOM_HORIZONTAL ? 48 : p->logical_height);
	*nat = atom__px(w, axis == ATOM_HORIZONTAL ? 260 :
		p->logical_height * (p->count < 8 ? (int)p->count : 8));
}

static void resize_pool(atom_widget *w, size_t want)
{
	struct list *p = w->priv;
	if (want == p->pooled)
		return;
	while (p->pooled > want)
		atom_del(p->rows[--p->pooled].widget);
	if (want > p->capacity) {
		struct row *rows = realloc(p->rows, want * sizeof(*rows));
		if (rows == NULL)
			return;
		p->rows = rows;
		p->capacity = want;
	}
	while (p->pooled < want) {
		atom_widget *row = atom_box_add(w, ATOM_HORIZONTAL);
		if (row == NULL)
			break;
		atom_box_padding_set(row, 4);
		p->rows[p->pooled++] = (struct row){ .widget = row,
			.index = ATOM_LIST_NONE };
		if (p->build != NULL)
			p->build(row, p->data);
	}
}

/* moved: only the offset changed, so a row that stays in view moves
 * without measuring its text again. */
static void place(atom_widget *w, bool moved)
{
	struct list *p = w->priv;
	struct atom_scroll *s = &p->scroll;
	struct atom_win *win = atom__win(w);
	atom_widget *outer = win->local_layout;
	win->local_layout = w;
	/* Keep a slot for a partial first row, even at exact boundaries.
	 * This keeps slot-to-index mapping stable during pixel scrolling. */
	size_t want = atom_rect_empty(s->view) ? 0 :
		(size_t)((s->view.h - 1) / p->height) + 2;
	if (want > p->count)
		want = p->count;
	resize_pool(w, want);
	int64_t offset = s->offset[1];
	size_t first = (size_t)(offset / p->height);
	int top = s->view.y - (int)(offset % p->height);
	size_t visible = (size_t)(((int64_t)s->view.h + offset % p->height +
		p->height - 1) / p->height);
	if (visible > p->count - first)
		visible = p->count - first;
	if (visible > p->pooled)
		visible = p->pooled;
	for (size_t i = 0; i < p->pooled; i++)
		p->rows[i].widget->visible = false;
	uint64_t pass = ++p->pass;
	p->offset = offset;
	for (size_t i = 0; i < visible; i++) {
		size_t index = first + i;
		struct row *row = &p->rows[index % p->pooled];
		row->widget->visible = true;
		int y = top + (int)(i * (size_t)p->height);
		if (moved && row->index == index && row->placed == pass - 1) {
			atom__translate(row->widget, 0, y - row->y);
		} else {
			if (row->index != index) {
				row->index = index;
				p->fill(row->widget, index, p->data);
			}
			atom__place(row->widget, (struct atom_rect){
				s->view.x, y, s->view.w, p->height });
		}
		row->y = y;
		row->placed = pass;
	}
	win->local_layout = outer;
}

static void scrolled(atom_widget *w)
{
	struct list *p = w->priv;
	struct atom_scroll *s = &p->scroll;
	struct atom_rect view = s->view;
	int64_t dy = p->offset - s->offset[1];
	/* Only a plain background looks the same after moving. A step as
	 * tall as the view is refused, which drops any earlier step. */
	bool shift = atom__win_shift(w, view, 0,
		ATOM_ALPHA(atom__color(w, "bg")) == 255 ? dy : view.h);
	place(w, true);
	if (!shift) {
		atom__damage(w);
		return;
	}
	atom__damage_area(w, s->track[ATOM_VERTICAL]);
	if (!w->focused)
		return;
	/* The list's own ring rounds into its corners: paint them, and
	 * where those in the last frame end up after all the steps. */
	int r = atom__px(w, 4);
	int total = atom__win(w)->shift.dy;
	for (int i = 0; i < 4; i++) {
		struct atom_rect c = { view.x,
			(i < 2 ? view.y : view.y + view.h - r) +
				(i % 2 != 0 ? total : 0), r, r };
		atom__damage_area(w, atom_rect_intersect(c, view));
	}
}

static void reveal(atom_widget *w)
{
	struct list *p = w->priv;
	if (p->selected == ATOM_LIST_NONE)
		return;
	atom__scroll_reveal(w, 0, (int64_t)p->selected * p->height,
		p->scroll.view.w, p->height);
}

static void allocate(atom_widget *w)
{
	struct list *p = w->priv;
	p->height = atom__px(w, p->logical_height);
	int64_t extent = (int64_t)p->height * (int64_t)p->count;
	atom__scroll_configure(w, &p->scroll, false, extent > w->geom.h,
		w->geom.w, extent);
	if (p->reveal) {
		p->reveal = false;
		reveal(w);
	}
	place(w, false);
}

static void draw(atom_widget *w, struct atom_surface *s)
{
	struct list *p = w->priv;
	struct atom_rect view = p->scroll.view;
	atom_draw_fill(s, w->geom, atom__color(w, "bg"));
	if (p->selected != ATOM_LIST_NONE) {
		int64_t y = (int64_t)p->selected * p->height - p->scroll.offset[1];
		if (y < view.h && y + p->height > 0) {
			struct atom_rect row = { view.x, view.y + (int)y, view.w, p->height };
			atom_draw_fill(s, atom_rect_intersect(row, view),
				atom__color(w, "selected"));
		}
	}
	atom__scroll_draw(w, s);
	if (w->focused)
		atom_draw_rrect_border(s, atom_rect_inset(w->geom, -atom__px(w, 2)),
			atom__px(w, 4), atom__px(w, 2), atom__color(w, "ring"));
}

static size_t index_at(const struct list *p, const struct atom_event *ev)
{
	if (!atom_rect_contains(p->scroll.view, ev->x, ev->y) || p->height == 0)
		return ATOM_LIST_NONE;
	size_t index = (size_t)((p->scroll.offset[1] +
		(ev->y - p->scroll.view.y)) / p->height);
	return index < p->count ? index : ATOM_LIST_NONE;
}

static void damage_row(atom_widget *w, size_t index)
{
	struct list *p = w->priv;
	struct atom_rect view = p->scroll.view;
	if (index == ATOM_LIST_NONE || p->height == 0)
		return;
	int64_t y = (int64_t)index * p->height - p->scroll.offset[1];
	if (y >= view.h || y + p->height <= 0)
		return;
	struct atom_rect row = { view.x, view.y + (int)y, view.w, p->height };
	atom__damage_area(w, atom_rect_intersect(row, view));
}

static void select_row(atom_widget *w, size_t index, bool clicked)
{
	struct list *p = w->priv;
	size_t old = p->selected;
	bool changed = old != index;
	p->selected = index;
	if (index != ATOM_LIST_NONE) {
		if (atom__win(w)->need_layout)
			p->reveal = true;
		else
			reveal(w);
	}
	if (changed && atom__win(w)->need_layout) {
		atom__damage(w);
	} else if (changed) {
		damage_row(w, old);
		damage_row(w, index);
	}
	if (changed || clicked)
		atom__emit(w, ATOM_SELECTED);
}

static bool navigate(atom_widget *w, const struct atom_event *ev)
{
	struct list *p = w->priv;
	if (ev->mods != 0)
		return false;
	size_t page = p->height > 0 ? (size_t)(p->scroll.view.h / p->height) : 0;
	if (page == 0)
		page = 1;
	size_t last = p->count == 0 ? 0 : p->count - 1;
	size_t selected = p->selected;
	size_t dest;
	switch (ev->key) {
	case ATOM_KEY_UP:
		dest = selected == ATOM_LIST_NONE ? last : selected > 0 ? selected - 1 : 0;
		break;
	case ATOM_KEY_DOWN:
		dest = selected == ATOM_LIST_NONE ? 0 : selected < last ? selected + 1 : last;
		break;
	case ATOM_KEY_PAGEUP:
		dest = selected == ATOM_LIST_NONE ? last : selected > page ? selected - page : 0;
		break;
	case ATOM_KEY_PAGEDOWN:
		dest = selected == ATOM_LIST_NONE ? 0 : last - selected > page ? selected + page : last;
		break;
	case ATOM_KEY_HOME:
		dest = 0;
		break;
	case ATOM_KEY_END:
		dest = last;
		break;
	default:
		return false;
	}
	if (p->count != 0)
		select_row(w, dest, false);
	return true;
}

static bool event(atom_widget *w, const struct atom_event *ev)
{
	struct list *p = w->priv;
	if (ev->type == ATOM_EV_PRESS)
		p->pressed_row = index_at(p, ev);
	if (atom__scroll_event(w, ev))
		return true;
	if (ev->type == ATOM_EV_RELEASE && ev->inside) {
		size_t index = index_at(p, ev);
		if (index != ATOM_LIST_NONE && index == p->pressed_row) {
			select_row(w, index, true);
			return true;
		}
	}
	return ev->type == ATOM_EV_KEY && navigate(w, ev);
}

static void destroy(atom_widget *w)
{
	struct list *p = w->priv;
	free(p->rows);
}

const struct atom_class atom__list_class = {
	.name = "list",
	.measure = measure,
	.allocate = allocate,
	.translate = atom__scroll_translate,
	.draw = draw,
	.event = event,
	.sticky_key = atom__scroll_sticky_key,
	.sticky_release = atom__scroll_sticky_release,
	.destroy = destroy,
	.child_clip = atom__scroll_clip,
	.input_self = true,
	.focusable = true,
	.container = true,
};

atom_widget *atom_list_add(atom_widget *parent, int row_height,
	atom_cb build, atom_list_fill_cb fill, void *data)
{
	if (row_height <= 0 || row_height > 4096 || fill == NULL)
		return NULL;
	atom_widget *w = atom__new(&atom__list_class, parent, sizeof(struct list));
	if (w != NULL) {
		struct list *p = w->priv;
		p->logical_height = row_height;
		p->selected = p->pressed_row = ATOM_LIST_NONE;
		p->build = build;
		p->fill = fill;
		p->data = data;
		p->scroll.policy[1] = ATOM_SCROLL_AUTO;
		p->scroll.scrolled = scrolled;
	}
	return w;
}

int atom_list_count_set(atom_widget *w, size_t count)
{
	if (w == NULL || w->cls != &atom__list_class || w->dead || count > INT_MAX)
		return -1;
	struct list *p = w->priv;
	p->count = count;
	p->pressed_row = ATOM_LIST_NONE;
	for (size_t i = 0; i < p->pooled; i++)
		p->rows[i].index = ATOM_LIST_NONE;
	atom__relayout(w);
	if (p->selected != ATOM_LIST_NONE && p->selected >= count)
		select_row(w, ATOM_LIST_NONE, false);
	return 0;
}

size_t atom_list_selected_get(const atom_widget *w)
{
	if (w == NULL || w->cls != &atom__list_class)
		return ATOM_LIST_NONE;
	return ((const struct list *)w->priv)->selected;
}

void atom_list_selected_set(atom_widget *w, size_t index)
{
	if (w == NULL || w->cls != &atom__list_class || w->dead)
		return;
	const struct list *p = w->priv;
	if (index == ATOM_LIST_NONE || index < p->count)
		select_row(w, index, false);
}
