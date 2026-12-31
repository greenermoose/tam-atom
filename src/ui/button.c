/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Buttons: a press and release inside, or Space or Enter while focused,
 * emits ATOM_CLICKED. Flat with a thin border and a small radius; a focus
 * ring outside the border when focused (arch/look.md). */
#include <stdlib.h>
#include <string.h>

#include "atom/keys.h"
#include "internal.h"

struct button {
	char *text;
	size_t len;
};

static struct atom_font *button_font(const atom_widget *w)
{
	int size = atom_theme_metric(atom__theme(), "button", w->style,
		atom__state(w), "font");
	return atom__font(w, ATOM_FONT_SANS, size);
}

/* Navigation rows measure and paint with the same line breaks. */
static int nav_text(atom_widget *w, struct atom_font *f, int width,
	struct atom_surface *s, int x, int y)
{
	struct button *b = w->priv;
	size_t pos = 0;
	int height = 0;
	do {
		size_t next = 0;
		size_t n = atom_text_break(f, b->text + pos, b->len - pos,
			width > 0 ? width : 1, &next);
		if (s)
			atom_text_draw(s, f, x, y + height + f->ascent,
				b->text + pos, n, atom__color(w, "fg"));
		height += f->line_h;
		if (!next) break;
		pos += next;
	} while (pos < b->len);
	return height;
}

static bool nav(const atom_widget *w)
{
	return !strcmp(w->style, "nav") || !strcmp(w->style, "current");
}

static void button_measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat)
{
	struct button *b = w->priv;
	struct atom_font *f = button_font(w);
	int border = atom__px(w, atom_theme_core_metric(atom__theme(), "border"));
	if (nav(w) && f && b->len) {
		if (o == ATOM_HORIZONTAL) {
			*min = *nat = atom__px(w, 40);
		} else {
			int width = for_size < 0 ? 10000 : for_size - 2 * (atom__metric(w, "pad-x") + border);
			*min = *nat = nav_text(w, f, width, NULL, 0, 0) +
				2 * (atom__metric(w, "pad-y") + border);
		}
		return;
	}
	if (o == ATOM_HORIZONTAL) {
		int tw = f != NULL ? atom_text_width(f, b->text, b->len) : 0;
		*min = *nat = tw + 2 * atom__metric(w, "pad-x") + 2 * border;
	} else {
		int th = f != NULL ? f->line_h : 0;
		*min = *nat = th + 2 * atom__metric(w, "pad-y") + 2 * border;
	}
}

static void button_draw(atom_widget *w, struct atom_surface *s)
{
	struct button *b = w->priv;
	int radius = atom__metric(w, "radius");
	int border = atom__px(w, atom_theme_core_metric(atom__theme(), "border"));
	atom_draw_rrect(s, w->geom, radius, atom__color(w, "bg"));
	atom_draw_rrect_border(s, w->geom, radius, border, atom__color(w, "border"));
	struct atom_font *f = button_font(w);
	if (f != NULL && b->len > 0) {
		int pad = atom__metric(w, "pad-x") + border;
		int avail = w->geom.w - 2 * pad;
		if (nav(w)) {
			if (!strcmp(w->style, "current"))
				atom_draw_fill(s, (struct atom_rect){ w->geom.x, w->geom.y,
					atom__px(w, 3), w->geom.h }, atom__color(w, "fg"));
			nav_text(w, f, avail, s, w->geom.x + pad,
				w->geom.y + atom__metric(w, "pad-y") + border);
		} else {
			int tw = atom_text_width(f, b->text, b->len);
			int x = w->geom.x + pad + (tw < avail ? (avail - tw) / 2 : 0);
			int y = w->geom.y + (w->geom.h - f->line_h) / 2 + f->ascent;
			atom_text_draw_fit(s, f, x, y, b->text, b->len, avail,
				atom__color(w, "fg"));
		}
	}
	if (w->focused && atom__focus_visible(w) && !atom_disabled_get(w)) {
		/* The ring's colour comes from the focus state even while the
		 * pointer hovers. */
		int ring = atom__px(w, atom_theme_core_metric(atom__theme(), "focus"));
		atom_color c = atom_theme_color(atom__theme(), "button", w->style,
			"focus", "ring");
		atom_draw_rrect_border(s, atom_rect_inset(w->geom, -ring),
			radius + ring, ring, c);
	}
}

static bool button_event(atom_widget *w, const struct atom_event *ev)
{
	switch (ev->type) {
	case ATOM_EV_RELEASE:
		if (ev->inside)
			atom__emit(w, ATOM_CLICKED);
		return true;
	case ATOM_EV_PRESS:
		return true;
	case ATOM_EV_KEY:
		if (!ev->repeat && ev->mods == 0 && (ev->key == ATOM_KEY_SPACE ||
		    ev->key == ATOM_KEY_ENTER || ev->key == ATOM_KEY_KPENTER)) {
			atom__emit(w, ATOM_CLICKED);
			return true;
		}
		return false;
	default:
		return false;
	}
}

static void button_destroy(atom_widget *w)
{
	free(((struct button *)w->priv)->text);
}

const struct atom_class atom__button_class = {
	.name = "button",
	.measure = button_measure,
	.draw = button_draw,
	.event = button_event,
	.destroy = button_destroy,
	.focusable = true,
};

atom_widget *atom_button_add(atom_widget *parent, const char *text)
{
	atom_widget *w = atom__new(&atom__button_class, parent,
		sizeof(struct button));
	if (w == NULL)
		return NULL;
	atom_button_text_set(w, text);
	return w;
}

void atom_button_text_set(atom_widget *w, const char *text)
{
	if (w == NULL || w->cls != &atom__button_class)
		return;
	struct button *b = w->priv;
	char *copy = strdup(text != NULL ? text : "");
	if (copy == NULL)
		return;
	free(b->text);
	b->text = copy;
	b->len = strlen(copy);
	atom__relayout(w);
}
