/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Widgets on an offscreen window: layout, drawing, signals, pointer and
 * keyboard input (fed as the compositor would), focus order, and
 * deletion (ASan's leak check covers the frees in make sanitize). */
#include <string.h>

#include "check.h"
#include "atom/atom.h"
#include "win.h"

/* Test hooks in src/ui/win.c. */
void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_button(atom_widget *root, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);

void atom__test_repeat_info(atom_widget *root, int32_t rate, int32_t delay);
void atom__test_focus_out(atom_widget *root);

static int clicks, closes, destroys, escapes;

static void on_click(atom_widget *w, void *data)
{
	(void)w;
	clicks += data != NULL ? *(int *)data : 1;
}

static void on_destroy(atom_widget *w, void *data)
{
	(void)w;
	(void)data;
	destroys++;
}

static void on_close(atom_widget *w, void *data)
{
	(void)w;
	(void)data;
	closes++;
}

static void on_escape(atom_widget *w, void *data)
{
	(void)w;
	(void)data;
	escapes++;
}

static void self_delete(atom_widget *w, void *data)
{
	(void)data;
	atom_del(w);
}

/* Run the deferred jobs (layout, the trash). */
static void settle(void)
{
	atom_loop_iterate(atom_main_loop(), 0);
}

static void count_key(atom_widget *scope, void *data)
{
	(void)scope;
	(*(int *)data)++;
}

static void test_navigation(void)
{
	atom_widget *win = atom_win_offscreen(320, 150, 150);
	atom_widget *row = atom_box_add(win, ATOM_HORIZONTAL);
	atom_widget *inner = atom_box_add(row, ATOM_HORIZONTAL);
	atom_widget *a = atom_button_add(inner, "A");
	atom_widget *b = atom_button_add(row, "B");
	atom_widget *c = atom_button_add(row, "C");
	atom_win_render(win);
	int window_hits = 0, row_hits = 0, inner_hits = 0;
	CHECK(atom_win_key(win, 0, ATOM_KEY_ESC, count_key, &window_hits) == 0);
	CHECK(atom_scope_key(row, 0, ATOM_KEY_ESC, count_key, &row_hits) == 0);
	CHECK(atom_scope_key(inner, 0, ATOM_KEY_ESC, count_key, &inner_hits) == 0);
	atom_focus(a);
	atom__test_key(win, ATOM_KEY_ESC, true);
	CHECK(inner_hits == 1 && row_hits == 0 && window_hits == 0);
	atom_disabled_set(b, true);
	atom__test_key(win, ATOM_KEY_RIGHT, true);
	CHECK(atom_focused(c));
	atom__test_key(win, ATOM_KEY_RIGHT, true);
	CHECK(atom_focused(c));
	atom__test_key(win, ATOM_KEY_ESC, true);
	CHECK(row_hits == 1 && window_hits == 0);
	atom_visible_set(inner, false);
	atom__test_key(win, ATOM_KEY_LEFT, true);
	CHECK(atom_focused(c));
	atom_del(row);
	settle();
	atom__test_key(win, ATOM_KEY_ESC, true);
	CHECK(window_hits == 1 && row_hits == 1 && inner_hits == 1);
	atom_del(win);
	settle();
}

static void test_repeat(void)
{
	atom_widget *win = atom_win_offscreen(320, 150, 120);
	atom_widget *a = atom_button_add(win, "A");
	atom_widget *b = atom_button_add(win, "B");
	struct atom_win *state = atom__win(win);
	atom_focus(a);
	atom__test_repeat_info(win, 25, 0);
	atom__test_key(win, ATOM_KEY_TAB, true);
	CHECK(atom_focused(b) && state->repeat_timer != 0);
	settle();
	CHECK(atom_focused(a) && state->repeat_timer != 0);
	atom__test_key(win, ATOM_KEY_TAB, false);
	CHECK(state->repeat_timer == 0);
	atom__test_key(win, ATOM_KEY_TAB, true);
	atom__test_focus_out(win);
	CHECK(state->repeat_timer == 0);
	atom__test_key(win, ATOM_KEY_TAB, true);
	atom__test_repeat_info(win, 0, 0);
	CHECK(state->repeat_timer == 0);
	int hits = 0;
	atom_on(a, ATOM_CLICKED, count_key, &hits);
	atom_focus(a);
	atom__test_repeat_info(win, 25, 0);
	atom__test_key(win, ATOM_KEY_SPACE, true);
	settle();
	CHECK(hits == 1);
	atom__test_key(win, ATOM_KEY_TAB, true);
	CHECK(state->repeat_timer > 0);
	atom_del(win); /* a repeat timer is still armed */
	settle();

	win = atom_win_offscreen(320, 150, 120);
	a = atom_button_add(win, "A");
	atom_focus(a);
	CHECK(atom_scope_key(a, 0, ATOM_KEY_ESC, self_delete, NULL) == 0);
	atom__test_key(win, ATOM_KEY_ESC, true);
	settle();
	CHECK(atom__win(win)->nkeys == 0);
	atom_del(win);
	settle();
}

static struct atom_rect centre_of(atom_widget *w, double *x, double *y)
{
	struct atom_rect g = atom_geometry(w);
	*x = g.x + g.w / 2.0;
	*y = g.y + g.h / 2.0;
	return g;
}

int main(void)
{
	CHECK(atom_init() == 0);
	/* The tests use their own theme so a user's file cannot change them. */
	struct atom_theme t;
	atom_theme_defaults(&t);
	atom_theme_set(&t);
	CHECK(atom_font_find(ATOM_FONT_SANS) != NULL);

	atom_widget *win = atom_win_offscreen(400, 200, 120);
	CHECK(win != NULL);
	atom_widget *row = atom_box_add(win, ATOM_HORIZONTAL);
	atom_box_spacing_set(row, 10);
	atom_box_padding_set(row, 0);
	atom_widget *a = atom_button_add(row, "One");
	atom_widget *b = atom_button_add(row, "Two");
	atom_widget *c = atom_button_add(row, "Three");
	atom_expand(b, 1, 0);
	atom_expand(c, 3, 0);
	const struct atom_surface *s = atom_win_render(win);
	CHECK(s != NULL && s->w == 400 && s->h == 200);

	/* The window pads its content; children sit in a row with the
	 * spacing between them; spare width goes 1:3 to the expanders. */
	struct atom_rect ra = atom_geometry(a), rb = atom_geometry(b),
		rc = atom_geometry(c), rr = atom_geometry(row);
	CHECK(rr.x == 10 && rr.y == 10 && rr.w == 380);
	CHECK(ra.x == rr.x && ra.w > 0);
	CHECK(rb.x == ra.x + ra.w + 10);
	CHECK(rc.x == rb.x + rb.w + 10);
	CHECK(rc.x + rc.w == rr.x + rr.w);
	CHECK(rc.w > rb.w);
	/* The row is a button tall; the window background fills the rest. */
	CHECK(ra.h == rr.h && ra.h > 10 && ra.h < 60);
	uint32_t bg = s->px[199 * s->stride + 399] & 0xffffffu;
	CHECK(bg == 0x0f1410);
	/* A button paints its own background. */
	uint32_t inside = s->px[(ra.y + ra.h / 2) * s->stride + ra.x + 2] & 0xffffffu;
	CHECK(inside != bg);

	/* A pointer press and release inside clicks; released outside does
	 * not. */
	double x, y;
	centre_of(a, &x, &y);
	atom_on(a, ATOM_CLICKED, on_click, NULL);
	atom__test_pointer(win, x, y);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(clicks == 1);
	atom__test_button(win, true);
	atom__test_pointer(win, 399, 199);
	atom__test_button(win, false);
	CHECK(clicks == 1);

	/* Keyboard: Tab walks the buttons in order and wraps; Space and
	 * Enter press the focused one; window keys come first. */
	atom__test_key(win, ATOM_KEY_TAB, true);
	CHECK(atom_focused(a));
	atom__test_key(win, ATOM_KEY_TAB, true);
	CHECK(atom_focused(b));
	atom__test_key(win, ATOM_KEY_TAB, true);
	atom__test_key(win, ATOM_KEY_TAB, true);
	CHECK(atom_focused(a));
	atom__test_key(win, ATOM_KEY_LEFTSHIFT, true);
	atom__test_key(win, ATOM_KEY_TAB, true);
	atom__test_key(win, ATOM_KEY_LEFTSHIFT, false);
	CHECK(atom_focused(c));
	atom_focus(a);
	atom__test_key(win, ATOM_KEY_SPACE, true);
	atom__test_key(win, ATOM_KEY_ENTER, true);
	CHECK(clicks == 3);
	CHECK(atom_win_key(win, 0, ATOM_KEY_ENTER, on_escape, NULL) == 0);
	atom__test_key(win, ATOM_KEY_ENTER, true);
	CHECK(escapes == 1 && clicks == 3);
	/* Disabled widgets are skipped and ignore input. */
	atom_disabled_set(b, true);
	atom_focus(a);
	atom__test_key(win, ATOM_KEY_TAB, true);
	CHECK(atom_focused(c));
	atom_on(b, ATOM_CLICKED, on_click, NULL);
	centre_of(b, &x, &y);
	atom__test_pointer(win, x, y);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(clicks == 3);
	atom_disabled_set(b, false);

	/* Several callbacks on one signal run in order; data reaches them. */
	int ten = 10;
	atom_on(c, ATOM_CLICKED, on_click, &ten);
	atom_on(c, ATOM_CLICKED, on_click, &ten);
	atom_emit(c, ATOM_CLICKED);
	CHECK(clicks == 23);

	/* A wrapped label grows taller as it gets narrower. */
	atom_widget *win2 = atom_win_offscreen(120, 400, 120);
	atom_widget *col = atom_box_add(win2, ATOM_VERTICAL);
	atom_widget *para = atom_label_add(col,
		"A long line of words that has to wrap in a narrow window.");
	atom_label_wrap_set(para, true);
	atom_win_render(win2);
	struct atom_rect rp = atom_geometry(para);
	CHECK(rp.w <= 100 && rp.h >= 3 * 14);
	/* An unwrapped label is cut, not overflowing. */
	atom_label_wrap_set(para, false);
	atom_win_render(win2);
	rp = atom_geometry(para);
	CHECK(rp.w <= 100 && rp.h < 30);
	CHECK(strcmp(atom_label_text_get(para),
		"A long line of words that has to wrap in a narrow window.") == 0);

	/* Scale: everything doubles at 2x. */
	atom_widget *win3 = atom_win_offscreen(200, 100, 240);
	atom_widget *b3 = atom_button_add(win3, "One");
	const struct atom_surface *s3 = atom_win_render(win3);
	CHECK(s3->w == 400 && s3->h == 200);
	struct atom_rect r3 = atom_geometry(b3);
	/* Font metrics round per size (and the x-height snaps), so 2x is
	 * within a few pixels of double, not exact. */
	CHECK(r3.x == 20 && r3.h >= ra.h * 2 - 5 && r3.h <= ra.h * 2 + 5);

	/* Deleting a box deletes its children, after the event; DESTROY
	 * runs for each; focus does not dangle. */
	atom_on(a, ATOM_DESTROY, on_destroy, NULL);
	atom_on(row, ATOM_DESTROY, on_destroy, NULL);
	atom_focus(a);
	atom_del(row);
	CHECK(destroys == 2);
	atom__test_key(win, ATOM_KEY_SPACE, true); /* nothing focused now */
	settle();
	atom_win_render(win);

	/* A callback may delete its own widget. */
	atom_widget *gone = atom_button_add(win, "Gone");
	atom_on(gone, ATOM_CLICKED, self_delete, NULL);
	atom_on(gone, ATOM_CLICKED, on_click, NULL); /* must not run */
	int before = clicks;
	atom_emit(gone, ATOM_CLICKED);
	CHECK(clicks == before);
	settle();

	/* Close with a handler calls it; without one deletes the window. */
	atom_on(win2, ATOM_CLOSE, on_close, NULL);
	atom_emit(win2, ATOM_CLOSE);
	CHECK(closes == 1);
	atom_emit(win3, ATOM_CLOSE);
	settle();

	/* Labels and buttons cannot hold children. */
	atom_widget *lab = atom_label_add(win, "x");
	CHECK(atom_button_add(lab, "no") == NULL);
	CHECK(atom_label_add(NULL, "no") == NULL);

	test_navigation();
	test_repeat();
	CHECK(strcmp(atom_version(), ATOM_VERSION_STRING) == 0);
	atom_shutdown();
	CHECK_DONE("test_ui");
}
