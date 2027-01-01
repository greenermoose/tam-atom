/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "atom/bars.h"
#include "win.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct guide {
	tam_guide_t spec;
	atom_widget *body, *find, *scroll, *rows, *article, *read;
	bool reading;
};

static void add_row(void *data, const char *key, const char *text)
{
	struct guide *g = data;
	atom_widget *row = atom_box_add(g->rows, ATOM_HORIZONTAL);
	atom_box_padding_set(row, 0);
	atom_widget *keys = atom_label_add(row, key);
	atom_min_size(keys, 154, 0);
	atom_style(keys, "heading");
	atom_widget *label = atom_label_add(row, text);
	atom_expand(label, 1, 0);
	atom_label_wrap_set(label, true);
}

static void refresh(atom_widget *entry, void *data)
{
	struct guide *g = data;
	const char *query = atom_entry_text_get(entry);
	if (g->rows) atom_del(g->rows);
	g->rows = atom_box_add(g->scroll, ATOM_VERTICAL);
	atom_box_padding_set(g->rows, 0);
	if (g->spec.intro && tam_guide_matches(g->spec.intro, query))
		atom_label_wrap_set(atom_label_add(g->rows, g->spec.intro), true);
	atom_style(atom_label_add(g->rows, "Shortcuts"), "heading");
	if (!tam_guide_rows(&g->spec, query, add_row, g))
		atom_label_add(g->rows, "No matching shortcuts");
}

static void close_guide(atom_widget *w, void *data)
{
	(void)w;
	struct guide *g = data;
	atom_dialog_close(g->body, false);
}

static void read_page(atom_widget *w, void *data)
{
	(void)w;
	struct guide *g = data;
	if (g->spec.self_contained) return;
	g->reading = !g->reading;
	if (g->reading && !g->article->first) {
		char *page = tam_guide_article(g->spec.program);
		atom_label_wrap_set(atom_label_add(g->article, page ? page :
			"This article is unavailable. Choose Back to see shortcuts."), true);
		free(page);
	}
	atom_visible_set(g->article, g->reading);
	atom_visible_set(g->find, !g->reading);
	atom_visible_set(g->scroll, !g->reading);
	atom_button_text_set(g->read, g->reading ? "Back" : "User Guide");
	atom_focus(g->reading ? g->article : g->scroll);
}

static bool key(void *data, uint32_t code, unsigned mods)
{
	struct guide *g = data;
	bool field = atom_focused(g->find);
	if ((mods == ATOM_MOD_CTRL && (code == ATOM_KEY_G || code == ATOM_KEY_Q)) ||
	    (!mods && !field && (code == ATOM_KEY_G || code == ATOM_KEY_Q))) {
		close_guide(NULL, g);
	} else if (!mods && code == ATOM_KEY_ESC && g->reading) {
		read_page(NULL, g);
	} else if (!mods && code == ATOM_KEY_ESC && field) {
		atom_entry_text_set(g->find, "");
		refresh(g->find, g);
		atom_focus(g->scroll);
	} else if (!g->reading && ((!mods && !field && code == ATOM_KEY_SLASH) ||
	           (mods == ATOM_MOD_CTRL && code == ATOM_KEY_F))) {
		atom_focus(g->find);
	} else if (!mods && code == ATOM_KEY_ENTER &&
	           (field || atom_focused(g->scroll))) {
		read_page(NULL, g);
	} else return false;
	return true;
}

void atom_guide_refresh(atom_widget *owner)
{
	struct atom_win *win = atom__win(owner);
	if (!win || !win->modal) return;
	struct atom__dialog *d = win->modal->priv;
	if (d->filter == key) {
		struct guide *g = d->data;
		refresh(g->find, g);
	}
}

int atom_guide_open(atom_widget *owner, const tam_guide_t *spec)
{
	if (!owner || !spec || !spec->program || !spec->context) return -1;
	struct atom_win *win = atom__win(owner);
	if (!win) return -1;
	atom_widget *under = win->modal;
	if (under && ((struct atom__dialog *)under->priv)->filter == key) {
		atom__dialog_finish(owner->root, false, true);
		return 0;
	}
	struct guide *g = calloc(1, sizeof(*g));
	if (!g) return -1;
	g->spec = *spec;
	win->modal = NULL;
	g->body = atom__dialog_add(owner);
	win->modal = under;
	if (!g->body) { free(g); return -1; }
	atom_widget *header = atom_panel_header_add(g->body, close_guide, g);
	char title[256], name[128];
	snprintf(title, sizeof(title), "Guide · %s", spec->context);
	snprintf(name, sizeof(name), "%s v%s", spec->program, spec->version ? spec->version : "");
	atom_widget *label = atom_label_add(header, title);
	atom_expand(label, 1, 0);
	atom_style(label, "heading");
	atom_label_add(header, name);
	g->find = atom_entry_add(g->body);
	atom_entry_placeholder_set(g->find, "Find a shortcut or action  (Ctrl+F)");
	g->scroll = atom_scroller_add(g->body);
	g->article = atom_scroller_add(g->body);
	if (!header || !g->find || !g->scroll || !g->article) goto fail;
	atom_scroller_keyboard_set(g->scroll, true);
	atom_scroller_keyboard_set(g->article, true);
	atom_expand(g->scroll, 1, 1);
	atom_expand(g->article, 1, 1);
	/* A small panel gets a shorter list, which scrolls. */
	struct atom_rect area = atom_geometry(owner->root);
	int high = area.h > 0 && area.h * 11 / 20 < 350 ? area.h * 11 / 20 : 350;
	if (high < 96) high = 96;
	atom_min_size(g->scroll, 0, high);
	atom_min_size(g->article, 0, high);
	atom_visible_set(g->article, false);
	atom_widget *buttons = atom_box_add(g->body, ATOM_HORIZONTAL);
	g->read = atom_button_add(buttons, "User Guide");
	atom_visible_set(g->read, !spec->self_contained);
	atom_widget *close = atom_button_add(buttons, "Close");
	if (atom_on(g->read, ATOM_CLICKED, read_page, g) ||
	    atom_on(close, ATOM_CLICKED, close_guide, g) ||
	    atom_on(g->find, ATOM_CHANGED, refresh, g)) goto fail;
	refresh(g->find, g);
	atom__dialog_open(g->body, &(struct atom__dialog){
		.owner = owner, .under = under, .width = 760, .filter = key,
		.data = g, .drop = free }, g->scroll);
	return 0;
fail:
	atom_del(g->body->parent);
	free(g);
	return -1;
}

void atom_guide_bind(atom_widget *owner, void (*show)(void *), void *data)
{
	atom_wl_guide_enable(&atom__win(owner)->wl, show, data);
}
