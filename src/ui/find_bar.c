/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The find bar: see atom/bars.h. It is a box with ordinary widgets in it. */
#include "atom/bars.h"

#include <stdlib.h>
#include <string.h>

#include "win.h"

struct find_bar {
	struct atom_find_bar_model model;
	atom_widget *label, *entry, *note, *back, *next;
	bool open, setting;
};

static void bar_measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat)
{
	atom__box_measure(w, o, for_size, min, nat, ATOM_HORIZONTAL,
		atom__px(w, 8), atom__px(w, 6));
}

static void bar_allocate(atom_widget *w)
{
	atom__box_allocate(w, ATOM_HORIZONTAL, atom__px(w, 8), atom__px(w, 6));
}

static void bar_draw(atom_widget *w, struct atom_surface *s)
{
	atom_draw_fill(s, w->geom,
		atom_theme_color(atom__theme(), "status", "", NULL, "bg"));
}

static const struct atom_class bar_class = {
	.name = "box", .container = true,
	.measure = bar_measure, .allocate = bar_allocate, .draw = bar_draw,
};

static struct find_bar *get(const atom_widget *w)
{
	return w != NULL && w->cls == &bar_class && !w->dead ? w->priv : NULL;
}

static void changed(atom_widget *entry, void *data)
{
	atom_widget *w = data;
	struct find_bar *p = w->priv;
	if (!p->setting && p->model.changed != NULL)
		p->model.changed(w, atom_entry_text_get(entry), p->model.data);
}

static void entered(atom_widget *entry, void *data)
{
	atom_widget *w = data;
	struct find_bar *p = w->priv;
	if (p->model.done == NULL)
		return;
	/* The answer may change the field, so give out a copy. */
	char *text = strdup(atom_entry_text_get(entry));
	if (text != NULL)
		p->model.done(w, text, p->model.data);
	free(text);
}

static void dismissed(atom_widget *from, void *data)
{
	(void)from;
	atom_widget *w = data;
	struct find_bar *p = w->priv;
	atom_find_bar_close(w);
	if (p->model.done != NULL)
		p->model.done(w, NULL, p->model.data);
}

static void step(atom_widget *w, bool back)
{
	struct find_bar *p = w->priv;
	if (p->model.step != NULL && p->next->visible)
		p->model.step(w, back, p->model.data);
}

/* Let the program change the line. True when it takes such keys at all. */
static bool edit(atom_widget *w, uint32_t key, bool shift)
{
	struct find_bar *p = w->priv;
	if (p->model.edit == NULL)
		return false;
	char *out = malloc(ATOM_LINE_MAX);
	if (out != NULL && p->model.edit(w, key, shift, atom_entry_text_get(p->entry),
	    out, ATOM_LINE_MAX, p->model.data) && !w->dead)
		atom_entry_text_set(p->entry, out);
	free(out);
	return true;
}

static void on_tab(atom_widget *from, void *data)
{
	(void)from;
	edit(data, ATOM_KEY_TAB, false);
}

static void on_back_tab(atom_widget *from, void *data)
{
	(void)from;
	edit(data, ATOM_KEY_TAB, true);
}

/* Up and Down go through what was found, if the bar has arrows for that. In
 * an empty line they bring back an earlier one. */
static bool recalls(const struct find_bar *p)
{
	return !p->next->visible || atom_entry_text_get(p->entry)[0] == '\0';
}

static void on_up(atom_widget *from, void *data)
{
	(void)from;
	const struct find_bar *p = ((atom_widget *)data)->priv;
	if (!recalls(p) || !edit(data, ATOM_KEY_UP, false))
		step(data, true);
}

static void on_down(atom_widget *from, void *data)
{
	(void)from;
	const struct find_bar *p = ((atom_widget *)data)->priv;
	if (!recalls(p) || !edit(data, ATOM_KEY_DOWN, false))
		step(data, false);
}

static void step_back(atom_widget *from, void *data)
{
	(void)from;
	step(data, true);
}

static void step_next(atom_widget *from, void *data)
{
	(void)from;
	step(data, false);
}

atom_widget *atom_find_bar_add(atom_widget *parent,
	const struct atom_find_bar_model *model)
{
	if (model == NULL)
		return NULL;
	atom_widget *w = atom__new(&bar_class, parent, sizeof(struct find_bar));
	if (w == NULL)
		return NULL;
	struct find_bar *p = w->priv;
	p->model = *model;
	p->label = atom_label_add(w, "");
	p->entry = atom_entry_add(w);
	p->note = atom_label_add(w, "");
	p->back = atom_button_add(w, "\xe2\x86\x91"); /* up arrow */
	p->next = atom_button_add(w, "\xe2\x86\x93"); /* down arrow */
	atom_widget *close = atom_button_add(w, "\xc3\x97"); /* multiplication sign */
	if (p->label == NULL || p->entry == NULL || p->note == NULL ||
	    p->back == NULL || p->next == NULL || close == NULL ||
	    atom_on(p->entry, ATOM_CHANGED, changed, w) != 0 ||
	    atom_on(p->entry, ATOM_ACTIVATED, entered, w) != 0 ||
	    atom_on(p->back, ATOM_CLICKED, step_back, w) != 0 ||
	    atom_on(p->next, ATOM_CLICKED, step_next, w) != 0 ||
	    atom_on(close, ATOM_CLICKED, dismissed, w) != 0) {
		atom_del(w);
		return NULL;
	}
	atom_style(p->entry, "search");
	atom_style(p->note, "small");
	atom_style(p->back, "flat");
	atom_style(p->next, "flat");
	atom_style(close, "flat");
	atom_tooltip_set(p->back, "Previous");
	atom_tooltip_set(p->next, "Next");
	atom_tooltip_set(close, "Close");
	atom_align(p->label, ATOM_FILL, ATOM_CENTER);
	atom_align(p->note, ATOM_FILL, ATOM_CENTER);
	atom_expand(p->entry, 1, 0);
	atom_visible_set(w, false);
	return w;
}

void atom_find_bar_open(atom_widget *w, const char *label, const char *text,
	bool steps)
{
	struct find_bar *p = get(w);
	if (p == NULL)
		return;
	atom_label_text_set(p->label, label != NULL ? label : "");
	atom_label_text_set(p->note, "");
	p->setting = true;
	atom_entry_text_set(p->entry, text);
	p->setting = false;
	steps = steps && p->model.step != NULL;
	atom_visible_set(p->back, steps);
	atom_visible_set(p->next, steps);
	atom_visible_set(w, true);
	if (!p->open) {
		/* Hiding a widget drops its keys, so they are bound each time. */
		atom_scope_key(w, 0, ATOM_KEY_ESC, dismissed, w);
		atom_scope_key(w, 0, ATOM_KEY_UP, on_up, w);
		atom_scope_key(w, 0, ATOM_KEY_DOWN, on_down, w);
		if (p->model.edit != NULL) {
			atom_scope_key(w, 0, ATOM_KEY_TAB, on_tab, w);
			atom_scope_key(w, ATOM_MOD_SHIFT, ATOM_KEY_TAB, on_back_tab, w);
		}
		atom_scope_key(w, ATOM_MOD_SHIFT, ATOM_KEY_ENTER, step_back, w);
	}
	p->open = true;
	atom_focus(p->entry);
	atom__entry_select_all(p->entry);
}

void atom_find_bar_close(atom_widget *w)
{
	struct find_bar *p = get(w);
	if (p == NULL || !p->open)
		return;
	p->open = false;
	bool held = false;
	for (atom_widget *f = atom__win(w)->focus; f != NULL; f = f->parent)
		held = held || f == w;
	atom_visible_set(w, false);
	/* Back to the document beside the bar: the first sibling that takes the
	 * keyboard. */
	if (held)
		for (atom_widget *c = w->parent->first; c != NULL; c = c->next)
			if (c != w && c->visible && c->focusable && !atom_disabled_get(c)) {
				atom_focus(c);
				break;
			}
}

bool atom_find_bar_is_open(const atom_widget *w)
{
	const struct find_bar *p = get(w);
	return p != NULL && p->open;
}

const char *atom_find_bar_text_get(const atom_widget *w)
{
	const struct find_bar *p = get(w);
	return p != NULL ? atom_entry_text_get(p->entry) : "";
}

void atom_find_bar_note_set(atom_widget *w, const char *note)
{
	struct find_bar *p = get(w);
	if (p != NULL)
		atom_label_text_set(p->note, note != NULL ? note : "");
}
