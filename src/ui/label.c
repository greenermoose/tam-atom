/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Labels: text on one line, cut with an ellipsis when there is not room,
 * or wrapped at spaces to the width it is given. */
#include <stdlib.h>
#include <string.h>

#include "internal.h"

/* Wrapped text is bounded so measuring it stays cheap. */
#define LABEL_LINES_MAX 200

struct label {
	char *text;
	size_t len;
	bool wrap;
};

static struct atom_font *label_font(const atom_widget *w)
{
	enum atom_font_role role = ATOM_FONT_SANS;
	if (strcmp(w->style, "keycap") == 0)
		role = ATOM_FONT_MONO;
	else if (strcmp(w->style, "title") == 0 || strcmp(w->style, "heading") == 0 ||
		 strcmp(w->style, "badge") == 0 || strcmp(w->style, "pill") == 0)
		role = ATOM_FONT_SANS_BOLD;
	int size = atom_theme_metric(atom__theme(), "label", w->style,
		atom__state(w), "font");
	return atom__font(w, role, size);
}

static int count_lines(struct atom_font *f, const char *s, size_t len,
	int maxw)
{
	int lines = 0;
	size_t pos = 0;
	while (pos < len && lines < LABEL_LINES_MAX) {
		size_t next;
		atom_text_break(f, s + pos, len - pos, maxw, &next);
		lines++;
		if (next == 0)
			break;
		pos += next;
	}
	return lines > 0 ? lines : 1;
}

/* The widest word, so a wrapped label never breaks inside one unless it
 * must. */
static int widest_word(struct atom_font *f, const char *s, size_t len)
{
	int best = 0;
	size_t start = 0;
	for (size_t i = 0; i <= len; i++) {
		if (i == len || s[i] == ' ' || s[i] == '\n') {
			if (i > start) {
				int ww = atom_text_width(f, s + start, i - start);
				best = ww > best ? ww : best;
			}
			start = i + 1;
		}
	}
	return best;
}

static void label_measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat)
{
	struct label *l = w->priv;
	struct atom_font *f = label_font(w);
	if (f == NULL)
		return;
	int px = atom__metric(w, "pad-x");
	int py = atom__metric(w, "pad-y");
	int edge = atom__metric(w, "edge");
	if (o == ATOM_HORIZONTAL) {
		int full = atom_text_width(f, l->text, l->len);
		if (l->wrap) {
			int ww = widest_word(f, l->text, l->len);
			/* Prefer a readable measure over one long line. */
			int cap = atom__px(w, 480);
			*min = ww;
			*nat = full < cap ? full : (cap > ww ? cap : ww);
		} else {
			int ell = atom_text_width(f, "\xe2\x80\xa6", 3);
			*nat = full;
			*min = full < ell ? full : ell;
		}
		*min += 2 * px;
		*nat += 2 * px;
		return;
	}
	int lines = 1;
	if (l->wrap && l->len > 0) {
		int width = for_size;
		if (width < 0) {
			int mn, nt;
			label_measure(w, ATOM_HORIZONTAL, -1, &mn, &nt);
			width = nt;
		}
		lines = count_lines(f, l->text, l->len, width > 2 * px ? width - 2 * px : 0);
	}
	*min = *nat = lines * f->line_h + 2 * py + edge;
}

static void label_draw(atom_widget *w, struct atom_surface *s)
{
	struct label *l = w->priv;
	struct atom_font *f = label_font(w);
	struct atom_rect face = w->geom;
	int edge = atom__metric(w, "edge");
	if (edge > face.h)
		edge = face.h;
	int radius = strcmp(w->style, "pill") == 0 ? face.h / 2 :
		atom__metric(w, "radius");
	if (edge > 0) {
		atom_draw_rrect(s, face, radius, atom__color(w, "edge-color"));
		face.h -= edge;
	}
	atom_draw_rrect(s, face, radius, atom__color(w, "bg"));
	atom_draw_rrect_border(s, face, radius, atom__metric(w, "border-width"),
		atom__color(w, "border"));
	if (f == NULL || l->len == 0)
		return;

	int px = atom__metric(w, "pad-x");
	int py = atom__metric(w, "pad-y");
	struct atom_rect inner = { face.x + px, face.y + py,
		face.w - 2 * px, face.h - 2 * py };
	if (atom_rect_empty(inner))
		return;
	/* Narrow the clip, never widen it: the scroller viewport and the
	 * damage rectangle still apply to the text (B2). */
	struct atom_rect clip = atom_draw_clip(s, atom_rect_intersect(s->clip, inner));
	atom_color c = atom__color(w, "fg");
	int lines = l->wrap ? count_lines(f, l->text, l->len, inner.w) : 1;
	/* Top-align overflowing text: centering would push the first rows
	 * above the clip where no scroll offset can reach them. */
	int y = inner.y + f->ascent;
	if (lines * f->line_h < inner.h)
		y += (inner.h - lines * f->line_h) / 2;
	size_t pos = 0;
	for (int i = 0; i < lines && pos < l->len; i++) {
		size_t next = 0;
		size_t n = l->wrap ? atom_text_break(f, l->text + pos, l->len - pos,
			inner.w, &next) : l->len;
		atom_text_draw_fit(s, f, inner.x, y, l->text + pos, n, inner.w, c);
		y += f->line_h;
		if (next == 0)
			break;
		pos += next;
	}
	s->clip = clip;
}

static void label_destroy(atom_widget *w)
{
	struct label *l = w->priv;
	free(l->text);
}

const struct atom_class atom__label_class = {
	.name = "label",
	.measure = label_measure,
	.draw = label_draw,
	.destroy = label_destroy,
};

atom_widget *atom_label_add(atom_widget *parent, const char *text)
{
	atom_widget *w = atom__new(&atom__label_class, parent,
		sizeof(struct label));
	if (w == NULL)
		return NULL;
	w->align_x = ATOM_START;
	w->align_y = ATOM_CENTER;
	atom_label_text_set(w, text);
	return w;
}

void atom_label_text_set(atom_widget *w, const char *text)
{
	if (w == NULL || w->cls != &atom__label_class)
		return;
	struct label *l = w->priv;
	char *copy = strdup(text != NULL ? text : "");
	if (copy == NULL)
		return;
	free(l->text);
	l->text = copy;
	l->len = strlen(copy);
	atom__relayout(w);
}

const char *atom_label_text_get(const atom_widget *w)
{
	if (w == NULL || w->cls != &atom__label_class)
		return NULL;
	return ((const struct label *)w->priv)->text;
}

void atom_label_wrap_set(atom_widget *w, bool wrap)
{
	if (w == NULL || w->cls != &atom__label_class)
		return;
	((struct label *)w->priv)->wrap = wrap;
	atom__relayout(w);
}
