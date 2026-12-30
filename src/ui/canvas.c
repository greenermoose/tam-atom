/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Canvases: the app draws the widget's rectangle itself, in device
 * pixels, and may take pointer and key input relative to it. Built for
 * the tam-dock tide curve; the plot widget of P06 can grow from it. */
#include "atom/proto.h"
#include "internal.h"

struct canvas {
	atom_canvas_draw_cb draw;
	void *draw_data;
	atom_canvas_input_cb input;
	void *input_data;
	uint32_t cursor; /* a cursor shape, or 0 for the default */
};

static void canvas_measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat)
{
	(void)w;
	(void)o;
	(void)for_size;
	*min = *nat = 0; /* atom_min_size gives a canvas its size */
}

static void canvas_draw(atom_widget *w, struct atom_surface *s)
{
	struct canvas *c = w->priv;
	struct atom_rect area = atom_rect_intersect(s->clip, w->geom);
	if (c->draw != NULL && !atom_rect_empty(area)) {
		struct atom_rect old = atom_draw_clip(s, area);
		c->draw(w, s, w->geom, c->draw_data);
		s->clip = old;
	}
	if (w->focused && atom__focus_visible(w) && c->input != NULL) {
		int ring = atom__px(w, atom_theme_core_metric(atom__theme(), "focus"));
		atom_draw_rrect_border(s, w->geom, atom__metric(w, "radius"), ring,
			atom_theme_color(atom__theme(), "canvas", w->style, "focus",
				"ring"));
	}
}

static bool canvas_event(atom_widget *w, const struct atom_event *ev)
{
	struct canvas *c = w->priv;
	if (c->input == NULL)
		return false;
	struct atom_canvas_input in = {
		.x = ev->x - w->geom.x, .y = ev->y - w->geom.y,
		.button = ev->button, .key = ev->key, .mods = ev->mods,
		.inside = ev->inside, .cp = ev->cp,
	};
	switch (ev->type) {
	case ATOM_EV_MOTION:
		in.type = ATOM_CANVAS_MOTION;
		break;
	case ATOM_EV_LEAVE:
		in.type = ATOM_CANVAS_LEAVE;
		in.x = in.y = 0;
		break;
	case ATOM_EV_PRESS:
		in.type = ATOM_CANVAS_PRESS;
		c->input(w, &in, c->input_data);
		return true; /* keep the grab so a drag scrubs */
	case ATOM_EV_RELEASE:
		in.type = ATOM_CANVAS_RELEASE;
		break;
	case ATOM_EV_KEY:
		in.type = ATOM_CANVAS_KEY;
		in.x = in.y = 0;
		break;
	case ATOM_EV_SCROLL:
		in.type = ATOM_CANVAS_SCROLL;
		in.axis = ev->axis;
		in.delta = ev->delta;
		in.inside = true;
		break;
	case ATOM_EV_FOCUS_IN:
	case ATOM_EV_FOCUS_OUT:
		atom__damage(w);
		return false;
	default:
		return false;
	}
	return c->input(w, &in, c->input_data);
}

static uint32_t canvas_cursor(const atom_widget *w)
{
	const struct canvas *c = w->priv;
	if (c->cursor != 0)
		return c->cursor;
	return c->input != NULL ? ATOM_CURSOR_SHAPE_COL_RESIZE :
		ATOM_CURSOR_SHAPE_DEFAULT;
}

bool atom__takes_buttons(const atom_widget *w)
{
	return w != NULL && !atom_disabled_get(w) && (w->cls->all_buttons ||
		(w->cls == &atom__canvas_class &&
		((const struct canvas *)w->priv)->input != NULL));
}

const struct atom_class atom__canvas_class = {
	.name = "canvas",
	.measure = canvas_measure,
	.draw = canvas_draw,
	.event = canvas_event,
	.cursor = canvas_cursor,
};

atom_widget *atom_canvas_add(atom_widget *parent, atom_canvas_draw_cb draw,
	void *data)
{
	atom_widget *w = atom__new(&atom__canvas_class, parent,
		sizeof(struct canvas));
	if (w == NULL)
		return NULL;
	struct canvas *c = w->priv;
	c->draw = draw;
	c->draw_data = data;
	return w;
}

void atom_canvas_input_set(atom_widget *w, atom_canvas_input_cb input,
	void *data)
{
	if (w == NULL || w->cls != &atom__canvas_class)
		return;
	struct canvas *c = w->priv;
	c->input = input;
	c->input_data = data;
	w->focusable = input != NULL;
	atom__damage(w);
}

void atom_canvas_cursor_set(atom_widget *w, enum atom_canvas_cursor cursor)
{
	static const uint32_t shapes[] = {
		[ATOM_CANVAS_CURSOR_DEFAULT] = ATOM_CURSOR_SHAPE_DEFAULT,
		[ATOM_CANVAS_CURSOR_POINTER] = ATOM_CURSOR_SHAPE_POINTER,
		[ATOM_CANVAS_CURSOR_CROSSHAIR] = ATOM_CURSOR_SHAPE_CROSSHAIR,
		[ATOM_CANVAS_CURSOR_MOVE] = ATOM_CURSOR_SHAPE_MOVE,
		[ATOM_CANVAS_CURSOR_GRAB] = ATOM_CURSOR_SHAPE_GRAB,
		[ATOM_CANVAS_CURSOR_GRABBING] = ATOM_CURSOR_SHAPE_GRABBING,
		[ATOM_CANVAS_CURSOR_COL_RESIZE] = ATOM_CURSOR_SHAPE_COL_RESIZE,
	};
	if (w == NULL || w->cls != &atom__canvas_class ||
	    (unsigned)cursor >= sizeof shapes / sizeof shapes[0])
		return;
	struct canvas *c = w->priv;
	if (c->cursor == shapes[cursor])
		return;
	c->cursor = shapes[cursor];
	atom__cursor_refresh(w);
}

void atom_canvas_redraw(atom_widget *w)
{
	if (w != NULL && w->cls == &atom__canvas_class)
		atom__damage(w);
}

int atom_widget_px(const atom_widget *w, int logical)
{
	return w != NULL ? atom__px(w, logical) : logical;
}

atom_color atom_widget_color(const atom_widget *w, const char *prop)
{
	if (w == NULL || prop == NULL)
		return 0;
	atom_color c = atom__color(w, prop);
	return c != 0 ? c : atom_theme_palette(atom__theme(), prop);
}

struct atom_font *atom_widget_font(const atom_widget *w,
	enum atom_font_role role, int logical_px)
{
	return w != NULL ? atom__font(w, role, logical_px) : NULL;
}
