/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The Commands menu: see atom/bars.h. */
#include "atom/bars.h"

#include <stdlib.h>
#include <string.h>

#include "win.h"

#define COMMANDS_MAX 1000
#define ROWS 12
#define ROW_HEIGHT 28

struct commands {
	struct atom_command *items; /* one block with the strings after them */
	size_t count;
	size_t *shown;
	size_t nshown;
	const char *picked;
	bool choosing; /* the selection moves by key, not by a click */
	atom_widget *entry, *list, *none;
	atom_command_cb chosen;
	struct atom_command_line line; /* run is NULL without one */
	char *typed;
	void *data;
};

static void drop(void *data)
{
	struct commands *c = data;
	free(c->items);
	free(c->shown);
	free(c->typed);
	free(c);
}

static int lower(int ch) { return ch >= 'A' && ch <= 'Z' ? ch + 32 : ch; }

/* Whether each word of the filter is somewhere in the label. */
static bool matches(const char *label, const char *filter)
{
	for (;;) {
		filter += strspn(filter, " ");
		size_t n = strcspn(filter, " ");
		if (n == 0)
			return true;
		bool found = false;
		for (const char *s = label; *s != '\0' && !found; s++) {
			size_t i = 0;
			while (i < n && lower((unsigned char)s[i]) == lower((unsigned char)filter[i]))
				i++;
			found = i == n;
		}
		if (!found)
			return false;
		filter += n;
	}
}

static void choose(struct commands *c, size_t row)
{
	c->choosing = true;
	atom_list_selected_set(c->list, row);
	c->choosing = false;
}

static void narrow(atom_widget *entry, void *data)
{
	struct commands *c = data;
	const char *filter = atom_entry_text_get(entry);
	c->nshown = 0;
	for (size_t i = 0; i < c->count; i++)
		if (matches(c->items[i].label, filter))
			c->shown[c->nshown++] = i;
	atom_list_count_set(c->list, c->nshown);
	choose(c, c->nshown > 0 ? 0 : ATOM_LIST_NONE);
	const char *text = filter + strspn(filter, " ");
	bool line = c->line.run != NULL && *text != '\0';
	atom_label_text_set(c->none, line && (c->nshown == 0 || (c->line.takes != NULL &&
		c->line.takes(text, c->data))) ? "Enter runs what you typed" :
		c->nshown > 0 ? "" : "No command has that name");
}

static void build_row(atom_widget *row, void *data)
{
	(void)data;
	atom_widget *label = atom_label_add(row, "");
	atom_widget *keys = atom_label_add(row, "");
	atom_expand(label, 1, 0);
	atom_style(keys, "small");
	atom_align(keys, ATOM_FILL, ATOM_CENTER);
}

static void fill_row(atom_widget *row, size_t index, void *data)
{
	const struct commands *c = data;
	if (index >= c->nshown || row->first == NULL)
		return;
	const struct atom_command *item = &c->items[c->shown[index]];
	atom_label_text_set(row->first, item->label);
	atom_label_text_set(row->last, item->keys);
}

static void run(atom_widget *from, struct commands *c)
{
	size_t row = atom_list_selected_get(c->list);
	const char *text = atom_entry_text_get(c->entry);
	text += strspn(text, " ");
	if (from == c->entry && c->line.run != NULL && *text != '\0' &&
	    (c->nshown == 0 || (c->line.takes != NULL && c->line.takes(text, c->data)))) {
		c->typed = strdup(text);
		if (c->typed != NULL)
			atom__dialog_finish(atom_window(from), true, true);
		return;
	}
	if (row >= c->nshown)
		return;
	c->picked = c->items[c->shown[row]].id;
	atom__dialog_finish(atom_window(from), true, true);
}

static void entered(atom_widget *entry, void *data)
{
	run(entry, data);
}

static void clicked(atom_widget *list, void *data)
{
	struct commands *c = data;
	if (!c->choosing)
		run(list, c);
}

static void move(struct commands *c, bool back, size_t by)
{
	size_t row = atom_list_selected_get(c->list);
	if (c->nshown == 0)
		return;
	if (row >= c->nshown)
		row = 0;
	else if (back)
		row = row > by ? row - by : 0;
	else
		row = c->nshown - 1 - row > by ? row + by : c->nshown - 1;
	choose(c, row);
}

static void move_up(atom_widget *w, void *data)
{
	(void)w;
	move(data, true, 1);
}

static void move_down(atom_widget *w, void *data)
{
	(void)w;
	move(data, false, 1);
}

static void edit(struct commands *c, bool shift)
{
	char *out = malloc(ATOM_LINE_MAX);
	if (out != NULL && c->line.edit(c->entry, ATOM_KEY_TAB, shift,
	    atom_entry_text_get(c->entry), out, ATOM_LINE_MAX, c->data))
		atom_entry_text_set(c->entry, out);
	free(out);
}

static void on_tab(atom_widget *w, void *data)
{
	(void)w;
	edit(data, false);
}

static void on_back_tab(atom_widget *w, void *data)
{
	(void)w;
	edit(data, true);
}

static void page_up(atom_widget *w, void *data)
{
	(void)w;
	move(data, true, ROWS - 1);
}

static void page_down(atom_widget *w, void *data)
{
	(void)w;
	move(data, false, ROWS - 1);
}

static void finished(atom_widget *owner, bool accepted, void *data)
{
	const struct commands *c = data;
	if (accepted && c->typed != NULL)
		c->line.run(owner, c->typed, c->data);
	else if (accepted && c->picked != NULL && c->chosen != NULL)
		c->chosen(owner, c->picked, c->data);
}

static const char *keep(char **to, const char *s)
{
	size_t n = strlen(s) + 1;
	const char *kept = memcpy(*to, s, n);
	*to += n;
	return kept;
}

static struct commands *copy(const struct atom_command *from, size_t count)
{
	struct commands *c = calloc(1, sizeof(*c));
	if (c == NULL)
		return NULL;
	size_t size = count * sizeof(*from);
	for (size_t i = 0; i < count; i++)
		size += strlen(from[i].id) + strlen(from[i].label) +
			(from[i].keys != NULL ? strlen(from[i].keys) : 0) + 3;
	c->items = malloc(size);
	c->shown = malloc(count * sizeof(*c->shown));
	if (c->items == NULL || c->shown == NULL) {
		drop(c);
		return NULL;
	}
	char *to = (char *)(c->items + count);
	for (size_t i = 0; i < count; i++) {
		c->items[i].id = keep(&to, from[i].id);
		c->items[i].label = keep(&to, from[i].label);
		c->items[i].keys = keep(&to, from[i].keys != NULL ? from[i].keys : "");
	}
	c->count = count;
	return c;
}

int atom_commands_open(atom_widget *owner, const struct atom_command *commands,
	size_t count, atom_command_cb chosen, void *data)
{
	return atom_commands_open_for(owner, "Commands", commands, count, chosen, data);
}

int atom_commands_open_for(atom_widget *owner, const char *title,
	const struct atom_command *commands, size_t count, atom_command_cb chosen,
	void *data)
{
	return atom_commands_open_line(owner, title, commands, count, NULL, chosen,
		data);
}

int atom_commands_open_line(atom_widget *owner, const char *title,
	const struct atom_command *commands, size_t count,
	const struct atom_command_line *line, atom_command_cb chosen, void *data)
{
	if (commands == NULL || count == 0 || count > COMMANDS_MAX)
		return -1;
	atom_widget *body = atom__dialog_add(owner);
	if (body == NULL)
		return -1;
	struct commands *c = copy(commands, count);
	if (c == NULL) {
		atom_del(body->parent);
		return -1;
	}
	c->chosen = chosen;
	if (line != NULL)
		c->line = *line;
	c->data = data;
	atom_widget *heading = atom_label_add(body, title);
	c->entry = atom_entry_add(body);
	c->list = atom_list_add(body, ROW_HEIGHT, build_row, fill_row, c);
	c->none = atom_label_add(body, "");
	if (heading == NULL || c->entry == NULL || c->list == NULL || c->none == NULL ||
	    atom_on(c->entry, ATOM_CHANGED, narrow, c) != 0 ||
	    atom_on(c->entry, ATOM_ACTIVATED, entered, c) != 0 ||
	    atom_on(c->list, ATOM_SELECTED, clicked, c) != 0 ||
	    atom_scope_key(body, 0, ATOM_KEY_UP, move_up, c) != 0 ||
	    atom_scope_key(body, 0, ATOM_KEY_DOWN, move_down, c) != 0 ||
	    atom_scope_key(body, 0, ATOM_KEY_PAGEUP, page_up, c) != 0 ||
	    atom_scope_key(body, 0, ATOM_KEY_PAGEDOWN, page_down, c) != 0 ||
	    (c->line.edit != NULL &&
	     (atom_scope_key(body, 0, ATOM_KEY_TAB, on_tab, c) != 0 ||
	      atom_scope_key(body, ATOM_MOD_SHIFT, ATOM_KEY_TAB, on_back_tab, c) != 0))) {
		atom_del(body->parent);
		drop(c);
		return -1;
	}
	atom_style(heading, "heading");
	atom_style(c->entry, "search");
	atom_style(c->none, "small");
	atom_entry_placeholder_set(c->entry, c->line.run != NULL ?
		"Type to narrow the list, or a whole command" : "Type to narrow the list");
	c->list->focusable = false; /* the field keeps the keyboard */
	/* The height stays the same while the list gets shorter. */
	atom_min_size(c->list, 0, ROW_HEIGHT * (int)(count < ROWS ? count : ROWS));
	atom_expand(c->list, 1, 1);
	atom__dialog_open(body, &(struct atom__dialog){ .owner = owner, .width = 460,
		.finish = finished, .drop = drop, .data = c }, c->entry);
	narrow(c->entry, c);
	return 0;
}
