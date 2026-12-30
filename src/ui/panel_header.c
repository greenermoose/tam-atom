/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The headers of panels and of program windows, with one standard 28x28
 * rounded-X close button on the right of both. */
#include "atom/keys.h"
#include "atom/proto.h"
#include "internal.h"

#include <string.h>

static atom_color with_alpha(atom_color c, uint8_t alpha)
{
	return (c & 0x00ffffffu) | ((uint32_t)alpha << 24);
}

static void panel_close_measure(atom_widget *w, enum atom_orient o,
	int for_size, int *min, int *nat)
{
	(void)o;
	(void)for_size;
	int px = atom__px(w, 28);
	*min = *nat = px;
}

static void panel_close_draw(atom_widget *w, struct atom_surface *s)
{
	atom_color fg = atom_widget_color(w, "fg");
	int rad = atom__px(w, 6);
	if (w->pressed && w->hover)
		atom_draw_rrect(s, w->geom, rad, with_alpha(fg, 40));
	else if (w->hover)
		atom_draw_rrect(s, w->geom, rad, with_alpha(fg, 26));

	float cx = (float)w->geom.x + (float)w->geom.w * 0.5f;
	float cy = (float)w->geom.y + (float)w->geom.h * 0.5f;
	float sc = (float)atom__px(w, 100) / 100.0f;
	if (sc < 1.0f)
		sc = 1.0f;

	bool bright = w->hover || w->pressed ||
		(w->focused && atom__focus_visible(w));
	atom_color ic = bright ? fg : with_alpha(fg, 210);

	float r = 5.2f * sc;
	float stroke = 2.0f * sc;
	float d1[4] = { cx - r, cy - r, cx + r, cy + r };
	float d2[4] = { cx + r, cy - r, cx - r, cy + r };
	atom_draw_polyline(s, d1, 2, stroke, ic);
	atom_draw_polyline(s, d2, 2, stroke, ic);

	float cap = stroke * 0.48f;
	atom_draw_disc(s, cx - r, cy - r, cap, ic);
	atom_draw_disc(s, cx + r, cy + r, cap, ic);
	atom_draw_disc(s, cx + r, cy - r, cap, ic);
	atom_draw_disc(s, cx - r, cy + r, cap, ic);

	if (w->focused && atom__focus_visible(w) && !atom_disabled_get(w)) {
		int ring = atom__px(w, atom_theme_core_metric(atom__theme(), "focus"));
		atom_color rc = atom_theme_color(atom__theme(), "button", w->style,
			"focus", "ring");
		atom_draw_rrect_border(s, w->geom, rad, ring, rc);
	}
}

static bool panel_close_event(atom_widget *w, const struct atom_event *ev)
{
	switch (ev->type) {
	case ATOM_EV_PRESS:
		if (ev->button == ATOM_BTN_LEFT && ev->mods == 0) {
			atom__emit(w, ATOM_CLICKED);
			return true;
		}
		return false;
	case ATOM_EV_KEY:
		if (!ev->repeat && ev->mods == 0 && (ev->key == ATOM_KEY_SPACE ||
		    ev->key == ATOM_KEY_ENTER || ev->key == ATOM_KEY_KPENTER)) {
			atom__emit(w, ATOM_CLICKED);
			return true;
		}
		return false;
	case ATOM_EV_FOCUS_IN:
	case ATOM_EV_FOCUS_OUT:
		atom__damage(w);
		return false;
	default:
		return false;
	}
}

static uint32_t panel_close_cursor(const atom_widget *w)
{
	(void)w;
	return ATOM_CURSOR_SHAPE_POINTER;
}

static const struct atom_class panel_close_class = {
	.name = "button",
	.measure = panel_close_measure,
	.draw = panel_close_draw,
	.event = panel_close_event,
	.cursor = panel_close_cursor,
	.focusable = true,
	.hover_themed = true,
};

/* The same X, which the keyboard passes by: a program's keys are its own. */
static const struct atom_class win_close_class = {
	.name = "button",
	.measure = panel_close_measure,
	.draw = panel_close_draw,
	.event = panel_close_event,
	.cursor = panel_close_cursor,
	.hover_themed = true,
};

static atom_widget *close_add(const struct atom_class *cls, atom_widget *row,
	atom_cb on_close, void *data)
{
	atom_widget *close_btn = atom__new(cls, row, 0);
	if (close_btn == NULL)
		return NULL;
	atom_align(close_btn, ATOM_END, ATOM_CENTER);
	if (atom_tooltip_set(close_btn, "Close") != 0 ||
	    (on_close != NULL && atom_on(close_btn, ATOM_CLICKED, on_close, data) != 0))
		return NULL;
	return close_btn;
}

atom_widget *atom_panel_header_add(atom_widget *parent, atom_cb on_close,
	void *data)
{
	atom_widget *row = atom_box_add(parent, ATOM_HORIZONTAL);
	if (row == NULL)
		return NULL;
	atom_box_padding_set(row, 0);
	atom_box_spacing_set(row, 4);
	atom_expand(row, 1, 0);

	atom_widget *slot = atom_box_add(row, ATOM_HORIZONTAL);
	if (slot == NULL) {
		atom_del(row);
		return NULL;
	}
	atom_box_padding_set(slot, 0);
	atom_box_spacing_set(slot, 4);
	atom_expand(slot, 1, 0);
	atom_align(slot, ATOM_FILL, ATOM_CENTER);

	if (close_add(&panel_close_class, row, on_close, data) == NULL) {
		atom_del(row);
		return NULL;
	}
	return slot;
}

atom_widget *atom_panel_header_close_get(const atom_widget *slot)
{
	if (slot == NULL || slot->parent == NULL || slot->next == NULL ||
	    slot->next->cls != &panel_close_class)
		return NULL;
	return slot->next;
}

static void win_close_clicked(atom_widget *button, void *data)
{
	(void)data;
	atom_emit(button->root, ATOM_CLOSE);
}

atom_widget *atom_win_header_add(atom_widget *win, const char *name,
	const char *version)
{
	atom_widget *row = atom_box_add(win, ATOM_HORIZONTAL);
	if (row == NULL)
		return NULL;
	atom_style(row, "header");
	atom_box_spacing_set(row, 4);
	atom_expand(row, 1, 0);
	atom_widget *label = atom_label_add(row, name);
	atom_widget *number = atom_label_add(row, version);
	atom_widget *subject = atom_label_add(row, "");
	if (label == NULL || number == NULL || subject == NULL ||
	    close_add(&win_close_class, row, win_close_clicked, NULL) == NULL) {
		atom_del(row);
		return NULL;
	}
	atom_style(label, "program");
	atom_style(number, "muted");
	atom_style(subject, "subject");
	atom_expand(subject, 1, 0);
	atom_align(label, ATOM_START, ATOM_CENTER);
	atom_align(number, ATOM_START, ATOM_CENTER);
	atom_align(subject, ATOM_FILL, ATOM_CENTER);
	return row;
}

static atom_widget *win_header_subject(const atom_widget *header)
{
	atom_widget *close_btn = atom_win_header_close_get(header);
	return close_btn != NULL ? close_btn->prev : NULL;
}

void atom_win_header_subject_set(atom_widget *header, const char *text)
{
	atom_widget *subject = win_header_subject(header);
	if (subject == NULL)
		return;
	const char *now = atom_label_text_get(subject);
	if (text == NULL)
		text = "";
	if (now == NULL || strcmp(now, text) != 0)
		atom_label_text_set(subject, text);
}

const char *atom_win_header_subject_get(const atom_widget *header)
{
	atom_widget *subject = win_header_subject(header);
	return subject != NULL ? atom_label_text_get(subject) : "";
}

atom_widget *atom_win_header_close_get(const atom_widget *header)
{
	if (header == NULL || header->last == NULL ||
	    header->last->cls != &win_close_class)
		return NULL;
	return header->last;
}
