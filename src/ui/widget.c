/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The widget tree: creation, deletion, size hints, signals, theme
 * lookups, damage, painting, hit testing and focus order. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "win.h"

atom_widget *atom__new(const struct atom_class *cls, atom_widget *parent,
	size_t priv_size)
{
	if (parent == NULL ? cls != &atom__win_class :
	    parent->dead || !parent->cls->container ||
	    (parent->cls->input_self && atom__win(parent)->local_layout != parent) ||
	    (parent->cls->internal_children && !cls->internal_slot) ||
	    (parent->cls->child_class != NULL && parent->cls->child_class != cls) ||
	    (parent->cls->single_child && parent->first != NULL))
		return NULL;
	atom_widget *w = calloc(1, sizeof(*w));
	if (w == NULL)
		return NULL;
	if (priv_size > 0 && (w->priv = calloc(1, priv_size)) == NULL) {
		free(w);
		return NULL;
	}
	w->cls = cls;
	w->focusable = cls->focusable;
	w->visible = true;
	w->align_x = ATOM_FILL;
	w->align_y = ATOM_FILL;
	if (parent != NULL) {
		w->parent = parent;
		w->root = parent->root;
		w->prev = parent->last;
		if (parent->last != NULL)
			parent->last->next = w;
		else
			parent->first = w;
		parent->last = w;
		atom__relayout(parent);
	} else {
		w->root = w;
	}
	return w;
}

/* Signals. */

int atom_on(atom_widget *w, enum atom_signal sig, atom_cb cb, void *data)
{
	if (w == NULL || cb == NULL || (unsigned)sig >= ATOM_SIGNALS)
		return -1;
	struct atom_handler *h = malloc(sizeof(*h));
	if (h == NULL)
		return -1;
	h->sig = sig;
	h->cb = cb;
	h->data = data;
	/* Keep them in the order they were added. */
	h->next = NULL;
	struct atom_handler **p = &w->handlers;
	while (*p != NULL)
		p = &(*p)->next;
	*p = h;
	return 0;
}

static bool has_handler(const atom_widget *w, enum atom_signal sig)
{
	for (const struct atom_handler *h = w->handlers; h != NULL; h = h->next)
		if (h->sig == sig)
			return true;
	return false;
}

void atom__emit(atom_widget *w, enum atom_signal sig)
{
	if (w == NULL)
		return;
	for (struct atom_handler *h = w->handlers; h != NULL; h = h->next) {
		if (h->sig != sig)
			continue;
		h->cb(w, h->data);
		/* A callback may delete w: stop, except for DESTROY, which
		 * runs while w is still whole. */
		if (w->dead && sig != ATOM_DESTROY)
			return;
	}
}

void atom_emit(atom_widget *w, enum atom_signal sig)
{
	if (w == NULL || w->dead)
		return;
	if (sig == ATOM_CLOSE && w == w->root && !has_handler(w, ATOM_CLOSE)) {
		atom_del(w);
		return;
	}
	atom__emit(w, sig);
}

/* Deletion: unhook now, free later (after the event being handled), so
 * a callback can delete the widget that called it. */

static void mark_dead(atom_widget *w)
{
	for (atom_widget *c = w->first; c != NULL; c = c->next)
		mark_dead(c);
	atom__emit(w, ATOM_DESTROY);
	w->dead = true;
}

void atom_del(atom_widget *w)
{
	if (w == NULL || w->dead || w->cls->internal_slot)
		return;
	atom_widget *root = w->root;
	mark_dead(w);
	atom__layer_popup_unref(w);
	if (root != w)
		atom__win_unref(root, w);
	else if (w->cls == &atom__win_class) {
		atom__popup_close(w);
		atom__app_remove_win(w);
	}
	if (w->parent != NULL) {
		atom_widget *p = w->parent;
		if (w->prev != NULL)
			w->prev->next = w->next;
		else
			p->first = w->next;
		if (w->next != NULL)
			w->next->prev = w->prev;
		else
			p->last = w->prev;
		w->parent = w->prev = w->next = NULL;
		atom__relayout(p);
	}
	atom__trash(w);
}

/* Free a whole detached subtree. */
void atom__free_tree(atom_widget *w)
{
	atom_widget *c = w->first;
	while (c != NULL) {
		atom_widget *next = c->next;
		atom__free_tree(c);
		c = next;
	}
	if (w->cls->destroy != NULL)
		w->cls->destroy(w);
	struct atom_handler *h = w->handlers;
	while (h != NULL) {
		struct atom_handler *next = h->next;
		free(h);
		h = next;
	}
	free(w->tooltip);
	free(w->priv);
	free(w);
}

/* Hints. */

void atom_expand(atom_widget *w, int x, int y)
{
	if (w == NULL)
		return;
	w->expand_x = x < 0 ? 0 : x;
	w->expand_y = y < 0 ? 0 : y;
	if (w->parent != NULL)
		atom__relayout(w->parent);
}

void atom_align(atom_widget *w, enum atom_align x, enum atom_align y)
{
	if (w == NULL)
		return;
	w->align_x = x;
	w->align_y = y;
	atom__relayout(w);
}

void atom_min_size(atom_widget *w, int width, int height)
{
	if (w == NULL)
		return;
	w->min_w = width < 0 ? 0 : width;
	w->min_h = height < 0 ? 0 : height;
	atom__relayout(w);
}

void atom_style(atom_widget *w, const char *style)
{
	if (w == NULL)
		return;
	if (style == NULL)
		style = "";
	size_t n = strlen(style);
	if (n >= sizeof(w->style))
		n = sizeof(w->style) - 1;
	memcpy(w->style, style, n);
	w->style[n] = '\0';
	atom__relayout(w); /* a style can change fonts and padding */
}

bool atom_visible_get(const atom_widget *w)
{
	return w != NULL && !w->dead && w->visible;
}

void atom_visible_set(atom_widget *w, bool visible)
{
	if (w == NULL || w->visible == visible)
		return;
	w->visible = visible;
	if (!visible && w->root != w)
		atom__win_unref(w->root, w);
	atom__relayout(w->parent != NULL ? w->parent : w);
}

void atom_disabled_set(atom_widget *w, bool disabled)
{
	if (w == NULL || w->disabled == disabled)
		return;
	w->disabled = disabled;
	if (disabled) {
		w->pressed = false;
		if (w->root != w)
			atom__win_unref(w->root, w);
	}
	atom__damage(w);
}

bool atom_disabled_get(const atom_widget *w)
{
	for (; w != NULL; w = w->parent)
		if (w->disabled)
			return true;
	return false;
}

atom_widget *atom_parent(const atom_widget *w)
{
	return w != NULL ? w->parent : NULL;
}

atom_widget *atom_window(const atom_widget *w)
{
	return w != NULL ? w->root : NULL;
}

void atom_data_set(atom_widget *w, void *data)
{
	if (w != NULL)
		w->user = data;
}

void *atom_data_get(const atom_widget *w)
{
	return w != NULL ? w->user : NULL;
}

struct atom_rect atom_geometry(const atom_widget *w)
{
	return w != NULL ? w->geom : (struct atom_rect){ 0, 0, 0, 0 };
}

bool atom_focused(const atom_widget *w)
{
	return w != NULL && w->focused;
}

static bool can_focus(const atom_widget *w);

void atom_focus(atom_widget *w)
{
	if (w == NULL || !can_focus(w))
		return;
	atom__win_focus_set(w->root, w);
}

/* Theme and scale. */

int atom__px(const atom_widget *w, int logical)
{
	struct atom_win *win = atom__win(w);
	unsigned s = win != NULL && win->scale120 > 0 ? win->scale120 : 120;
	long v = (long)logical * (long)s;
	return (int)(v >= 0 ? (v + 60) / 120 : -((-v + 60) / 120));
}

const char *atom__state(const atom_widget *w)
{
	if (atom_disabled_get(w))
		return "disabled";
	if (w->pressed && w->hover)
		return "pressed";
	if (w->hover)
		return "hover";
	if (w->focused)
		return "focus";
	return NULL;
}

int atom__metric(const atom_widget *w, const char *prop)
{
	return atom__px(w, atom_theme_metric(atom__theme(), w->cls->name,
		w->style, atom__state(w), prop));
}

atom_color atom__color(const atom_widget *w, const char *prop)
{
	return atom_theme_color(atom__theme(), w->cls->name, w->style,
		atom__state(w), prop);
}

struct atom_font *atom__font(const atom_widget *w, enum atom_font_role role,
	int logical_px)
{
	struct atom_win *win = atom__win(w);
	if (win == NULL)
		return NULL;
	int px = atom__px(w, logical_px > 0 ? logical_px : 14);
	for (int i = 0; i < win->nfonts; i++)
		if (win->fonts[i].role == role && win->fonts[i].px == px) {
			win->fonts[i].used = ++win->font_use;
			return win->fonts[i].ok ? &win->fonts[i].font : NULL;
		}
	/* When full, the one not used for the longest makes room. Callers keep
	 * a font only while they measure or draw one row. */
	int i = 0;
	if (win->nfonts < ATOM_WIN_FONTS) {
		i = win->nfonts++;
	} else {
		for (int k = 1; k < win->nfonts; k++)
			if (win->fonts[k].used < win->fonts[i].used)
				i = k;
		if (win->fonts[i].ok)
			atom_font_close(&win->fonts[i].font);
	}
	win->fonts[i].used = ++win->font_use;
	win->fonts[i].role = role;
	win->fonts[i].px = px;
	win->fonts[i].ok = false;
	const char *path = atom_font_find(role);
	char err[160];
	if (path != NULL && atom_font_open(&win->fonts[i].font, path, (float)px,
		    err, sizeof(err)) == 0) {
		win->fonts[i].ok = true;
		/* Icons and symbols the text face lacks. */
		atom_font_add_role_fallbacks(&win->fonts[i].font, role, path);
	}
	return win->fonts[i].ok ? &win->fonts[i].font : NULL;
}

/* Damage and layout. */

void atom__damage(atom_widget *w)
{
	if (w == NULL || w->dead || atom__win(w) == NULL)
		return;
	/* A focus ring draws just outside the widget. */
	atom__damage_area(w, atom_rect_inset(w->geom, -atom__px(w, 3)));
}

void atom__damage_area(atom_widget *w, struct atom_rect area)
{
	if (w == NULL || w->dead)
		return;
	struct atom_win *win = atom__win(w);
	if (win == NULL || w->root->dead)
		return;
	for (atom_widget *p = w->parent; p != NULL; p = p->parent)
		if (p->cls->child_clip != NULL)
			area = atom_rect_intersect(area, p->cls->child_clip(p));
	if (atom_rect_empty(area))
		return;
	atom_damage_add(&win->damage, area);
	if (!win->scheduled) {
		win->scheduled = true;
		atom_loop_defer(atom_main_loop(), atom__win_update, w->root);
	}
}

void atom__relayout(atom_widget *w)
{
	if (w == NULL || w->dead)
		return;
	struct atom_win *win = atom__win(w);
	if (win == NULL || w->root->dead)
		return;
	for (const atom_widget *p = w; p != NULL; p = p->parent)
		if (p == win->local_layout)
			return;
	win->need_layout = true;
	if (!win->scheduled) {
		win->scheduled = true;
		atom_loop_defer(atom_main_loop(), atom__win_update, w->root);
	}
}

void atom__measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat)
{
	*min = *nat = 0;
	if (!w->visible)
		return;
	if (w->cls->measure != NULL)
		w->cls->measure(w, o, for_size, min, nat);
	int floor = atom__px(w, o == ATOM_HORIZONTAL ? w->min_w : w->min_h);
	if (*min < floor)
		*min = floor;
	if (*nat < *min)
		*nat = *min;
}

static void place_axis(enum atom_align a, int pos, int space, int nat,
	int *out_pos, int *out_size)
{
	if (a == ATOM_FILL || nat >= space) {
		*out_pos = pos;
		*out_size = space;
		return;
	}
	*out_size = nat;
	if (a == ATOM_START)
		*out_pos = pos;
	else if (a == ATOM_END)
		*out_pos = pos + space - nat;
	else
		*out_pos = pos + (space - nat) / 2;
}

void atom__place(atom_widget *w, struct atom_rect r)
{
	if (!w->visible) {
		w->geom = (struct atom_rect){ r.x, r.y, 0, 0 };
		return;
	}
	int min, nat_w, nat_h;
	atom__measure(w, ATOM_HORIZONTAL, -1, &min, &nat_w);
	struct atom_rect g;
	place_axis(w->align_x, r.x, r.w, nat_w, &g.x, &g.w);
	atom__measure(w, ATOM_VERTICAL, g.w, &min, &nat_h);
	place_axis(w->align_y, r.y, r.h, nat_h, &g.y, &g.h);
	w->geom = g;
	if (w->cls->allocate != NULL)
		w->cls->allocate(w);
}

void atom__translate(atom_widget *w, int dx, int dy)
{
	w->geom.x += dx;
	w->geom.y += dy;
	if (w->cls->translate != NULL)
		w->cls->translate(w, dx, dy);
	for (atom_widget *c = w->first; c != NULL; c = c->next)
		atom__translate(c, dx, dy);
}

/* Painting, hit testing and focus order. */

static void paint(atom_widget *w, struct atom_surface *s, struct atom_rect area)
{
	if (!w->visible || w->dead)
		return;
	/* A focus ring reaches a little outside geom. */
	struct atom_rect reach = atom_rect_inset(w->geom, -atom__px(w, 3));
	if (atom_rect_empty(atom_rect_intersect(reach, area)))
		return;
	if (w->cls->draw != NULL)
		w->cls->draw(w, s);
	struct atom_rect old = s->clip;
	if (w->cls->child_clip != NULL)
		s->clip = atom_rect_intersect(old, w->cls->child_clip(w));
	if (!atom_rect_empty(s->clip))
		for (atom_widget *c = w->first; c != NULL; c = c->next)
			if (!c->overlay)
				paint(c, s, s->clip);
	s->clip = old;
	if (w->cls->draw_overlay != NULL)
		w->cls->draw_overlay(w, s);
}

void atom__win_paint(atom_widget *root, struct atom_surface *s,
	const struct atom_damage *d)
{
	const struct atom_rect *rects;
	int n = atom_damage_rects(d, &rects);
	for (int i = 0; i < n; i++) {
		struct atom_rect old = atom_draw_clip(s, rects[i]);
		if (s->argb)
			atom_draw_clear(s, rects[i]);
		paint(root, s, rects[i]);
		atom_widget *modal = atom__win(root)->modal;
		if (modal != NULL)
			paint(modal, s, rects[i]);
		atom__popup_paint(root, s);
		s->clip = old;
	}
}

atom_widget *atom__hit(atom_widget *w, int x, int y)
{
	if (!w->visible || w->dead || !atom_rect_contains(w->geom, x, y))
		return NULL;
	if (w->cls->input_self || (w->cls->child_clip != NULL &&
	    !atom_rect_contains(w->cls->child_clip(w), x, y)))
		return w;
	if (w == w->root && atom__win(w)->modal != NULL)
		return atom__hit(atom__win(w)->modal, x, y);
	/* Later children draw on top, so look at them first. */
	for (atom_widget *c = w->last; c != NULL; c = c->prev) {
		atom_widget *h = atom__hit(c, x, y);
		if (h != NULL)
			return h;
	}
	return w;
}

static bool can_focus(const atom_widget *w)
{
	if (!w->focusable || w->dead || atom_disabled_get(w))
		return false;
	atom_widget *modal = atom__win(w)->modal;
	if (modal != NULL) {
		const atom_widget *p = w;
		while (p != NULL && p != modal)
			p = p->parent;
		if (p == NULL)
			return false;
	}
	for (const atom_widget *p = w; p != NULL; p = p->parent)
		if (!p->visible || (p != w && p->cls->input_self))
			return false;
	return true;
}

/* Depth-first order, the order widgets were created in. */
static atom_widget *walk_next(atom_widget *w)
{
	if (w->first != NULL)
		return w->first;
	while (w != NULL) {
		if (w->next != NULL)
			return w->next;
		w = w->parent;
	}
	return NULL;
}

static atom_widget *walk_last(atom_widget *w)
{
	while (w->last != NULL)
		w = w->last;
	return w;
}

static atom_widget *walk_prev(atom_widget *w)
{
	if (w->prev != NULL)
		return walk_last(w->prev);
	return w->parent;
}

atom_widget *atom__focus_next(atom_widget *root, atom_widget *from,
	bool backward)
{
	atom_widget *start = from != NULL ? from : NULL;
	atom_widget *w = start;
	/* At most one full lap. */
	for (int lap = 0; lap < 2; ) {
		if (w == NULL)
			w = backward ? walk_last(root) : root;
		else
			w = backward ? walk_prev(w) : walk_next(w);
		if (w == NULL) {
			lap++;
			continue;
		}
		if (w == start)
			return can_focus(w) ? w : NULL;
		if (can_focus(w))
			return w;
	}
	return NULL;
}

atom_widget *atom__focus_direction(atom_widget *root, atom_widget *from,
	uint32_t code)
{
	if (from == NULL)
		return atom__focus_next(root, NULL, false);
	bool horizontal = code == ATOM_KEY_LEFT || code == ATOM_KEY_RIGHT;
	bool forward = code == ATOM_KEY_RIGHT || code == ATOM_KEY_DOWN;
	const struct atom_rect a = from->geom;
	atom_widget *best = NULL;
	int64_t best_score = INT64_MAX;
	for (atom_widget *w = walk_next(root); w != NULL; w = walk_next(w)) {
		if (w == from || !can_focus(w) || w->geom.w <= 0 || w->geom.h <= 0)
			continue;
		const struct atom_rect b = w->geom;
		/* Double the centers to preserve half-pixel distinctions. */
		int64_t dx = 2 * ((int64_t)b.x - a.x) + b.w - a.w;
		int64_t dy = 2 * ((int64_t)b.y - a.y) + b.h - a.h;
		int64_t along = horizontal ? dx : dy;
		int64_t across = horizontal ? dy : dx;
		if (!forward)
			along = -along;
		if (along <= 0)
			continue;
		if (across < 0)
			across = -across;
		int64_t score = along + 2 * across;
		if (score < best_score) {
			best_score = score;
			best = w;
		}
	}
	return best;
}
