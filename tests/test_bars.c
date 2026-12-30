/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The status line, the find bar and the Commands menu, on an offscreen
 * window. */
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "atom/atom.h"
#include "win.h"

void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_button(atom_widget *root, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);

static void tap(atom_widget *win, uint32_t code)
{
	atom__test_key(win, code, true);
	atom__test_key(win, code, false);
}

static void click(atom_widget *win, const atom_widget *w)
{
	struct atom_rect g = atom_geometry(w);
	atom__test_pointer(win, g.x + g.w / 2, g.y + g.h / 2);
	atom__test_button(win, true);
	atom__test_button(win, false);
}

static uint64_t picture(atom_widget *win)
{
	const struct atom_surface *s = atom_win_render(win);
	uint64_t h = 1469598103934665603u;
	for (int y = 0; y < s->h; y++)
		for (int x = 0; x < s->w; x++)
			h = (h ^ s->px[(size_t)y * (size_t)s->stride + (size_t)x]) *
				1099511628211u;
	return h;
}

static void test_status(void)
{
	atom_widget *win = atom_win_offscreen(300, 60, 120);
	atom_widget *status = atom_status_add(win);
	CHECK(status != NULL);
	uint64_t empty = picture(win);
	atom_status_set(status, "README", "12%");
	CHECK(strcmp(atom_status_left_get(status), "README") == 0);
	CHECK(strcmp(atom_status_right_get(status), "12%") == 0);
	uint64_t both = picture(win);
	CHECK(both != empty);
	atom_status_set(status, "README", "12%");
	CHECK(picture(win) == both);
	atom_style(status, "alert");
	CHECK(picture(win) != both);
	/* A long left part is cut before the right part. */
	char name[400];
	memset(name, 'm', sizeof(name) - 1);
	name[sizeof(name) - 1] = '\0';
	atom_status_set(status, name, "right");
	uint64_t cut = picture(win);
	name[200] = '\0';
	atom_status_set(status, name, "right");
	CHECK(picture(win) == cut);
	atom_status_set(status, NULL, NULL);
	CHECK(atom_status_left_get(status)[0] == '\0');
	atom_status_set(NULL, "a", "b");
	CHECK(atom_status_left_get(NULL)[0] == '\0');
	atom_del(win);
}

struct finds {
	int changed, done, dismissed, back, next;
	char text[64];
	bool close;
};

static void on_changed(atom_widget *bar, const char *text, void *data)
{
	struct finds *f = data;
	(void)bar;
	f->changed++;
	snprintf(f->text, sizeof(f->text), "%s", text);
}

static void on_done(atom_widget *bar, const char *text, void *data)
{
	struct finds *f = data;
	if (text == NULL) {
		CHECK(!atom_find_bar_is_open(bar));
		f->dismissed++;
		return;
	}
	f->done++;
	if (f->close)
		atom_find_bar_close(bar);
	snprintf(f->text, sizeof(f->text), "%s", text);
}

static void on_step(atom_widget *bar, bool back, void *data)
{
	struct finds *f = data;
	(void)bar;
	*(back ? &f->back : &f->next) += 1;
}

static void test_find_bar(void)
{
	struct finds f = {0};
	struct atom_find_bar_model m = { on_changed, on_done, on_step, &f, NULL };
	atom_widget *win = atom_win_offscreen(500, 200, 120);
	atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
	atom_widget *document = atom_text_view_add(box);
	atom_expand(document, 1, 1);
	atom_widget *bar = atom_find_bar_add(box, &m);
	CHECK(bar != NULL && !atom_find_bar_is_open(bar));
	atom_focus(document);
	uint64_t closed = picture(win);
	atom_find_bar_open(bar, "Find:", "ab", true);
	CHECK(atom_find_bar_is_open(bar) && f.changed == 0);
	CHECK(!atom_focused(document));
	CHECK(picture(win) != closed);
	/* What is there is selected, so typing replaces it. */
	tap(win, ATOM_KEY_X);
	CHECK(f.changed == 1 && strcmp(f.text, "x") == 0);
	CHECK(strcmp(atom_find_bar_text_get(bar), "x") == 0);
	tap(win, ATOM_KEY_ENTER);
	CHECK(f.done == 1 && atom_find_bar_is_open(bar));
	tap(win, ATOM_KEY_DOWN);
	tap(win, ATOM_KEY_UP);
	atom__test_key(win, ATOM_KEY_LEFTSHIFT, true);
	tap(win, ATOM_KEY_ENTER);
	atom__test_key(win, ATOM_KEY_LEFTSHIFT, false);
	CHECK(f.next == 1 && f.back == 2 && f.done == 1);
	atom_find_bar_note_set(bar, "3 of 12");
	atom_win_render(win);
	click(win, bar->last); /* close */
	CHECK(f.dismissed == 1 && !atom_find_bar_is_open(bar));

	/* Again, as a question without steps, closed by its answer. */
	atom_focus(document);
	f.close = true;
	atom_find_bar_open(bar, "Line:", NULL, false);
	tap(win, ATOM_KEY_DOWN);
	CHECK(f.next == 1);
	tap(win, ATOM_KEY_7);
	tap(win, ATOM_KEY_ENTER);
	CHECK(f.done == 2 && strcmp(f.text, "7") == 0);
	CHECK(!atom_find_bar_is_open(bar) && atom_focused(document));
	atom_find_bar_open(bar, "Line:", NULL, false);
	tap(win, ATOM_KEY_ESC);
	CHECK(f.dismissed == 2 && atom_focused(document));
	tap(win, ATOM_KEY_ESC);
	CHECK(f.dismissed == 2);
	/* The field and its keys do not pile up. */
	for (int i = 0; i < 40; i++) {
		atom_find_bar_open(bar, "Find:", "", true);
		atom_find_bar_open(bar, "Find:", "", true);
		atom_find_bar_close(bar);
	}
	atom_find_bar_open(bar, "Find:", "", true);
	tap(win, ATOM_KEY_ESC);
	CHECK(f.dismissed == 3);
	atom_del(win);
}

static char ran[32];
static int runs;

static void on_command(atom_widget *owner, const char *id, void *data)
{
	(void)owner;
	runs++;
	snprintf(ran, sizeof(ran), "%s%s", id, (const char *)data);
}

static void test_commands(void)
{
	static const struct atom_command list[] = {
		{ "open", "Open File", "Ctrl+O" }, { "find", "Find", "Ctrl+F" },
		{ "find-back", "Find backward", "?" }, { "line", "Go to Line", NULL },
		{ "quit", "Quit", "q" },
	};
	atom_widget *win = atom_win_offscreen(600, 500, 120);
	atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
	atom_widget *button = atom_button_add(box, "Document");
	atom_focus(button);
	uint64_t before = picture(win);
	CHECK(atom_commands_open(button, NULL, 0, on_command, "") == -1);
	CHECK(atom_commands_open(button, list, 5, on_command, "!") == 0);
	CHECK(atom_commands_open(button, list, 5, on_command, "!") == -1);
	CHECK(atom_confirm(button, "a", "b", "c", NULL, NULL) == -1);
	CHECK(picture(win) != before && !atom_focused(button));
	tap(win, ATOM_KEY_ESC);
	CHECK(runs == 0 && atom_focused(button));
	CHECK(picture(win) == before);

	/* The first, then by arrows, then by typing. */
	atom_commands_open(button, list, 5, on_command, "!");
	tap(win, ATOM_KEY_ENTER);
	CHECK(runs == 1 && strcmp(ran, "open!") == 0);
	atom_commands_open(button, list, 5, on_command, "");
	tap(win, ATOM_KEY_DOWN);
	tap(win, ATOM_KEY_DOWN);
	tap(win, ATOM_KEY_UP);
	CHECK(runs == 1);
	tap(win, ATOM_KEY_ENTER);
	CHECK(runs == 2 && strcmp(ran, "find") == 0);
	atom_commands_open(button, list, 5, on_command, "");
	tap(win, ATOM_KEY_PAGEDOWN);
	tap(win, ATOM_KEY_ENTER);
	CHECK(runs == 3 && strcmp(ran, "quit") == 0);
	atom_commands_open(button, list, 5, on_command, "");
	static const uint32_t words[] = { ATOM_KEY_B, ATOM_KEY_A, ATOM_KEY_C,
		ATOM_KEY_SPACE, ATOM_KEY_F, ATOM_KEY_I };
	for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); i++)
		tap(win, words[i]);
	atom_win_render(win);
	tap(win, ATOM_KEY_ENTER);
	CHECK(runs == 4 && strcmp(ran, "find-back") == 0);
	/* Nothing matches: Enter does nothing. */
	atom_commands_open(button, list, 5, on_command, "");
	tap(win, ATOM_KEY_Z);
	tap(win, ATOM_KEY_ENTER);
	CHECK(runs == 4 && atom__win(win)->modal != NULL);
	tap(win, ATOM_KEY_ESC);

	/* By a click on the fourth row. */
	atom_commands_open(button, list, 5, on_command, "");
	atom_win_render(win);
	atom_widget *body = atom__win(win)->modal->first;
	atom_widget *rows = body->last->prev;
	struct atom_rect g = atom_geometry(rows);
	atom__test_pointer(win, g.x + 40, g.y + 3 * 28 + 14);
	atom__test_button(win, true);
	CHECK(runs == 4);
	atom__test_button(win, false);
	CHECK(runs == 5 && strcmp(ran, "line") == 0);

	/* Its owner or window can go while it is open. */
	atom_commands_open(button, list, 5, on_command, "");
	atom_del(button);
	CHECK(atom__win(win)->modal == NULL);
	atom_loop_iterate(atom_main_loop(), 0);
	atom_commands_open(box, list, 5, on_command, "");
	atom_del(win);
	atom_loop_iterate(atom_main_loop(), 0);
	CHECK(runs == 5);
}

int main(void)
{
	CHECK(atom_init() == 0);
	test_status();
	test_find_bar();
	test_commands();
	atom_shutdown();
	CHECK_DONE("bars");
}
