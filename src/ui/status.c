/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The status line: see atom/bars.h. */
#include "atom/bars.h"

#include <stdlib.h>
#include <string.h>

#include "internal.h"

struct status {
	char *left, *right;
};

static const struct atom_class status_class;

static struct status *get(const atom_widget *w)
{
	return w != NULL && w->cls == &status_class && !w->dead ? w->priv : NULL;
}

static const char *text(const char *s) { return s != NULL ? s : ""; }

static struct atom_font *font(const atom_widget *w)
{
	return atom__font(w, ATOM_FONT_SANS,
		atom_theme_metric(atom__theme(), "status", w->style, NULL, "font"));
}

static void measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	(void)for_size;
	struct status *p = w->priv;
	struct atom_font *f = font(w);
	if (f == NULL)
		return;
	int px = atom__metric(w, "pad-x");
	if (axis == ATOM_VERTICAL) {
		*min = *nat = f->line_h + 2 * atom__metric(w, "pad-y");
		return;
	}
	int right = atom_text_width(f, text(p->right), strlen(text(p->right)));
	*min = right + 2 * px;
	*nat = *min + 2 * px + atom_text_width(f, text(p->left), strlen(text(p->left)));
}

static void draw(atom_widget *w, struct atom_surface *s)
{
	struct status *p = w->priv;
	struct atom_font *f = font(w);
	atom_draw_fill(s, w->geom, atom__color(w, "bg"));
	if (f == NULL)
		return;
	const char *left = text(p->left), *right = text(p->right);
	int px = atom__metric(w, "pad-x");
	int y = w->geom.y + (w->geom.h - f->line_h) / 2 + f->ascent;
	int width = atom_text_width(f, right, strlen(right));
	int edge = w->geom.x + w->geom.w - px - width;
	struct atom_rect clip = atom_draw_clip(s, atom_rect_intersect(s->clip, w->geom));
	/* Only a message is worth colour, not the place in the document. */
	atom_text_draw(s, f, edge, y, right, strlen(right),
		atom_theme_color(atom__theme(), "status", "", NULL, "fg"));
	atom_text_draw_fit(s, f, w->geom.x + px, y, left, strlen(left),
		edge - (width > 0 ? 2 * px : 0) - w->geom.x - px, atom__color(w, "fg"));
	atom_draw_clip(s, clip);
}

static void destroy(atom_widget *w)
{
	struct status *p = w->priv;
	free(p->left);
	free(p->right);
}

static const struct atom_class status_class = {
	.name = "status", .measure = measure, .draw = draw, .destroy = destroy,
};

atom_widget *atom_status_add(atom_widget *parent)
{
	return atom__new(&status_class, parent, sizeof(struct status));
}

static bool set(char **slot, const char *s)
{
	if (strcmp(text(*slot), text(s)) == 0)
		return false;
	char *copy = strdup(text(s));
	if (copy == NULL)
		return false;
	free(*slot);
	*slot = copy;
	return true;
}

void atom_status_set(atom_widget *w, const char *left, const char *right)
{
	struct status *p = get(w);
	if (p == NULL)
		return;
	bool changed = set(&p->left, left);
	changed = set(&p->right, right) || changed;
	/* Its height never depends on the text, so nothing moves. */
	if (changed)
		atom__damage(w);
}

const char *atom_status_left_get(const atom_widget *w)
{
	const struct status *p = get(w);
	return p != NULL ? text(p->left) : "";
}

const char *atom_status_right_get(const atom_widget *w)
{
	const struct status *p = get(w);
	return p != NULL ? text(p->right) : "";
}
