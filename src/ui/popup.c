/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdlib.h>
#include <string.h>

#include "atom/proto.h"
#include "win.h"

enum { MENU_ROWS = 8, ROW_HEIGHT = 30, TIP_HEIGHT = 28, TIP_DELAY = 600 };

struct dropdown {
	char **labels;
	size_t count, selected;
};

static const struct atom_class dropdown_class;

static bool within(const atom_widget *w, const atom_widget *top)
{
	for (; w != NULL; w = w->parent)
		if (w == top)
			return true;
	return false;
}

static int device(int logical, unsigned scale)
{
	return (int)(((long)logical * scale + 60) / 120);
}

static struct atom_font *menu_font(atom_widget *w)
{
	return atom__font(w, ATOM_FONT_SANS,
		atom_theme_metric(atom__theme(), "button", "", NULL, "font"));
}

static atom_color color(const char *state, const char *property)
{
	return atom_theme_color(atom__theme(), "button", "", state, property);
}

static const char *selected_label(const struct dropdown *d)
{
	return d->labels[d->selected];
}

static void text_draw(atom_widget *w, struct atom_surface *surface,
	struct atom_rect rect, const char *text, atom_color fg)
{
	struct atom_font *font = menu_font(w);
	int pad = atom__px(w, 9);
	if (font != NULL && rect.w > 2 * pad)
		atom_text_draw_fit(surface, font, rect.x + pad,
			rect.y + (rect.h - font->line_h) / 2 + font->ascent,
			text, strlen(text), rect.w - 2 * pad, fg);
}

static int tip_lines(struct atom_font *font, const char *text, int width,
	struct atom_surface *surface, struct atom_rect rect, int pad)
{
	size_t len = strlen(text), pos = 0;
	int lines = 0;
	for (; pos < len; lines++) {
		int y = rect.y + pad + lines * font->line_h;
		if (surface && y + font->line_h > rect.y + rect.h)
			break;
		size_t next;
		size_t n = atom_text_break(font, text + pos, len - pos, width, &next);
		if (surface)
			atom_text_draw_fit(surface, font, rect.x + pad, y + font->ascent,
				text + pos, n, width, color(NULL, "fg"));
		pos += next;
	}
	return lines;
}

static struct atom_rect anchor_geometry(atom_widget *w)
{
	struct atom_rect rect = atom_rect_intersect(w->geom, w->root->geom);
	for (atom_widget *p = w->parent; p != NULL; p = p->parent)
		if (p->cls->child_clip != NULL)
			rect = atom_rect_intersect(rect, p->cls->child_clip(p));
	return rect;
}

static struct atom_wl_rect to_logical(struct atom_rect rect, unsigned scale)
{
	int left = (int)((long)rect.x * 120 / scale);
	int top = (int)((long)rect.y * 120 / scale);
	int right = (int)(((long)(rect.x + rect.w) * 120 + scale - 1) / scale);
	int bottom = (int)(((long)(rect.y + rect.h) * 120 + scale - 1) / scale);
	return (struct atom_wl_rect){ left, top, right - left, bottom - top };
}

static int rows(const struct atom_popup_state *p)
{
	const struct dropdown *d = p->anchor->priv;
	int room = p->height / ROW_HEIGHT;
	if (room < 1)
		room = 1;
	return d->count < (size_t)room ? (int)d->count : room;
}

static void paint_popup(struct atom_popup_state *p, struct atom_surface *s,
	struct atom_rect rect)
{
	atom_widget *w = p->anchor;
	atom_draw_fill(s, rect, color(NULL, "bg"));
	if (p->menu) {
		const struct dropdown *d = w->priv;
		int n = rows(p);
		for (int i = 0; i < n; i++) {
			size_t index = p->first + (size_t)i;
			int y = i * rect.h / n, bottom = (i + 1) * rect.h / n;
			struct atom_rect row = { rect.x, rect.y + y, rect.w, bottom - y };
			const char *state = p->row == index ? "hover" :
				d->selected == index ? "focus" : NULL;
			if (state != NULL)
				atom_draw_fill(s, row, color(state, "bg"));
			text_draw(w, s, row, d->labels[index], color(state, "fg"));
		}
	} else {
		struct atom_font *font = menu_font(w);
		int pad = atom__px(w, 9);
		if (font && p->tip_text && rect.w > 2 * pad) {
			if (!strchr(p->tip_text, '\n') && rect.h <= atom__px(w, TIP_HEIGHT))
				text_draw(w, s, rect, p->tip_text, color(NULL, "fg"));
			else
				tip_lines(font, p->tip_text, rect.w - 2 * pad, s, rect, pad);
		}
	}
	atom_draw_rrect_border(s, rect, 0, atom__px(w, 1), color(NULL, "border"));
}

static void present(void *data)
{
	atom_widget *root = data;
	struct atom_win *win = atom__win(root);
	struct atom_popup_state *p = &win->popup;
	if (p->anchor == NULL || root->dead || p->local || !p->dirty ||
	    !p->wl.configured || atom_wl_window_frame_pending(&p->wl))
		return;
	unsigned scale = p->wl.viewport != 0 ? win->scale120 :
		(unsigned)p->wl.buffer_scale * 120;
	int width = device(p->width, scale), height = device(p->height, scale);
	struct atom_buffer *b = atom_wl_window_buffer(&p->wl, width, height);
	if (b == NULL)
		return;
	struct atom_surface surface;
	atom_surface_init(&surface, b->pixels, width, height, width);
	paint_popup(p, &surface, (struct atom_rect){ 0, 0, width, height });
	b->released = present;
	b->release_data = root;
	atom_wl_window_present(&p->wl, b, p->width, p->height);
	p->dirty = false;
}

static void repaint(atom_widget *root)
{
	struct atom_popup_state *p = &atom__win(root)->popup;
	if (p->local)
		atom__damage(root);
	else {
		p->dirty = true;
		present(root);
	}
}

void atom__popup_paint(atom_widget *root, struct atom_surface *surface)
{
	struct atom_popup_state *p = &atom__win(root)->popup;
	if (p->anchor != NULL && p->local)
		paint_popup(p, surface, p->rect);
}

static void cancel_timer(struct atom_popup_state *p)
{
	if (p->timer != 0)
		atom_loop_timer_cancel(atom_main_loop(), p->timer);
	p->timer = 0;
	p->tip_target = NULL;
}

void atom__popup_close(atom_widget *root)
{
	struct atom_popup_state *p = &atom__win(root)->popup;
	cancel_timer(p);
	bool local = p->local;
	if (p->wl.dpy != NULL)
		atom_wl_window_close(&p->wl);
	free(p->tip_text);
	*p = (struct atom_popup_state){0};
	if (local)
		atom__damage(root);
}

void atom__tooltip_cancel(atom_widget *root)
{
	struct atom_popup_state *p = &atom__win(root)->popup;
	if (p->anchor != NULL && !p->menu)
		atom__popup_close(root);
	else
		cancel_timer(p);
}

static void move_row(atom_widget *root, size_t index)
{
	struct atom_popup_state *p = &atom__win(root)->popup;
	size_t n = (size_t)rows(p);
	p->row = index;
	if (index < p->first)
		p->first = index;
	else if (index - p->first >= n)
		p->first = index - n + 1;
	repaint(root);
}

static void choose_row(atom_widget *root)
{
	struct atom_popup_state *p = &atom__win(root)->popup;
	atom_widget *anchor = p->anchor;
	size_t index = p->row;
	atom__popup_close(root);
	struct dropdown *d = anchor->priv;
	if (index == d->selected)
		return;
	atom_dropdown_selected_set(anchor, index);
	atom__emit(anchor, ATOM_SELECTED);
}

bool atom__popup_key(atom_widget *root, uint32_t code, bool repeat)
{
	struct atom_popup_state *p = &atom__win(root)->popup;
	if (!p->menu)
		return false;
	const struct dropdown *d = p->anchor->priv;
	switch (code) {
	case ATOM_KEY_ESC:
	case ATOM_KEY_TAB:
		atom__popup_close(root);
		break;
	case ATOM_KEY_UP:
		if (p->row > 0)
			move_row(root, p->row - 1);
		break;
	case ATOM_KEY_DOWN:
		if (p->row + 1 < d->count)
			move_row(root, p->row + 1);
		break;
	case ATOM_KEY_HOME:
		move_row(root, 0);
		break;
	case ATOM_KEY_END:
		move_row(root, d->count - 1);
		break;
	case ATOM_KEY_ENTER:
	case ATOM_KEY_KPENTER:
	case ATOM_KEY_SPACE:
		if (!repeat)
			choose_row(root);
		break;
	}
	return true;
}

static void popup_motion(void *data, double x, double y)
{
	atom_widget *root = data;
	struct atom_popup_state *p = &atom__win(root)->popup;
	p->pointer_x = x;
	p->pointer_y = y;
	p->inside = x >= 0 && x < p->width && y >= 0 && y < p->height;
	if (p->inside) {
		size_t index = p->first + (size_t)(y * rows(p) / p->height);
		if (p->row != index) {
			p->row = index;
			repaint(root);
		}
	}
}

static void popup_leave(void *data)
{
	atom__win(data)->popup.inside = false;
}

static void popup_button(void *data, uint32_t button, bool pressed, uint32_t time)
{
	(void)time;
	atom_widget *root = data;
	struct atom_popup_state *p = &atom__win(root)->popup;
	if (button != ATOM_BTN_LEFT)
		return;
	if (pressed) {
		if (p->inside)
			popup_motion(root, p->pointer_x, p->pointer_y);
		p->pressed = p->inside;
	} else if (p->pressed && p->inside)
		choose_row(root);
	else
		p->pressed = false;
}

static void popup_axis(void *data, uint32_t axis, double value, int32_t v120)
{
	atom_widget *root = data;
	if (axis != 0)
		return;
	double direction = v120 != 0 ? v120 : value;
	if (direction != 0)
		atom__popup_key(root, direction < 0 ? ATOM_KEY_UP : ATOM_KEY_DOWN, false);
}

static void popup_key(void *data, uint32_t key, bool pressed)
{
	if (pressed)
		atom__popup_key(data, key, false);
}

static void popup_done(void *data)
{
	atom__popup_close(data);
}

static void popup_configure(void *data, int width, int height)
{
	atom_widget *root = data;
	struct atom_popup_state *p = &atom__win(root)->popup;
	if (width > 0 && height > 0) {
		p->width = width;
		p->height = height;
	}
	repaint(root);
}

static void popup_frame(void *data)
{
	atom_widget *root = data;
	atom__win(root)->popup.mapped = true;
	present(root);
}

static void popup_scale(void *data, uint32_t scale)
{
	(void)scale;
	repaint(data);
}

static const struct atom_wl_window_events menu_events = {
	.configure = popup_configure, .frame = popup_frame, .close = popup_done,
	.scale = popup_scale, .pointer_enter = popup_motion, .pointer_motion = popup_motion,
	.pointer_leave = popup_leave, .pointer_button = popup_button,
	.pointer_axis = popup_axis, .key = popup_key,
};

static const struct atom_wl_window_events tooltip_events = {
	.configure = popup_configure, .frame = popup_frame, .close = popup_done,
	.scale = popup_scale,
};

static bool open_popup(atom_widget *w, const char *tip, bool test, bool explicit_tip)
{
	bool menu = tip == NULL;
	atom_widget *root = w->root;
	struct atom_win *win = atom__win(w);
	struct atom_popup_state *p = &win->popup;
	struct atom_rect anchor = anchor_geometry(w);
	if (atom_rect_empty(anchor) || (menu && atom_disabled_get(w)) || w->dead || root->dead)
		return false;
	uint32_t serial = win->wl_open ? win->wl.dpy->input_serial : 0;
	if (menu && !test && !win->offscreen && serial == 0)
		return false;
	struct atom_wl_rect logical = to_logical(anchor, win->scale120);
	if (!menu && win->wl.layer_surface) {
		unsigned edge = win->wl.layer_anchor & 3;
		if (edge == ATOM_ANCHOR_TOP || edge == ATOM_ANCHOR_BOTTOM) {
			logical.y = 0;
			logical.h = win->lh;
		}
	}
	int width = logical.w;
	int height = TIP_HEIGHT;
	struct atom_font *font = menu_font(w);
	if (menu) {
		const struct dropdown *d = w->priv;
		height = (int)(d->count < MENU_ROWS ? d->count : MENU_ROWS) * ROW_HEIGHT;
	}
	int text_width = 0;
	if (font != NULL) {
		const struct dropdown *d = w->priv;
		for (const char *line = tip; line && *line;) {
			const char *end = strchr(line, '\n');
			int pixels = atom_text_width(font, line, end ? (size_t)(end - line) : strlen(line));
			if (pixels > text_width)
				text_width = pixels;
			line = end ? end + 1 : NULL;
		}
		for (size_t i = 0; menu && i < d->count; i++) {
			int pixels = atom_text_width(font, d->labels[i], strlen(d->labels[i]));
			if (pixels > text_width)
				text_width = pixels;
		}
	}
	int natural = 20 + (int)((long)text_width * 120 / win->scale120);
	if (!menu || natural > width)
		width = natural;
	if (width > win->lw)
		width = win->lw;
	if (!menu && font) {
		int pad = atom__px(w, 9);
		int lines = tip_lines(font, tip, device(width, win->scale120) - 2 * pad,
			NULL, (struct atom_rect){0}, 0);
		if (lines > 1)
			height = (int)(((long)(lines * font->line_h + 2 * pad) * 120 +
				win->scale120 - 1) / win->scale120);
	}
	int max_height = win->lh;
	if (win->wl.layer_surface && !menu) {
		const struct atom_wl_display *dpy = win->wl.dpy;
		for (size_t i = 0; i < dpy->noutputs; i++) {
			const struct atom_wl_output *out = &dpy->outputs[i];
			if (out->id != win->wl.output)
				continue;
			int pixels = out->transform & 1 ? out->width : out->height;
			int available = (int)((long)pixels * 120 / win->scale120) - win->lh;
			if (available > 0)
				max_height = available;
			break;
		}
	}
	if (height > max_height)
		height = max_height;
	char *copy = tip ? strdup(tip) : NULL;
	if (tip && !copy)
		return false;
	if (!menu && p->anchor == w && !p->menu &&
	    p->width == width && p->height == height &&
	    anchor.x == p->anchor_device.x && anchor.y == p->anchor_device.y &&
	    anchor.w == p->anchor_device.w && anchor.h == p->anchor_device.h) {
		free(p->tip_text);
		p->tip_text = copy;
		p->explicit_tip = explicit_tip;
		repaint(root);
		return true;
	}
	atom__popup_close(root);
	p->anchor = w;
	p->tip_text = copy;
	p->explicit_tip = explicit_tip;
	p->anchor_device = anchor;
	p->menu = menu;
	p->width = width;
	p->height = height;
	if (menu) {
		p->row = ((const struct dropdown *)w->priv)->selected;
		size_t n = (size_t)rows(p);
		if (p->row >= n)
			p->first = p->row - n + 1;
	}
	if (win->offscreen) {
		int x = logical.x;
		int y = logical.y + logical.h;
		if (x + width > win->lw)
			x = win->lw - width;
		if (y + height > win->lh)
			y = logical.y - height;
		if (y < 0)
			y = 0;
		p->local = true;
		p->rect = (struct atom_rect){ device(x, win->scale120),
			device(y, win->scale120), device(width, win->scale120),
			device(height, win->scale120) };
		repaint(root);
		return true;
	}
	if (atom_wl_popup_open_on(&p->wl, &win->wl, logical, width, height,
	    menu ? serial : 0, menu, menu ? &menu_events : &tooltip_events, root) < 0) {
		atom__popup_close(root);
		return false;
	}
	return true;
}

static bool show_tip(void *data)
{
	atom_widget *root = data;
	struct atom_win *win = atom__win(root);
	atom_widget *target = win->popup.tip_target;
	win->popup.tip_target = NULL;
	win->popup.timer = 0;
	if (!root->dead && win->grab == NULL && target != NULL && target->tooltip != NULL &&
	    within(win->hover, target))
		open_popup(target, target->tooltip, false, false);
	return false;
}

void atom__popup_hover(atom_widget *root, atom_widget *hover)
{
	struct atom_win *win = atom__win(root);
	struct atom_popup_state *p = &win->popup;
	if (p->menu || win->grab != NULL)
		return;
	if (p->explicit_tip && within(hover, p->anchor))
		return;
	atom_widget *target = hover;
	while (target != NULL && target->tooltip == NULL)
		target = target->parent;
	if (target == p->tip_target || target == p->anchor) {
		if (target != NULL)
			return;
	}
	atom__tooltip_cancel(root);
	if (target != NULL) {
		p->tip_target = target;
		p->timer = atom_loop_timer(atom_main_loop(), TIP_DELAY, show_tip, root);
		if (p->timer == 0)
			p->tip_target = NULL;
	}
}

int atom_tooltip_set(atom_widget *w, const char *text)
{
	if (w == NULL || w->dead)
		return -1;
	const char *next = (text != NULL && *text != '\0') ? text : NULL;
	if ((w->tooltip == NULL && next == NULL) ||
	    (w->tooltip != NULL && next != NULL && strcmp(w->tooltip, next) == 0))
		return 0;
	char *copy = NULL;
	if (next != NULL) {
		copy = strdup(next);
		if (copy == NULL)
			return -1;
	}
	struct atom_popup_state *p = &atom__win(w)->popup;
	bool shown = p->anchor == w && !p->menu && !p->explicit_tip;
	bool pending = p->tip_target == w;
	free(w->tooltip);
	w->tooltip = copy;
	if (shown) {
		if (copy != NULL)
			open_popup(w, copy, false, false);
		else
			atom__tooltip_cancel(w->root);
	} else if (pending && copy == NULL) {
		atom__tooltip_cancel(w->root);
	}
	return 0;
}

int atom_tooltip_show(atom_widget *w, const char *text)
{
	if (!w || w->dead || !text || !*text ||
	    !within(atom__win(w)->hover, w) || atom__win(w)->popup.menu)
		return -1;
	return open_popup(w, text, false, true) ? 0 : -1;
}

void atom__popup_unref(atom_widget *root, atom_widget *gone)
{
	struct atom_popup_state *p = &atom__win(root)->popup;
	if (within(p->anchor, gone) || within(p->tip_target, gone))
		atom__popup_close(root);
}

void atom__popup_layout(atom_widget *root)
{
	struct atom_popup_state *p = &atom__win(root)->popup;
	if (p->anchor == NULL)
		return;
	struct atom_rect current = anchor_geometry(p->anchor);
	struct atom_rect old = p->anchor_device;
	if (current.x != old.x || current.y != old.y || current.w != old.w ||
	    current.h != old.h)
		atom__popup_close(root);
}

bool atom__popup_parent_button(atom_widget *root, uint32_t button, bool pressed)
{
	struct atom_win *win = atom__win(root);
	struct atom_popup_state *p = &win->popup;
	if (!p->menu)
		return false;
	if (p->local && atom_rect_contains(p->rect, win->pointer_x, win->pointer_y)) {
		popup_motion(root, (double)(win->pointer_x - p->rect.x) * p->width / p->rect.w,
			(double)(win->pointer_y - p->rect.y) * p->height / p->rect.h);
		popup_button(root, button, pressed, 0);
	} else if (pressed) {
		atom__popup_close(root);
	}
	return true;
}

bool atom__popup_parent_axis(atom_widget *root, uint32_t axis, double value)
{
	if (!atom__win(root)->popup.menu)
		return false;
	popup_axis(root, axis, value, 0);
	return true;
}

static void dropdown_measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	(void)for_size;
	const struct dropdown *d = w->priv;
	struct atom_font *font = menu_font(w);
	int width = 0;
	if (axis == ATOM_HORIZONTAL && font != NULL)
		for (size_t i = 0; i < d->count; i++) {
			int text = atom_text_width(font, d->labels[i], strlen(d->labels[i]));
			if (text > width)
				width = text;
		}
	*min = axis == ATOM_HORIZONTAL ? atom__px(w, 46) : atom__px(w, ROW_HEIGHT);
	*nat = axis == ATOM_HORIZONTAL ? width + atom__px(w, 34) : *min;
	if (*nat < *min)
		*nat = *min;
}

static void dropdown_draw(atom_widget *w, struct atom_surface *s)
{
	const struct dropdown *d = w->priv;
	int radius = atom__metric(w, "radius");
	atom_draw_rrect(s, w->geom, radius, atom__color(w, "bg"));
	atom_draw_rrect_border(s, w->geom, radius, atom__px(w, 1),
		w->focused ? color("focus", "ring") : atom__color(w, "border"));
	struct atom_rect body = w->geom;
	body.w -= atom__px(w, 16);
	text_draw(w, s, body, selected_label(d), atom__color(w, "fg"));
	struct atom_rect arrow = { w->geom.x + w->geom.w - atom__px(w, 19),
		w->geom.y, atom__px(w, 18), w->geom.h };
	struct atom_font *font = menu_font(w);
	if (font != NULL)
		atom_text_draw_fit(s, font, arrow.x,
			arrow.y + (arrow.h - font->line_h) / 2 + font->ascent,
			"▾", strlen("▾"), arrow.w, atom__color(w, "fg"));
}

static bool dropdown_event(atom_widget *w, const struct atom_event *ev)
{
	if (ev->type == ATOM_EV_PRESS ||
	    (ev->type == ATOM_EV_KEY && !ev->repeat && ev->mods == 0 &&
	    (ev->key == ATOM_KEY_ENTER || ev->key == ATOM_KEY_KPENTER ||
	     ev->key == ATOM_KEY_SPACE || ev->key == ATOM_KEY_DOWN))) {
		atom_focus(w);
		if (open_popup(w, NULL, false, false)) {
			atom__win(w)->grab = NULL;
			w->pressed = false;
		}
		return true;
	}
	return false;
}

static void dropdown_destroy(atom_widget *w)
{
	struct dropdown *d = w->priv;
	for (size_t i = 0; i < d->count; i++)
		free(d->labels[i]);
	free(d->labels);
}

static const struct atom_class dropdown_class = {
	.name = "button", .measure = dropdown_measure, .draw = dropdown_draw,
	.event = dropdown_event, .focusable = true, .destroy = dropdown_destroy,
};

atom_widget *atom_dropdown_add(atom_widget *parent, const char *const *labels,
	size_t count)
{
	if (labels == NULL || count == 0)
		return NULL;
	atom_widget *w = atom__new(&dropdown_class, parent, sizeof(struct dropdown));
	if (w == NULL)
		return NULL;
	struct dropdown *d = w->priv;
	d->labels = calloc(count, sizeof(*d->labels));
	if (d->labels != NULL) {
		for (; d->count < count; d->count++) {
			const char *label = labels[d->count];
			d->labels[d->count] = strdup(label != NULL ? label : "");
			if (d->labels[d->count] == NULL)
				break;
		}
	}
	if (d->count != count) {
		atom_del(w);
		return NULL;
	}
	return w;
}

size_t atom_dropdown_selected_get(const atom_widget *w)
{
	return w != NULL && !w->dead && w->cls == &dropdown_class ?
		((const struct dropdown *)w->priv)->selected : SIZE_MAX;
}

void atom_dropdown_selected_set(atom_widget *w, size_t index)
{
	if (atom_dropdown_selected_get(w) == SIZE_MAX)
		return;
	struct dropdown *d = w->priv;
	if (index < d->count && index != d->selected) {
		d->selected = index;
		atom__damage(w);
	}
}

bool atom__test_dropdown_open(atom_widget *w)
{
	return w != NULL && w->cls == &dropdown_class && open_popup(w, NULL, true, false);
}
