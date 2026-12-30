/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A list with columns that the app drives: see atom/rows.h. */
#include "atom/rows.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tam_kbd.h>
#include <tam_time.h>

#include "atom/proto.h"
#include "scroll.h"
#include "win.h"

#define DOUBLE_CLICK_MS 400
#define NOTE_MAX 200

struct column {
	char title[32], sample[32];
	int weight, drop, sorted;
	bool right;
	int x, width; /* width 0: no room for it */
};

struct rows {
	struct atom_scroll scroll; /* first, as in the scroller */
	struct atom_rows_model model;
	struct column columns[ATOM_ROWS_COLUMNS];
	int ncolumns;
	size_t count, fixed, current;
	size_t over;          /* the row last reported, or none */
	bool active, reveal;
	bool on_title;        /* the pointer is over a title */
	int height, head;     /* of a row, and of the titles or 0 */
	int64_t pressed;      /* when, for a double click; 0 for never */
	int pressed_x, pressed_y;
	char note[NOTE_MAX];
	bool alert;
};

static struct rows *get(const atom_widget *w)
{
	return w != NULL && w->cls == &atom__rows_class && !w->dead ? w->priv : NULL;
}

static struct atom_font *font(const atom_widget *w)
{
	return atom__font(w, ATOM_FONT_SANS,
		atom_theme_metric(atom__theme(), "rows", w->style, NULL, "font"));
}

static int width_of(struct atom_font *f, const char *s)
{
	return f != NULL ? atom_text_width(f, s, strlen(s)) : 0;
}

static const char *arrow(const struct column *c)
{
	return c->sorted > 0 ? " \xe2\x96\xb2" : c->sorted < 0 ? " \xe2\x96\xbc" : "";
}

/* ---- Layout --------------------------------------------------------------- */

static size_t fixed_rows(const struct rows *p)
{
	return p->fixed < p->count ? p->fixed : p->count;
}

/* Where the titles end and the fixed rows start. */
static int fixed_top(const atom_widget *w)
{
	return w->geom.y + ((const struct rows *)w->priv)->head;
}

/* The columns that fit, from the left. Spare width goes by weight, and what
 * rounding leaves to the first. */
static void place_columns(atom_widget *w)
{
	struct rows *p = w->priv;
	struct atom_font *f = font(w);
	int pad = atom__metric(w, "pad-x"), width = p->scroll.view.w - pad;
	int least[ATOM_ROWS_COLUMNS], total = 0, weights = 0;
	for (int i = 0; i < p->ncolumns; i++) {
		struct column *c = &p->columns[i];
		int title = width_of(f, c->title) + width_of(f, " \xe2\x96\xb2");
		int sample = width_of(f, c->sample);
		least[i] = (title > sample ? title : sample) + pad;
		c->width = 1;
		total += least[i];
	}
	while (total > width) {
		int out = -1;
		for (int i = 0; i < p->ncolumns; i++)
			if (p->columns[i].width > 0 && p->columns[i].drop > 0 &&
			    (out < 0 || p->columns[i].drop > p->columns[out].drop))
				out = i;
		if (out < 0)
			break;
		p->columns[out].width = 0;
		total -= least[out];
	}
	for (int i = 0; i < p->ncolumns; i++)
		if (p->columns[i].width > 0)
			weights += p->columns[i].weight;
	int spare = width > total ? width - total : 0, given = 0, first = -1;
	for (int i = 0; i < p->ncolumns; i++) {
		struct column *c = &p->columns[i];
		if (c->width == 0)
			continue;
		first = first < 0 ? i : first;
		int more = weights > 0 ? spare * c->weight / weights : 0;
		c->width = least[i] + more;
		given += more;
	}
	if (first >= 0)
		p->columns[first].width += weights > 0 ? spare - given :
			total > width ? width - total : 0;
	int x = pad;
	for (int i = 0; i < p->ncolumns; i++) {
		p->columns[i].x = x;
		x += p->columns[i].width;
	}
}

/* The rows scroll in what the titles and the fixed rows leave. */
static void configure(atom_widget *w)
{
	struct rows *p = w->priv;
	struct atom_font *f = font(w);
	int line = f != NULL ? f->line_h : 1;
	p->height = line + 2 * atom__metric(w, "pad-y");
	p->head = 0;
	for (int i = 0; i < p->ncolumns; i++)
		if (p->columns[i].title[0] != '\0')
			p->head = p->height;
	size_t fixed = fixed_rows(p);
	int64_t above = p->head + (int64_t)fixed * p->height;
	struct atom_rect all = w->geom, rest = all;
	int taken = above < all.h ? (int)above : all.h;
	rest.y += taken;
	rest.h -= taken;
	int64_t extent = (int64_t)(p->count - fixed) * p->height;
	w->geom = rest;
	atom__scroll_configure(w, &p->scroll, false, extent > rest.h, rest.w, extent);
	w->geom = all;
	place_columns(w);
}

static void reveal(atom_widget *w)
{
	struct rows *p = w->priv;
	size_t fixed = fixed_rows(p);
	p->reveal = false;
	if (p->current >= p->count)
		return;
	/* Coming to the fixed rows means coming to the top. */
	int64_t row = p->current < fixed ? 0 : (int64_t)(p->current - fixed);
	atom__scroll_reveal(w, 0, row * p->height, p->scroll.view.w, p->height);
}

static bool ready(const atom_widget *w)
{
	return !atom__win(w)->need_layout && w->geom.w > 0;
}

static void measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	(void)for_size;
	*min = atom__px(w, 48);
	*nat = atom__px(w, axis == ATOM_HORIZONTAL ? 260 : 320);
}

static void allocate(atom_widget *w)
{
	struct rows *p = w->priv;
	configure(w);
	if (p->reveal)
		reveal(w);
}

/* ---- Drawing -------------------------------------------------------------- */

/* The place of a row; empty when it is out of view. */
static struct atom_rect row_rect(const atom_widget *w, size_t index)
{
	const struct rows *p = w->priv;
	size_t fixed = fixed_rows(p);
	struct atom_rect r = { w->geom.x, 0, p->scroll.view.w, p->height };
	if (index >= p->count)
		return (struct atom_rect){ 0 };
	if (index < fixed) {
		r.y = fixed_top(w) + (int)index * p->height;
		return atom_rect_intersect(r, w->geom);
	}
	int64_t y = (int64_t)(index - fixed) * p->height - p->scroll.offset[1];
	if (y >= p->scroll.view.h || y + p->height <= 0)
		return (struct atom_rect){ 0 };
	r.y = p->scroll.view.y + (int)y;
	return r;
}

static void damage_row(atom_widget *w, size_t index)
{
	struct atom_rect r = ready(w) ? row_rect(w, index) : (struct atom_rect){ 0 };
	if (!atom_rect_empty(r))
		atom__damage_area(w, r);
}

static void draw_cell(struct atom_surface *s, struct atom_font *f,
	struct atom_rect r, const struct column *c, int pad, const char *text,
	atom_color color)
{
	int room = c->width - pad;
	if (text == NULL || room <= 0 || f == NULL)
		return;
	int x = r.x + c->x;
	if (c->right) {
		int width = width_of(f, text);
		x += width < room ? room - width : 0;
	}
	atom_text_draw_fit(s, f, x, r.y + (r.h - f->line_h) / 2 + f->ascent, text,
		strlen(text), room, color);
}

static void draw_row(atom_widget *w, struct atom_surface *s,
	struct atom_font *f, size_t index, struct atom_rect r)
{
	static const char *const inks[] = { "fg", "muted", "accent", "strong", "alert" };
	const struct rows *p = w->priv;
	struct atom_rows_row row = { 0 };
	p->model.row(p->model.data, index, &row);
	if (index == p->current)
		atom_draw_fill(s, r, atom__color(w, p->active ? "selected" : "current"));
	if (row.marked)
		atom_draw_fill(s, (struct atom_rect){ r.x, r.y, atom__px(w, 3), r.h },
			atom__color(w, "mark"));
	atom_color color = atom__color(w, inks[row.ink <= ATOM_ROWS_ALERT ? row.ink : 0]);
	int pad = atom__metric(w, "pad-x");
	if (p->ncolumns == 0) {
		const struct column whole = { .x = pad, .width = p->scroll.view.w - pad };
		draw_cell(s, f, r, &whole, pad, row.cells[0], color);
		return;
	}
	/* The other columns say more about the row, more quietly. */
	for (int i = 0; i < p->ncolumns; i++)
		draw_cell(s, f, r, &p->columns[i], pad, row.cells[i],
			i == 0 || row.ink != ATOM_ROWS_NORMAL ? color : atom__color(w, "muted"));
}

static void draw(atom_widget *w, struct atom_surface *s)
{
	struct rows *p = w->priv;
	struct atom_font *f = font(w);
	struct atom_rect view = p->scroll.view;
	int pad = atom__metric(w, "pad-x");
	atom_draw_fill(s, w->geom, atom__color(w, "bg"));
	struct atom_rect old = atom_draw_clip(s, atom_rect_intersect(s->clip, w->geom));
	if (p->head > 0) {
		struct atom_rect head = { w->geom.x, w->geom.y, w->geom.w, p->head };
		atom_draw_fill(s, head, atom__color(w, "title-bg"));
		head.w = view.w;
		for (int i = 0; i < p->ncolumns; i++) {
			const struct column *c = &p->columns[i];
			char text[48];
			snprintf(text, sizeof(text), "%s%s", c->title, arrow(c));
			draw_cell(s, f, head, c, pad, text,
				atom__color(w, c->sorted != 0 ? "accent" : "title"));
		}
	}
	size_t fixed = fixed_rows(p);
	for (size_t i = 0; i < fixed; i++) {
		struct atom_rect r = row_rect(w, i);
		if (atom_rect_empty(r))
			break;
		draw_row(w, s, f, i, r);
	}
	/* Rows that scroll do not reach over the fixed ones. */
	struct atom_rect clip = atom_draw_clip(s, atom_rect_intersect(s->clip, view));
	size_t index = fixed + (size_t)(p->scroll.offset[1] / (p->height > 0 ? p->height : 1));
	for (; index < p->count; index++) {
		struct atom_rect r = row_rect(w, index);
		if (atom_rect_empty(r))
			break;
		if (!atom_rect_empty(atom_rect_intersect(r, s->clip)))
			draw_row(w, s, f, index, r);
	}
	if (p->note[0] != '\0' && f != NULL) {
		int64_t y = (int64_t)(p->count - fixed) * p->height;
		if (y < view.h)
			atom_text_draw_fit(s, f, view.x + pad,
				view.y + (int)y + (p->height - f->line_h) / 2 + f->ascent,
				p->note, strlen(p->note), view.w - 2 * pad,
				atom__color(w, p->alert ? "alert" : "muted"));
	}
	atom_draw_clip(s, clip);
	atom_draw_clip(s, old);
	atom__scroll_draw(w, s);
}

/* ---- Input ---------------------------------------------------------------- */

static size_t index_at(const atom_widget *w, int x, int y)
{
	const struct rows *p = w->priv;
	const struct atom_rect *view = &p->scroll.view;
	if (p->height <= 0 || x < w->geom.x || x >= w->geom.x + view->w)
		return ATOM_ROWS_NONE;
	size_t index;
	if (atom_rect_contains(*view, x, y))
		index = fixed_rows(p) +
			(size_t)((p->scroll.offset[1] + (y - view->y)) / p->height);
	else if (y >= fixed_top(w) && y < view->y)
		index = (size_t)((y - fixed_top(w)) / p->height);
	else
		return ATOM_ROWS_NONE;
	return index < p->count ? index : ATOM_ROWS_NONE;
}

static int title_at(const atom_widget *w, int x, int y)
{
	const struct rows *p = w->priv;
	if (p->head == 0 || y < w->geom.y || y >= w->geom.y + p->head)
		return -1;
	for (int i = 0; i < p->ncolumns; i++) {
		const struct column *c = &p->columns[i];
		if (c->width > 0 && x >= w->geom.x + c->x && x < w->geom.x + c->x + c->width)
			return i;
	}
	return -1;
}

static void look_under(atom_widget *w, int x, int y)
{
	struct rows *p = w->priv;
	size_t index = index_at(w, x, y);
	if (index == p->over)
		return;
	p->over = index;
	if (index != ATOM_ROWS_NONE && p->model.hover != NULL)
		p->model.hover(p->model.data, index);
}

static void scrolled(atom_widget *w)
{
	atom__damage(w);
}

static void on_press(atom_widget *w, const struct atom_event *ev)
{
	struct rows *p = w->priv;
	atom_focus(w);
	int title = title_at(w, ev->x, ev->y);
	if (title >= 0) {
		if (p->model.title != NULL)
			p->model.title(p->model.data, title);
		return;
	}
	int64_t now = tam_monotonic_ms();
	int near = atom__px(w, 6);
	bool again = p->pressed != 0 && now - p->pressed <= DOUBLE_CLICK_MS &&
		abs(ev->x - p->pressed_x) <= near && abs(ev->y - p->pressed_y) <= near;
	p->pressed = again ? 0 : now;
	p->pressed_x = ev->x;
	p->pressed_y = ev->y;
	size_t index = index_at(w, ev->x, ev->y);
	p->over = index;
	if (p->model.press != NULL)
		p->model.press(p->model.data, index, again);
}

static bool event(atom_widget *w, const struct atom_event *ev)
{
	struct rows *p = w->priv;
	if (atom__scroll_event(w, ev)) {
		/* The wheel brings another row under the pointer. */
		if (ev->type == ATOM_EV_SCROLL)
			look_under(w, atom__win(w)->pointer_x, atom__win(w)->pointer_y);
		return true;
	}
	switch (ev->type) {
	case ATOM_EV_PRESS:
		on_press(w, ev);
		return true;
	case ATOM_EV_MOTION: {
		bool title = title_at(w, ev->x, ev->y) >= 0;
		if (title != p->on_title) {
			p->on_title = title;
			atom__cursor_refresh(w);
		}
		if (p->scroll.drag == 0 && !w->pressed && ev->inside)
			look_under(w, ev->x, ev->y);
		return true;
	}
	case ATOM_EV_LEAVE:
		p->over = ATOM_ROWS_NONE;
		p->on_title = false;
		return false;
	case ATOM_EV_KEY: {
		tam_key_event_t key;
		return p->model.key != NULL &&
			tam_kbd_event(&atom__win(w)->kbd, ev->key, &key) &&
			p->model.key(p->model.data, &key);
	}
	default:
		return false;
	}
}

static uint32_t cursor(const atom_widget *w)
{
	const struct rows *p = w->priv;
	return p->on_title && p->model.title != NULL ? ATOM_CURSOR_SHAPE_POINTER :
		ATOM_CURSOR_SHAPE_DEFAULT;
}

const struct atom_class atom__rows_class = {
	.name = "rows",
	.measure = measure,
	.allocate = allocate,
	.translate = atom__scroll_translate,
	.draw = draw,
	.event = event,
	.sticky_key = atom__scroll_sticky_key,
	.sticky_release = atom__scroll_sticky_release,
	.cursor = cursor,
	.focusable = true,
	.takes_tab = true,
};

/* ---- For the app ---------------------------------------------------------- */

atom_widget *atom_rows_add(atom_widget *parent,
	const struct atom_rows_model *model)
{
	if (model == NULL || model->count == NULL || model->row == NULL)
		return NULL;
	atom_widget *w = atom__new(&atom__rows_class, parent, sizeof(struct rows));
	if (w == NULL)
		return NULL;
	struct rows *p = w->priv;
	p->model = *model;
	p->current = p->over = ATOM_ROWS_NONE;
	p->scroll.policy[1] = ATOM_SCROLL_AUTO;
	p->scroll.scrolled = scrolled;
	p->count = model->count(model->data);
	w->expand_x = w->expand_y = 1;
	return w;
}

/* Its size does not depend on what it holds, so nothing else moves. */
static void changed(atom_widget *w)
{
	if (ready(w))
		configure(w);
	atom__damage(w);
}

void atom_rows_columns_set(atom_widget *w,
	const struct atom_rows_column *columns, int count)
{
	struct rows *p = get(w);
	if (p == NULL || count < 0 || count > ATOM_ROWS_COLUMNS ||
	    (count > 0 && columns == NULL))
		return;
	struct column to[ATOM_ROWS_COLUMNS] = { 0 };
	bool same = count == p->ncolumns;
	for (int i = 0; i < count; i++) {
		const struct atom_rows_column *c = &columns[i];
		struct column *d = &to[i];
		snprintf(d->title, sizeof(d->title), "%s", c->title != NULL ? c->title : "");
		snprintf(d->sample, sizeof(d->sample), "%s", c->sample != NULL ? c->sample : "");
		d->weight = c->weight > 0 ? c->weight : 0;
		d->drop = c->drop;
		d->right = c->right;
		d->sorted = c->sorted;
		const struct column *old = &p->columns[i];
		same = same && strcmp(d->title, old->title) == 0 &&
			strcmp(d->sample, old->sample) == 0 && d->weight == old->weight &&
			d->drop == old->drop && d->right == old->right &&
			d->sorted == old->sorted;
	}
	if (same)
		return;
	memcpy(p->columns, to, sizeof(to));
	p->ncolumns = count;
	changed(w);
}

void atom_rows_refresh(atom_widget *w)
{
	struct rows *p = get(w);
	if (p == NULL)
		return;
	p->count = p->model.count(p->model.data);
	changed(w);
}

void atom_rows_current_set(atom_widget *w, size_t index, bool show)
{
	struct rows *p = get(w);
	if (p == NULL)
		return;
	if (index != p->current) {
		damage_row(w, p->current);
		p->current = index;
		damage_row(w, index);
	}
	if (!show)
		return;
	if (ready(w))
		reveal(w);
	else
		p->reveal = true;
}

void atom_rows_active_set(atom_widget *w, bool active)
{
	struct rows *p = get(w);
	if (p == NULL || p->active == active)
		return;
	p->active = active;
	damage_row(w, p->current);
}

void atom_rows_fixed_set(atom_widget *w, size_t count)
{
	struct rows *p = get(w);
	if (p == NULL || p->fixed == count)
		return;
	p->fixed = count;
	changed(w);
}

void atom_rows_note_set(atom_widget *w, const char *note, bool alert)
{
	struct rows *p = get(w);
	char text[NOTE_MAX];
	if (p == NULL)
		return;
	snprintf(text, sizeof(text), "%s", note != NULL ? note : "");
	if (strcmp(text, p->note) == 0 && alert == p->alert)
		return;
	memcpy(p->note, text, sizeof(text));
	p->alert = alert;
	atom__damage(w);
}

int atom_rows_page_get(atom_widget *w)
{
	const struct rows *p = get(w);
	int page = p != NULL && p->height > 0 ? p->scroll.view.h / p->height : 1;
	return page > 0 ? page : 1;
}

size_t atom_rows_at(const atom_widget *w, int x, int y)
{
	return get(w) != NULL ? index_at(w, atom__px(w, x), atom__px(w, y)) :
		ATOM_ROWS_NONE;
}
