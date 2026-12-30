/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The list with columns on an offscreen window: what reaches the app from
 * the pointer and the keys, scrolling, fixed rows, and columns that go when
 * there is no room. */
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "atom/atom.h"
#include "scroll.h"
#include "win.h"

void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_pointer_leave(atom_widget *root);
void atom__test_button(atom_widget *root, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);
void atom__test_axis(atom_widget *root, uint32_t axis, double value, int32_t v120);

struct app {
	size_t count, hover, pressed;
	int hovers, presses, agains, title, keys;
	size_t drawn_first, drawn_last; /* since they were reset */
	bool take_keys;
	enum atom_rows_ink ink;
	bool marked;
	char text[64];
};

static size_t app_count(void *data) { return ((struct app *)data)->count; }

static void app_row(void *data, size_t index, struct atom_rows_row *out)
{
	struct app *a = data;
	if (index < a->drawn_first)
		a->drawn_first = index;
	if (a->drawn_last == ATOM_ROWS_NONE || index > a->drawn_last)
		a->drawn_last = index;
	snprintf(a->text, sizeof(a->text), "row %zu", index);
	out->cells[0] = a->text;
	out->cells[1] = "12 KiB";
	out->cells[2] = "2026-12-30";
	out->ink = a->ink;
	out->marked = a->marked;
}

static void app_hover(void *data, size_t index)
{
	struct app *a = data;
	a->hover = index;
	a->hovers++;
}

static void app_press(void *data, size_t index, bool again)
{
	struct app *a = data;
	a->pressed = index;
	a->presses++;
	a->agains += again;
}

static void app_title(void *data, int column) { ((struct app *)data)->title = column; }

static bool app_key(void *data, const tam_key_event_t *key)
{
	struct app *a = data;
	(void)key;
	a->keys++;
	return a->take_keys;
}

static const struct atom_rows_column columns[] = {
	{ "Name", "mmmmmmmmmm", 1, 0, false, 1 },
	{ "Size", "1000 KiB", 0, 1, true, 0 },
	{ "Updated", "2026-12-30", 0, 2, true, 0 },
};

static struct app app;
static atom_widget *win, *rows;

static uint64_t picture(void)
{
	app.drawn_first = app.drawn_last = ATOM_ROWS_NONE;
	const struct atom_surface *s = atom_win_render(win);
	uint64_t h = 1469598103934665603u;
	for (int y = 0; y < s->h; y++)
		for (int x = 0; x < s->w; x++)
			h = (h ^ s->px[(size_t)y * (size_t)s->stride + (size_t)x]) *
				1099511628211u;
	return h;
}

/* The same frame drawn from nothing: what is damaged must be enough. */
static bool whole(void)
{
	uint64_t now = picture();
	atom__damage(win);
	return picture() == now;
}

static void open_rows(int w, int h, unsigned scale, size_t count, bool titles)
{
	app = (struct app){ .count = count, .hover = ATOM_ROWS_NONE,
		.pressed = ATOM_ROWS_NONE, .title = -1 };
	win = atom_win_offscreen(w, h, scale);
	atom_style(win, "flush");
	const struct atom_rows_model model = { app_count, app_row, app_hover,
		app_press, app_title, app_key, &app };
	rows = atom_rows_add(win, &model);
	CHECK(rows != NULL);
	if (titles)
		atom_rows_columns_set(rows, columns, 3);
	atom_focus(rows);
	picture();
}

/* Logical height of a row, from how the pointer finds the second one. */
static int row_height(int from)
{
	int y = from;
	while (atom_rows_at(rows, 20, y) == 0)
		y++;
	return y - from;
}

static void press(int x, int y)
{
	atom__test_pointer(win, x, y);
	atom__test_button(win, true);
	atom__test_button(win, false);
}

static void test_pointer(unsigned scale)
{
	open_rows(500, 300, scale, 1000, true);
	int top = 0;
	while (atom_rows_at(rows, 20, top) == ATOM_ROWS_NONE && top < 300)
		top++;
	CHECK(top > 10 && top < 60); /* the titles */
	int height = row_height(top);
	CHECK(abs(height - top) <= 1);
	/* Each row is reported once, and nothing over the titles. */
	atom__test_pointer(win, 20, 3);
	CHECK(app.hovers == 0);
	atom__test_pointer(win, 20, top + 2);
	atom__test_pointer(win, 60, top + 4);
	CHECK(app.hover == 0 && app.hovers == 1);
	atom__test_pointer(win, 60, top + 3 * height + 4);
	CHECK(app.hover == 3 && app.hovers == 2);
	CHECK(app.presses == 0);
	press(60, top + 5 * height + 4);
	CHECK(app.pressed == 5 && app.presses == 1 && app.agains == 0);
	press(60, top + 5 * height + 4);
	CHECK(app.presses == 2 && app.agains == 1);
	/* A third press starts anew, and so does one somewhere else. */
	press(60, top + 5 * height + 4);
	CHECK(app.presses == 3 && app.agains == 1);
	press(60, top + 7 * height + 4);
	CHECK(app.presses == 4 && app.agains == 1);
	/* The titles. */
	press(20, 4);
	CHECK(app.title == 0 && app.presses == 4);
	press(480, 4);
	CHECK(app.title == 2);
	/* The wheel brings other rows under a pointer that stays. */
	atom__test_pointer(win, 60, top + 4);
	CHECK(app.hover == 0);
	int hovers = app.hovers;
	atom__test_axis(win, 0, 48, 120);
	picture();
	CHECK(app.hover > 0 && app.hovers == hovers + 1);
	CHECK(app.hover == atom_rows_at(rows, 60, top + 4));
	CHECK(whole());
	atom_del(win);
}

static void test_keys(void)
{
	open_rows(400, 300, 120, 5, true);
	app.take_keys = true;
	atom__test_key(win, ATOM_KEY_DOWN, true);
	atom__test_key(win, ATOM_KEY_DOWN, false);
	atom__test_key(win, ATOM_KEY_TAB, true);
	atom__test_key(win, ATOM_KEY_TAB, false);
	CHECK(app.keys == 2);
	CHECK(atom_focused(rows));
	atom_del(win);
}

static void test_scrolling(unsigned scale)
{
	open_rows(400, 300, scale, 1000, true);
	int page = atom_rows_page_get(rows);
	CHECK(page > 5 && page < 30);
	CHECK(app.drawn_first == 0 && app.drawn_last <= (size_t)page + 1);
	atom_rows_current_set(rows, 500, true);
	picture();
	CHECK(app.drawn_last == 500);
	/* A row in view stays where it is. */
	atom_rows_current_set(rows, 495, true);
	picture();
	CHECK(app.drawn_last == 500 || app.drawn_last == ATOM_ROWS_NONE ||
		app.drawn_last == 495);
	CHECK(whole());
	CHECK(app.drawn_last == 500);
	/* Without reveal, the current row may be elsewhere. */
	atom_rows_current_set(rows, 2, false);
	atom__damage(win);
	picture();
	CHECK(app.drawn_last == 500);
	atom_rows_current_set(rows, 2, true);
	atom__damage(win);
	picture();
	CHECK(app.drawn_first == 2);
	/* Fewer rows than were scrolled past. */
	atom_rows_current_set(rows, 999, true);
	picture();
	app.count = 3;
	atom_rows_refresh(rows);
	picture();
	CHECK(app.drawn_first == 0 && app.drawn_last == 2);
	CHECK(whole());
	app.count = 0;
	atom_rows_refresh(rows);
	picture();
	CHECK(app.drawn_last == ATOM_ROWS_NONE);
	CHECK(atom_rows_at(rows, 20, 100) == ATOM_ROWS_NONE);
	press(20, 100);
	CHECK(app.pressed == ATOM_ROWS_NONE && app.presses == 1);
	atom_del(win);
}

static void test_fixed(void)
{
	open_rows(300, 200, 120, 200, false);
	int height = row_height(0);
	atom_rows_fixed_set(rows, 1);
	picture();
	atom_rows_current_set(rows, 100, true);
	atom__damage(win);
	picture();
	CHECK(app.drawn_first == 0 && app.drawn_last == 100);
	CHECK(atom_rows_at(rows, 20, 3) == 0);
	CHECK(atom_rows_at(rows, 20, height + 3) > 80);
	/* The first row is always in view, and brings the top with it. */
	atom_rows_current_set(rows, 0, true);
	picture();
	CHECK(atom_rows_at(rows, 20, height + 3) == 1);
	CHECK(whole());
	/* More fixed rows than there are, or than fit. */
	atom_rows_fixed_set(rows, 1000);
	picture();
	CHECK(atom_rows_page_get(rows) == 1);
	app.count = 2;
	atom_rows_refresh(rows);
	CHECK(whole());
	CHECK(atom_rows_at(rows, 20, height + 3) == 1);
	atom_del(win);
}

/* A column's title is where a press reports it. */
static bool has_column(int width, int column)
{
	app.title = -1;
	for (int x = 1; x < width; x += 3) {
		press(x, 4);
		if (app.title == column)
			return true;
	}
	return false;
}

static void test_columns(void)
{
	open_rows(600, 200, 120, 10, true);
	CHECK(has_column(600, 0) && has_column(600, 1) && has_column(600, 2));
	atom_del(win);
	open_rows(230, 200, 120, 10, true);
	CHECK(has_column(230, 0) && has_column(230, 1) && !has_column(230, 2));
	atom_del(win);
	open_rows(120, 200, 120, 10, true);
	CHECK(has_column(120, 0) && !has_column(120, 1) && !has_column(120, 2));
	atom_del(win);
	open_rows(12, 9, 180, 10, true);
	CHECK(whole());
	atom_del(win);
}

static void test_looks(void)
{
	open_rows(400, 200, 120, 4, true);
	uint64_t plain = picture();
	atom_rows_current_set(rows, 1, false);
	uint64_t current = picture();
	CHECK(current != plain);
	atom_rows_active_set(rows, true);
	uint64_t active = picture();
	CHECK(active != current);
	app.marked = true;
	atom_rows_refresh(rows);
	uint64_t marked = picture();
	CHECK(marked != active);
	for (int ink = 1; ink <= ATOM_ROWS_ALERT; ink++) {
		app.ink = (enum atom_rows_ink)ink;
		atom_rows_refresh(rows);
		CHECK(picture() != marked);
	}
	app.ink = ATOM_ROWS_NORMAL;
	atom_rows_refresh(rows);
	atom_rows_note_set(rows, "Nothing else", false);
	uint64_t note = picture();
	CHECK(note != marked);
	atom_rows_note_set(rows, "Nothing else", true);
	CHECK(picture() != note);
	atom_rows_note_set(rows, NULL, false);
	CHECK(picture() == marked);
	/* The arrow moves with the sorted column. */
	struct atom_rows_column other[3];
	memcpy(other, columns, sizeof(other));
	other[0].sorted = -1;
	atom_rows_columns_set(rows, other, 3);
	CHECK(picture() != marked);
	atom_rows_columns_set(rows, columns, 3);
	CHECK(picture() == marked);
	CHECK(whole());
	atom_del(win);
}

static void test_bad(void)
{
	const struct atom_rows_model none = { 0 };
	win = atom_win_offscreen(100, 100, 120);
	CHECK(atom_rows_add(win, NULL) == NULL);
	CHECK(atom_rows_add(win, &none) == NULL);
	atom_rows_refresh(win);
	atom_rows_current_set(NULL, 1, true);
	atom_rows_columns_set(win, NULL, 2);
	CHECK(atom_rows_page_get(NULL) == 1);
	CHECK(atom_rows_at(win, 1, 1) == ATOM_ROWS_NONE);
	atom_del(win);
}

static void test_sticky_rows(void)
{
	open_rows(400, 300, 120, 1000, true);
	struct atom_scroll *s = rows->priv;
	struct atom_rect t = s->track[ATOM_VERTICAL];
	/* Hover thumb at top of vertical track without clicking. */
	atom__test_pointer(win, t.x + t.w / 2, t.y + 4);
	CHECK(atom__win(win)->sticky_scroll == rows);
	atom__test_pointer(win, t.x + t.w / 2, t.y + 120);
	picture();
	CHECK(app.drawn_first > 50);
	/* Sticky scrollbar drag and keys do not fire app key callback. */
	app.keys = 0;
	atom__test_key(win, ATOM_KEY_HOME, true);
	atom__test_key(win, ATOM_KEY_HOME, false);
	picture();
	CHECK(app.drawn_first == 0 && app.keys == 0);
	atom__test_key(win, ATOM_KEY_PAGEDOWN, true);
	atom__test_key(win, ATOM_KEY_PAGEDOWN, false);
	picture();
	CHECK(app.drawn_first > 0 && app.keys == 0);
	/* Move horizontally back into rows: releases sticky grab and resumes hover. */
	app.hovers = 0;
	atom__test_pointer(win, t.x - 40, t.y + 40);
	CHECK(atom__win(win)->sticky_scroll == NULL && app.hovers > 0);
	/* Click thumb to lock across horizontal exit; click anywhere to unstick without press callback. */
	atom__test_pointer(win, t.x + t.w / 2, t.y + 4);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(atom__win(win)->sticky_scroll == rows && atom__win(win)->sticky_locked);
	app.presses = 0;
	atom__test_pointer(win, t.x - 40, t.y + 4);
	atom__test_pointer(win, t.x - 40, t.y + 120);
	picture();
	CHECK(app.drawn_first > 50);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(atom__win(win)->sticky_scroll == NULL && !atom__win(win)->sticky_locked &&
		app.presses == 0);
	atom_del(win);
}

int main(void)
{
	CHECK(atom_init() == 0);
	test_pointer(120);
	test_pointer(180);
	test_keys();
	test_scrolling(120);
	test_scrolling(180);
	test_sticky_rows();
	test_fixed();
	test_columns();
	test_looks();
	test_bad();
	atom_shutdown();
	CHECK_DONE("test_rows");
}
