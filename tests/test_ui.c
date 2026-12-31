/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Widgets on an offscreen window: layout, drawing, signals, pointer and
 * keyboard input (fed as the compositor would), focus order, and
 * deletion (ASan's leak check covers the frees in make sanitize). */
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "check.h"
#include "atom/atom.h"
#include "atom/proto.h"
#include "peer.h"
#include <tam_wire_primary_selection_protocol.h>
#include <tam_wire_protocol.h>
#include <tam_wire_text_input_protocol.h>
#include "win.h"
#include "scroll.h"

/* Test hooks in src/ui/win.c. */
void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_button(atom_widget *root, bool pressed);
void atom__test_middle(atom_widget *root);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);

void atom__test_repeat_info(atom_widget *root, int32_t rate, int32_t delay);
void atom__test_focus_out(atom_widget *root);

void atom__test_axis(atom_widget *root, uint32_t axis, double value, int32_t v120);
void atom__test_button_n(atom_widget *root, uint32_t button, bool pressed);
void atom__test_pointer_leave(atom_widget *root);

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

/* Fake a window between frame_done and release. The offscreen pixels
 * let us verify the queued redraw without a real display. */
static void test_wait_for_buffer(void)
{
	atom_widget *root = atom_win_offscreen(40, 28, 120);
	struct atom_win *win = atom__win(root);
	win->offscreen = false;
	struct atom_buffer *b = win->wl.bufs;
	for (int i = 0; i < 2; ++i)
		b[i] = (struct atom_buffer){ .id = i + 2, .width = 40, .height = 28,
			.busy = true };
	atom__win_update(root);
	CHECK(!win->scheduled && !atom_damage_empty(&win->damage));
	CHECK(b[0].released && b[1].released);
	if (b[1].released) {
		b[1].busy = false;
		b[1].released(b[1].release_data);
		CHECK(win->scheduled);
		CHECK(!b[0].released && !b[1].released);
	}
	win->offscreen = true;
	settle();
	CHECK(!win->scheduled && atom_damage_empty(&win->damage));
	atom_del(root);
	settle();
}

/* Queue the trash first, so freeing a second window must cancel a
 * redraw already queued behind it in the same loop dispatch. */
static void test_close_pending_window(void)
{
	atom_widget *one = atom_win_offscreen(12, 12, 120);
	atom_widget *two = atom_win_offscreen(12, 12, 120);
	atom_del(one);
	atom__relayout(two);
	atom_del(two);
	settle();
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

struct list_probe {
	size_t built, filled, last;
	int selected;
};

static void probe_row(atom_widget *row, void *data)
{
	struct list_probe *p = data;
	p->built++;
	atom_data_set(row, atom_label_add(row, ""));
}

static void probe_fill(atom_widget *row, size_t index, void *data)
{
	struct list_probe *p = data;
	p->filled++;
	p->last = index;
	atom_label_text_set(atom_data_get(row), index % 2 ? "Odd" : "Even");
}

static void test_list(void)
{
	struct list_probe p = { 0 };
	atom_widget *win = atom_win_offscreen(200, 160, 150);
	atom_widget *list = atom_list_add(win, 24, probe_row, probe_fill, &p);
	CHECK(list != NULL);
	CHECK(atom_list_count_set(list, 1000000) == 0);
	atom_on(list, ATOM_SELECTED, count_key, &p.selected);
	atom_win_render(win);
	CHECK(p.built <= 8 && p.filled <= 8 && p.filled > 0);
	size_t built = p.built;
	struct atom_rect g = atom_geometry(list);
	atom__test_pointer(win, (g.x + 8) / 1.25, (g.y + 8) / 1.25);
	atom__test_button(win, true);
	atom__test_button(win, false);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(atom_list_selected_get(list) == 0 && p.selected == 2);
	atom__test_key(win, ATOM_KEY_TAB, true);
	CHECK(atom_focused(list));
	atom__test_key(win, ATOM_KEY_END, true);
	CHECK(atom_list_selected_get(list) == 999999 && p.last == 999999);
	CHECK(p.built == built && p.filled <= 2 * built);
	atom__test_key(win, ATOM_KEY_PAGEUP, true);
	CHECK(atom_list_selected_get(list) < 999998);
	atom__test_key(win, ATOM_KEY_HOME, true);
	atom__test_key(win, ATOM_KEY_DOWN, true);
	CHECK(atom_list_selected_get(list) == 1);
	size_t filled = p.filled;
	CHECK(atom_list_count_set(list, 1000000) == 0);
	atom_win_render(win);
	CHECK(p.filled > filled && p.built == built);
	CHECK(atom_list_count_set(list, 0) == 0);
	atom_win_render(win);
	CHECK(list->first == NULL && atom_list_selected_get(list) == ATOM_LIST_NONE);
	atom_del(win);
	settle();
}

static void test_scroll(void)
{
	atom_widget *win = atom_win_offscreen(210, 160, 120);
	atom_widget *scroller = atom_scroller_add(win);
	atom_expand(scroller, 1, 1);
	atom_widget *col = atom_box_add(scroller, ATOM_VERTICAL);
	CHECK(atom_box_add(scroller, ATOM_VERTICAL) == NULL);
	atom_box_padding_set(col, 0);
	atom_box_spacing_set(col, 0);
	atom_widget *first = atom_button_add(col, "First");
	atom_widget *middle = atom_box_add(col, ATOM_VERTICAL);
	atom_min_size(middle, 0, 350);
	atom_widget *last = atom_button_add(col, "Last");
	const struct atom_surface *surface = atom_win_render(win);
	struct atom_scroll *s = scroller->priv;
	struct atom_rect view = s->view;
	CHECK(s->extent[1] > view.h);
	CHECK(atom__hit(win, view.x + 2, view.y + 2) == first);
	CHECK(atom__hit(win, view.x + 2, view.y + view.h) != middle);
	CHECK((surface->px[(view.y + view.h) * surface->stride + view.x + 2] &
		0xffffffu) == 0x0f1410);
	atom__test_pointer(win, view.x + 2, view.y + 2);
	atom__test_axis(win, 0, 10, 30);
	CHECK(s->offset[1] == 12);
	for (int i = 0; i < 4; i++)
		atom__test_axis(win, 0, 0.25, 0);
	CHECK(s->offset[1] == 13);
	CHECK(!atom__win(win)->need_layout);
	atom_scroller_region_show(scroller, 0, 0, 1, 1);
	CHECK(s->offset[1] == 0);
	int sx = view.x + view.w + 3;
	atom__test_pointer(win, sx, view.y + 7);
	atom__test_button(win, true);
	atom__test_pointer(win, sx, view.y + view.h + 20);
	atom__test_button(win, false);
	CHECK(s->offset[1] == s->extent[1] - view.h);
	atom_scroller_region_show(scroller, 0, 0, 1, 1);
	atom_focus(last);
	CHECK(s->offset[1] == s->extent[1] - view.h);
	struct atom_rect last_r = atom_geometry(last);
	CHECK(atom__hit(win, last_r.x + 2, last_r.y + 2) == last);
	atom_del(win);
	settle();
}

/* B2: a label's text stays inside its scroller. Rows cut by the
 * viewport edge once drew their text over whatever lay beyond it. */
static void test_label_clip(unsigned scale)
{
	atom_widget *win = atom_win_offscreen(200, 200, scale);
	atom_widget *col = atom_box_add(win, ATOM_VERTICAL);
	atom_expand(col, 1, 1);
	atom_widget *scroller = atom_scroller_add(col);
	atom_min_size(scroller, 0, 60);
	atom_widget *rows = atom_box_add(scroller, ATOM_VERTICAL);
	atom_box_spacing_set(rows, 0);
	for (int i = 0; i < 12; i++)
		atom_style(atom_label_add(rows, "Available WWW"), i % 2 ? "badge" : "pill");
	struct atom_scroll *s = scroller->priv;
	for (int pass = 0; pass < 3; pass++) {
		/* Full frame first, then scrolled frames that damage only the
		 * scroller, at offsets that cut rows in half. */
		if (pass > 0) {
			atom__test_pointer(win, s->view.x + 2, s->view.y + 2);
			atom__test_axis(win, 0, 7 + pass * 5, 0);
		}
		const struct atom_surface *px = atom_win_render(win);
		struct atom_rect g = atom_geometry(scroller);
		uint32_t bg = px->px[(size_t)(px->h - 1) * (size_t)px->stride];
		int stray = 0;
		for (int y = 0; y < px->h; y++)
			for (int x = 0; x < px->w; x++)
				if ((y < g.y || y >= g.y + g.h) &&
				    px->px[(size_t)y * (size_t)px->stride + (size_t)x] != bg)
					stray++;
		CHECK(s->offset[1] > 0 || pass == 0);
		CHECK(stray == 0);
	}
	atom_del(win);
	settle();
}

static void test_keyboard_scroller(unsigned scale)
{
	atom_widget *win = atom_win_offscreen(220, 160, scale);
	atom_widget *scroller = atom_scroller_add(win);
	atom_expand(scroller, 1, 1);
	atom_scroller_policy_set(scroller, ATOM_SCROLL_AUTO, ATOM_SCROLL_AUTO);
	atom_widget *content = atom_box_add(scroller, ATOM_VERTICAL);
	atom_min_size(content, 480, 480);
	atom_win_render(win);
	struct atom_scroll *scroll = scroller->priv;
	atom_focus(scroller);
	CHECK(!atom_focused(scroller));
	atom_scroller_keyboard_set(scroller, true);
	atom__test_key(win, ATOM_KEY_TAB, true);
	CHECK(atom_focused(scroller));
	atom__test_key(win, ATOM_KEY_PAGEDOWN, true);
	CHECK(scroll->offset[1] == scroll->view.h);
	atom__test_key(win, ATOM_KEY_END, true);
	CHECK(scroll->offset[1] == scroll->extent[1] - scroll->view.h);
	atom__test_key(win, ATOM_KEY_HOME, true);
	atom__test_key(win, ATOM_KEY_UP, true);
	CHECK(scroll->offset[1] == 0);
	atom__test_key(win, ATOM_KEY_RIGHT, true);
	CHECK(scroll->offset[0] == (int64_t)(32 * scale / 120));
	atom__test_key(win, ATOM_KEY_LEFT, true);
	CHECK(scroll->offset[0] == 0);
	atom__test_key(win, ATOM_KEY_LEFTSHIFT, true);
	char symbol[64];
	CHECK(atom_win_base_keysym_name(win, ATOM_KEY_1, symbol, sizeof(symbol)) == 0);
	CHECK(strcmp(symbol, "1") == 0);
	atom_scroller_keyboard_set(scroller, false);
	CHECK(!atom_focused(scroller));
	atom_del(win);
	settle();
}


/* A popup is created before the compositor configures it. A layout at
 * that zero size made the scroller reveal the focused widget in an empty
 * view, and the scroll stuck once the real size arrived (tam-dock 0.2.8
 * calendar). Unconfigured windows are not laid out. */
static void test_unconfigured_reveal(unsigned scale)
{
	atom_widget *win = atom_win_offscreen(220, 160, scale);
	atom_widget *scroller = atom_scroller_add(win);
	atom_expand(scroller, 1, 1);
	atom_widget *content = atom_box_add(scroller, ATOM_VERTICAL);
	atom_min_size(atom_box_add(content, ATOM_VERTICAL), 10, 30);
	atom_widget *button = atom_button_add(content, "Today");
	atom_min_size(atom_box_add(content, ATOM_VERTICAL), 10, 400);
	struct atom_win *w = atom__win(win);
	int width = w->w, height = w->h;
	w->configured = false;
	w->w = w->h = 0;
	atom_focus(button);
	atom__win_update(win);
	CHECK(w->need_layout);
	w->configured = true;
	w->w = width;
	w->h = height;
	atom_win_render(win);
	struct atom_scroll *scroll = scroller->priv;
	CHECK(scroll->offset[1] == 0);
	CHECK(atom_focused(button));
	atom_del(win);
	settle();
}

static void test_nested_scroll(void)
{
	atom_widget *win = atom_win_offscreen(220, 160, 120);
	atom_widget *outer = atom_scroller_add(win);
	atom_widget *stack = atom_box_add(outer, ATOM_VERTICAL);
	atom_box_padding_set(stack, 0);
	atom_widget *inner = atom_scroller_add(stack);
	atom_widget *content = atom_box_add(inner, ATOM_VERTICAL);
	atom_min_size(content, 0, 500);
	atom_widget *below = atom_box_add(stack, ATOM_VERTICAL);
	atom_min_size(below, 0, 500);
	atom_win_render(win);
	struct atom_scroll *a = outer->priv, *b = inner->priv;
	atom__test_pointer(win, b->view.x + 2, b->view.y + 2);
	atom__test_axis(win, 0, 0, 120);
	CHECK(b->offset[1] == 48 && a->offset[1] == 0);
	atom_scroller_region_show(inner, 0, 1000, 1, 1);
	atom__test_axis(win, 0, 0, 120);
	CHECK(a->offset[1] == 48);
	CHECK(b->view.y == inner->geom.y);
	CHECK(b->track[ATOM_VERTICAL].y == inner->geom.y);
	atom_del(win);
	settle();
}

static void count_measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	(void)axis;
	(void)for_size;
	(*(int *)w->priv)++;
	*min = *nat = 30;
}

static int sticky_filter_calls;
static bool sticky_filter(atom_widget *root, uint32_t code, unsigned mods,
	const char *keysym, bool pressed, void *data)
{
	(void)root;
	(void)mods;
	(void)keysym;
	(void)data;
	if (!pressed)
		return false;
	if (code == ATOM_KEY_UP || code == ATOM_KEY_DOWN ||
	    code == ATOM_KEY_PAGEUP || code == ATOM_KEY_PAGEDOWN ||
	    code == ATOM_KEY_HOME || code == ATOM_KEY_END) {
		sticky_filter_calls++;
		return true;
	}
	return false;
}

static void tap_key(atom_widget *win, uint32_t code)
{
	atom__test_key(win, code, true);
	atom__test_key(win, code, false);
}

static void test_scroll_sticky_hover(unsigned scale)
{
	atom_widget *win = atom_win_offscreen(260, 200, scale);
	atom_widget *search = atom_entry_add(win);
	atom_widget *scroller = atom_scroller_add(win);
	atom_expand(scroller, 1, 1);
	atom_scroller_policy_set(scroller, ATOM_SCROLL_AUTO, ATOM_SCROLL_AUTO);
	atom_widget *col = atom_box_add(scroller, ATOM_VERTICAL);
	for (int i = 0; i < 40; i++) {
		char buf[64];
		snprintf(buf, sizeof(buf), "Long item line %d for horizontal and vertical scrolling", i);
		atom_label_add(col, buf);
	}
	sticky_filter_calls = 0;
	atom_win_key_filter_set(win, sticky_filter, NULL);
	atom_focus(search);
	atom_win_render(win);

	struct atom_win *w = atom__win(win);
	struct atom_scroll *s = scroller->priv;
	struct atom_rect vtrack = s->track[ATOM_VERTICAL];
	struct atom_rect htrack = s->track[ATOM_HORIZONTAL];
	int64_t vend = s->extent[1] - s->view.h;
	int64_t hend = s->extent[0] - s->view.w;
	CHECK(vend > 0 && hend > 0);
	double logical = 120.0 / scale;
	double vx = (vtrack.x + vtrack.w / 2) * logical;

	/* Hover empty track below the thumb: must not auto-grab; click pages down. */
	atom__test_pointer(win, vx, (vtrack.y + vtrack.h - 4) * logical);
	CHECK(!s->sticky && s->drag == 0 && w->sticky_scroll == NULL);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(s->offset[1] > 0);
	atom_scroller_region_show(scroller, 0, 0, 1, 1);
	atom_win_render(win);
	CHECK(s->offset[1] == 0);

	/* Hover onto vertical thumb without clicking: immediate latch, 0 px jump. */
	atom__test_pointer(win, vx, (vtrack.y + 4) * logical);
	CHECK(s->sticky && s->drag == ATOM_VERTICAL + 1 && w->sticky_scroll == scroller);
	CHECK(s->offset[1] == 0);

	/* Vertical drag without pressing button, and clamp at bottom of track. */
	atom__test_pointer(win, vx, (vtrack.y + vtrack.h / 2) * logical);
	CHECK(s->offset[1] > 0 && s->offset[1] < vend);
	atom__test_pointer(win, vx, (vtrack.y + vtrack.h - 1) * logical);
	CHECK(s->sticky && s->offset[1] == vend);

	/* Up/Down/PgUp/PgDn/Home/End work while sticky even without focus and past key_filter. */
	int before_calls = sticky_filter_calls;
	tap_key(win, ATOM_KEY_HOME);
	CHECK(s->offset[1] == 0 && sticky_filter_calls == before_calls);
	CHECK(atom_focused(search));
	tap_key(win, ATOM_KEY_DOWN);
	CHECK(s->offset[1] > 0 && s->offset[1] < vend);
	int64_t after_down = s->offset[1];
	tap_key(win, ATOM_KEY_PAGEDOWN);
	CHECK(s->offset[1] > after_down);
	tap_key(win, ATOM_KEY_END);
	CHECK(s->offset[1] == vend);
	tap_key(win, ATOM_KEY_PAGEUP);
	CHECK(s->offset[1] < vend);
	tap_key(win, ATOM_KEY_UP);
	CHECK(s->offset[1] < vend);
	/* Subsequent pointer motion drags smoothly from the new position (no jump-back). */
	int64_t anchored = s->offset[1];
	atom__test_pointer(win, vx, (vtrack.y + vtrack.h - 1) * logical);
	CHECK(s->offset[1] == anchored);
	atom__test_pointer(win, vx, (vtrack.y + vtrack.h - 21) * logical);
	CHECK(s->offset[1] < anchored && s->offset[1] > 0);
	/* Typing still goes to the focused entry. */
	tap_key(win, ATOM_KEY_A);
	CHECK(strcmp(atom_entry_text_get(search), "a") == 0);

	/* Horizontal exit releases sticky grab and restores key_filter. */
	atom__test_pointer(win, (vtrack.x - 10) * logical, (vtrack.y + vtrack.h / 2) * logical);
	CHECK(!s->sticky && s->drag == 0 && w->sticky_scroll == NULL);
	int64_t after_exit = s->offset[1];
	atom__test_pointer(win, (vtrack.x - 10) * logical, (vtrack.y + 4) * logical);
	CHECK(s->offset[1] == after_exit);
	tap_key(win, ATOM_KEY_DOWN);
	CHECK(sticky_filter_calls == before_calls + 1 && s->offset[1] == after_exit);

	/* Pointer leave releases sticky grab. */
	atom_scroller_region_show(scroller, 0, 0, 1, 1);
	atom_win_render(win);
	atom__test_pointer(win, vx, (vtrack.y + 4) * logical);
	CHECK(s->sticky);
	atom__test_pointer_leave(win);
	CHECK(!s->sticky && s->drag == 0 && w->sticky_scroll == NULL);

	/* Click while sticky locks focus across horizontal exits until clicking anywhere. */
	atom__test_pointer(win, vx, (vtrack.y + 4) * logical);
	CHECK(s->sticky && !s->locked);
	atom__test_button(win, true);
	CHECK(s->sticky && s->locked && s->drag == ATOM_VERTICAL + 1 &&
		w->sticky_scroll == scroller && w->sticky_locked);
	atom__test_button(win, false);
	CHECK(s->sticky && s->locked && w->sticky_locked);
	/* Move horizontally far off track: still locked, vertical motion scrolls. */
	atom__test_pointer(win, (vtrack.x - 40) * logical, (vtrack.y + 4) * logical);
	CHECK(s->sticky && s->locked && w->sticky_scroll == scroller);
	atom__test_pointer(win, (vtrack.x - 40) * logical, (vtrack.y + vtrack.h / 2) * logical);
	CHECK(s->offset[1] > 0);
	/* Keys still scroll while locked off-track. */
	int64_t locked_off = s->offset[1];
	tap_key(win, ATOM_KEY_HOME);
	CHECK(s->offset[1] == 0 && s->locked);
	tap_key(win, ATOM_KEY_PAGEDOWN);
	CHECK(s->offset[1] > 0 && s->offset[1] != locked_off);
	/* Clicking anywhere unsticks and consumes the click (does not move focus). */
	atom_widget *before_focus = w->focus;
	atom__test_pointer(win, (vtrack.x - 40) * logical, (vtrack.y + 20) * logical);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(!s->sticky && !s->locked && s->drag == 0 &&
		w->sticky_scroll == NULL && !w->sticky_locked);
	CHECK(w->focus == before_focus);
	/* Moving vertically off-track no longer scrolls. */
	int64_t after_unstick = s->offset[1];
	atom__test_pointer(win, (vtrack.x - 40) * logical, (vtrack.y + vtrack.h - 2) * logical);
	CHECK(s->offset[1] == after_unstick);

	/* Clicking thumb directly to unlock suppresses immediate hover re-latch. */
	atom_scroller_region_show(scroller, 0, 0, 1, 1);
	atom_win_render(win);
	atom__test_pointer(win, vx, (vtrack.y + 4) * logical);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(s->locked);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(!s->sticky && !s->locked && w->sticky_scroll == NULL);
	atom__test_pointer(win, vx, (vtrack.y + 5) * logical);
	CHECK(!s->sticky && !s->locked);
	/* Leaving thumb and re-entering re-enables hover latch. */
	atom__test_pointer(win, (vtrack.x - 20) * logical, (vtrack.y + 5) * logical);
	atom__test_pointer(win, vx, (vtrack.y + 4) * logical);
	CHECK(s->sticky && !s->locked);

	/* Focus out unlocks a locked scrollbar. */
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(s->locked && w->sticky_locked);
	atom__test_focus_out(win);
	CHECK(!s->sticky && !s->locked && w->sticky_scroll == NULL && !w->sticky_locked);

	/* Wheel scroll releases hover-sticky grab, but keeps click-locked grab. */
	atom_scroller_region_show(scroller, 0, 0, 1, 1);
	atom_win_render(win);
	atom__test_pointer(win, vx, (vtrack.y + 4) * logical);
	CHECK(s->sticky && !s->locked);
	atom__test_axis(win, 0, 24, 0);
	CHECK(!s->sticky && s->drag == 0 && w->sticky_scroll == NULL);
	atom_scroller_region_show(scroller, 0, 0, 1, 1);
	atom_win_render(win);
	atom__test_pointer(win, vx, (vtrack.y + 4) * logical);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(s->locked);
	atom__test_axis(win, 0, 24, 0);
	CHECK(s->sticky && s->locked && w->sticky_scroll == scroller);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(!s->sticky && !s->locked);

	/* Dragging from inside view across thumb while pressed does not auto-grab. */
	atom_scroller_region_show(scroller, 0, 0, 1, 1);
	atom_win_render(win);
	atom__test_pointer(win, (vtrack.x - 20) * logical, (vtrack.y + 4) * logical);
	atom__test_button(win, true);
	atom__test_pointer(win, vx, (vtrack.y + 4) * logical);
	CHECK(!s->sticky && s->drag == 0);
	atom__test_button(win, false);

	/* Symmetric horizontal sticky drag, Left/Right/Home/End, and vertical exit. */
	double hy = (htrack.y + htrack.h / 2) * logical;
	atom__test_pointer(win, (htrack.x + 4) * logical, hy);
	CHECK(s->sticky && s->drag == ATOM_HORIZONTAL + 1 && w->sticky_scroll == scroller);
	atom__test_pointer(win, (htrack.x + htrack.w / 2) * logical, hy);
	CHECK(s->offset[0] > 0 && s->offset[0] <= hend);
	before_calls = sticky_filter_calls;
	tap_key(win, ATOM_KEY_END);
	CHECK(s->offset[0] == hend && sticky_filter_calls == before_calls);
	tap_key(win, ATOM_KEY_HOME);
	CHECK(s->offset[0] == 0);
	tap_key(win, ATOM_KEY_RIGHT);
	CHECK(s->offset[0] > 0);
	int64_t after_right = s->offset[0];
	tap_key(win, ATOM_KEY_LEFT);
	CHECK(s->offset[0] < after_right);
	/* Up/Down are not consumed by horizontal sticky bar. */
	tap_key(win, ATOM_KEY_DOWN);
	CHECK(sticky_filter_calls == before_calls + 1);
	/* Vertical exit releases horizontal sticky grab. */
	atom__test_pointer(win, (htrack.x + htrack.w / 2) * logical, (htrack.y - 10) * logical);
	CHECK(!s->sticky && s->drag == 0 && w->sticky_scroll == NULL);

	atom_del(win);
	settle();
}

static void test_scroll_drag_without_layout(unsigned scale)
{
	static const struct atom_class measured = {
		.name = "label", .measure = count_measure,
	};
	atom_widget *win = atom_win_offscreen(240, 160, scale);
	atom_widget *scroller = atom_scroller_add(win);
	atom_expand(scroller, 1, 1);
	atom_scroller_keyboard_set(scroller, true);
	atom_widget *table = atom_table_add(scroller, 1, 40);
	atom_widget *probe = NULL;
	for (size_t i = 0; i < 40; i++) {
		atom_widget *cell = atom_table_cell_add(table, 0, i, 1, 1);
		probe = atom__new(&measured, cell, sizeof(int));
	}
	atom_focus(scroller);
	atom_win_render(win);
	struct atom_scroll *scroll = scroller->priv;
	int *measurements = probe->priv;
	*measurements = 0;
	int before_y = probe->geom.y;
	struct atom_rect track = scroll->track[ATOM_VERTICAL];
	double logical = 120.0 / scale;
	double x = (track.x + track.w / 2) * logical;
	atom__test_pointer(win, x, (track.y + 5) * logical);
	atom__test_button(win, true);
	atom__test_pointer(win, x, (track.y + track.h / 2) * logical);
	int64_t end = scroll->extent[1] - scroll->view.h;
	CHECK(scroll->offset[1] > 0 && scroll->offset[1] < end);
	atom__test_pointer(win, x, (track.y + track.h + 20) * logical);
	atom__test_button(win, false);
	CHECK(scroll->offset[1] == end);
	CHECK(probe->geom.y == before_y - end);
	CHECK(*measurements == 0);
	atom_del(win);
	settle();
}

static void test_table(void)
{
	atom_widget *win = atom_win_offscreen(230, 180, 120);
	atom_widget *table = atom_table_add(win, 2, 2);
	atom_table_spacing_set(table, 6, 5);
	atom_table_column_expand_set(table, 1, 1);
	CHECK(atom_table_cell_add(table, 0, 1, 2, 2) == NULL);
	CHECK(atom_box_add(table, ATOM_VERTICAL) == NULL);
	atom_widget *background = atom_table_cell_add(table, 0, 0, 2, 2);
	atom_widget *head = atom_table_cell_add(table, 0, 0, 2, 1);
	atom_label_add(head, "Availability");
	atom_widget *key_cell = atom_table_cell_add(table, 0, 1, 1, 1);
	atom_widget *key = atom_button_add(key_cell, "F1");
	atom_widget *detail = atom_table_cell_add(table, 1, 1, 1, 1);
	atom_widget *label = atom_label_add(detail,
		"This description wraps across multiple lines within the second column.");
	atom_label_wrap_set(label, true);
	atom_win_render(win);
	struct atom_rect b = atom_geometry(background), h = atom_geometry(head);
	struct atom_rect k = atom_geometry(key_cell), d = atom_geometry(detail);
	CHECK(b.w == h.w && h.w == atom_geometry(table).w);
	CHECK(k.y == h.y + h.h + 5 && d.x == k.x + k.w + 6);
	CHECK(b.h == h.h + 5 + d.h && d.h > h.h);
	CHECK(atom__hit(win, k.x + 2, k.y + 2) == key);
	atom_del(win);
	settle();
}

static void tap(atom_widget *win, uint32_t key)
{
	atom__test_key(win, key, true);
	atom__test_key(win, key, false);
}

static void chord(atom_widget *win, uint32_t mod, uint32_t key)
{
	atom__test_key(win, mod, true);
	tap(win, key);
	atom__test_key(win, mod, false);
}

static void test_entry(unsigned scale)
{
	atom_widget *win = atom_win_offscreen(180, 155, scale);
	atom_widget *field = atom_entry_add(win);
	atom_widget *view = atom_text_view_add(win);
	atom_expand(view, 1, 1);
	int edits = 0, activations = 0;
	atom_on(field, ATOM_CHANGED, count_key, &edits);
	atom_on(field, ATOM_ACTIVATED, count_key, &activations);
	atom_focus(field);
	CHECK(atom_entry_text_set(field, "café") == 0 && edits == 1);
	CHECK(atom_entry_text_set(field, "\xc0\x80") == -1 && edits == 1);
	chord(win, ATOM_KEY_LEFTSHIFT, ATOM_KEY_LEFT);
	tap(win, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "cafe") == 0 && edits == 2);
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_Z);
	CHECK(strcmp(atom_entry_text_get(field), "café") == 0 && edits == 3);
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_Y);
	CHECK(strcmp(atom_entry_text_get(field), "cafe") == 0 && edits == 4);
	tap(win, ATOM_KEY_ENTER);
	CHECK(activations == 1);

	CHECK(atom_entry_text_set(field, "été à Zürich") == 0);
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_BACKSPACE);
	CHECK(strcmp(atom_entry_text_get(field), "été à ") == 0);
	CHECK(atom_entry_text_set(field, "a\r\nb\tc") == 0);
	CHECK(strcmp(atom_entry_text_get(field), "a b c") == 0);
	chord(win, ATOM_KEY_LEFTALT, ATOM_KEY_COMMA);
	tap(win, ATOM_KEY_X);
	CHECK(strcmp(atom_entry_text_get(field), "a b xc") == 0);
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_A);
	atom__entry_ime_batch(field, 0, 0, NULL, "候", 3);
	CHECK(strcmp(atom_entry_text_get(field), "a b xc") == 0);
	CHECK(atom_win_render(win) != NULL);
	atom__entry_ime_batch(field, 0, 0, "réponse", NULL, 0);
	CHECK(strcmp(atom_entry_text_get(field), "réponse") == 0);
	atom__entry_ime_batch(field, 1, 0, "!", NULL, 0);
	CHECK(strcmp(atom_entry_text_get(field), "répons!") == 0);
	atom_entry_editable_set(field, false);
	tap(win, ATOM_KEY_BACKSPACE);
	tap(win, ATOM_KEY_A);
	atom__entry_ime_batch(field, 1, 0, "z", NULL, 0);
	CHECK(strcmp(atom_entry_text_get(field), "répons!") == 0);
	tap(win, ATOM_KEY_TAB);
	CHECK(atom_focused(view));

	char text[800];
	for (size_t i = 0; i < sizeof(text) - 1; i++)
		text[i] = i % 9 == 0 ? ' ' : 'm';
	text[sizeof(text) - 1] = 0;
	CHECK(atom_entry_text_set(view, text) == 0);
	tap(win, ATOM_KEY_ENTER);
	CHECK(strlen(atom_entry_text_get(view)) == sizeof(text) &&
		atom_entry_text_get(view)[sizeof(text) - 1] == '\n');
	atom_win_render(win);
	struct atom_scroll *v = view->priv;
	CHECK(v->extent[1] > v->view.h && v->offset[1] > 0);
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_HOME);
	atom_win_render(win);
	CHECK(v->offset[1] == 0);
	tap(win, ATOM_KEY_DOWN);
	tap(win, ATOM_KEY_X);
	const char *typed = atom_entry_text_get(view);
	const char *x = strchr(typed, 'x');
	CHECK(x != NULL && x > typed);
	atom_entry_editable_set(field, true);
	atom_focus(field);
	CHECK(atom_entry_text_set(field, text) == 0);
	atom_win_render(win);
	struct atom_scroll *h = field->priv;
	CHECK(h->offset[0] > 0);
	tap(win, ATOM_KEY_HOME);
	atom_win_render(win);
	CHECK(h->offset[0] == 0);
	struct atom_rect g = atom_geometry(field);
	atom__test_pointer(win, (g.x + 2) * 120.0 / scale, (g.y + g.h / 2) * 120.0 / scale);
	atom__test_button(win, true);
	atom__test_pointer(win, (g.x + 65) * 120.0 / scale, (g.y + g.h / 2) * 120.0 / scale);
	atom__test_button(win, false);
	tap(win, ATOM_KEY_A);
	CHECK(strlen(atom_entry_text_get(field)) < strlen(text));
	atom_del(win);
	settle();
}

static int receive_request(struct peer *server, struct atom_wl_display *dpy,
	uint32_t offer, bool primary)
{
	CHECK(atom_wl_display_flush(dpy) == 0);
	CHECK(peer_read(server) > 0);
	struct peer_event event;
	if (peer_next(server, &event) != 1) {
		CHECK(false);
		return -1;
	}
	CHECK(event.object == offer && event.opcode == (primary ? 0 : 1));
	CHECK(strcmp(ev_str(&event), "text/plain") == 0);
	return ev_fd(&event);
}

/* Enter ends a pending dead key: the next letter is plain. */
static void test_entry_dead_key_enter(void)
{
	static const uint32_t enters[] = { ATOM_KEY_ENTER, ATOM_KEY_KPENTER };
	atom_widget *win = atom_win_offscreen(180, 155, 120);
	atom_widget *field = atom_entry_add(win);
	atom_widget *view = atom_text_view_add(win);
	int activations = 0;
	tam_kbd_set_layout(&atom__win(win)->kbd, tam_kbd_layout_find("us-intl"));
	atom_on(field, ATOM_ACTIVATED, count_key, &activations);
	for (size_t i = 0; i < sizeof(enters) / sizeof(enters[0]); i++) {
		atom_focus(field);
		CHECK(atom_entry_text_set(field, "") == 0);
		tap(win, ATOM_KEY_APOSTROPHE);
		tap(win, ATOM_KEY_E);
		CHECK(strcmp(atom_entry_text_get(field), "é") == 0);
		tap(win, ATOM_KEY_APOSTROPHE);
		tap(win, enters[i]);
		CHECK(activations == (int)i + 1);
		tap(win, ATOM_KEY_E);
		CHECK(strcmp(atom_entry_text_get(field), "ée") == 0);

		atom_focus(view);
		CHECK(atom_entry_text_set(view, "") == 0);
		tap(win, ATOM_KEY_APOSTROPHE);
		tap(win, enters[i]);
		tap(win, ATOM_KEY_E);
		CHECK(strcmp(atom_entry_text_get(view), "\ne") == 0);
	}
	atom_del(win);
}

/* Keys that do not continue a dead key: Backspace only cancels it, a letter
 * without a rule is typed, and another dead key starts over. */
static void test_entry_dead_key_cancel(void)
{
	atom_widget *win = atom_win_offscreen(180, 155, 120);
	atom_widget *field = atom_entry_add(win);
	tam_kbd_set_layout(&atom__win(win)->kbd, tam_kbd_layout_find("us-intl"));
	atom_focus(field);
	tap(win, ATOM_KEY_A);
	tap(win, ATOM_KEY_APOSTROPHE);
	tap(win, ATOM_KEY_BACKSPACE);
	tap(win, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "ae") == 0);
	tap(win, ATOM_KEY_BACKSPACE);
	CHECK(strcmp(atom_entry_text_get(field), "a") == 0);
	tap(win, ATOM_KEY_APOSTROPHE);
	tap(win, ATOM_KEY_X);
	tap(win, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "axe") == 0);
	tap(win, ATOM_KEY_APOSTROPHE);
	tap(win, ATOM_KEY_GRAVE);
	tap(win, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "axeè") == 0);
	tap(win, ATOM_KEY_APOSTROPHE);
	tap(win, ATOM_KEY_F1);
	tap(win, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "axeèe") == 0);
	tap(win, ATOM_KEY_APOSTROPHE);
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_C);
	tap(win, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "axeèee") == 0);
	tap(win, ATOM_KEY_APOSTROPHE);
	chord(win, ATOM_KEY_LEFTSHIFT, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "axeèeeÉ") == 0);
	atom_del(win);
}

static void test_entry_insert(void)
{
	atom_widget *win = atom_win_offscreen(200, 60, 120);
	atom_widget *e = atom_entry_add(win);
	size_t lo = 9, hi = 9;
	CHECK(!atom_entry_selection_get(e, &lo, &hi) && lo == 0 && hi == 0);
	CHECK(atom_entry_text_set(e, "1+2") == 0);
	CHECK(atom_entry_insert(e, "×3") == 0);
	CHECK(strcmp(atom_entry_text_get(e), "1+2×3") == 0);
	CHECK(!atom_entry_selection_get(e, &lo, &hi) && lo == strlen("1+2×3"));
	/* Insertion is an edit: undo takes it back. */
	atom_focus(e);
	atom__test_key(win, ATOM_KEY_LEFTCTRL, true);
	tap(win, ATOM_KEY_Z);
	atom__test_key(win, ATOM_KEY_LEFTCTRL, false);
	CHECK(strcmp(atom_entry_text_get(e), "1+2") == 0);
	/* It replaces a selection. */
	atom__test_key(win, ATOM_KEY_LEFTCTRL, true);
	tap(win, ATOM_KEY_A);
	atom__test_key(win, ATOM_KEY_LEFTCTRL, false);
	CHECK(atom_entry_selection_get(e, &lo, &hi) && lo == 0 && hi == 3);
	CHECK(atom_entry_insert(e, "7") == 0);
	CHECK(strcmp(atom_entry_text_get(e), "7") == 0);
	atom_entry_editable_set(e, false);
	CHECK(atom_entry_insert(e, "8") == -1);
	CHECK(atom_entry_insert(win, "8") == -1);
	atom_del(win);
	settle();
}

static void test_entry_paste(void)
{
	int sockets[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) != 0) {
		CHECK(false);
		return;
	}
	struct peer server;
	peer_init(&server, sockets[1]);
	struct atom_wl_display dpy = {0};
	dpy.wire = tam_wire_create(sockets[0], TAM_WIRE_CLIENT, NULL);
	dpy.clip_offer = TAM_WIRE_SERVER_ID_MIN;
	dpy.prim_offer = dpy.clip_offer + 1;
	CHECK(tam_wire_object_add(dpy.wire, dpy.clip_offer,
		&tam_wire_data_offer_interface, 3, NULL, NULL) == 0);
	CHECK(tam_wire_object_add(dpy.wire, dpy.prim_offer,
		&tam_wire_zwp_primary_selection_offer_v1_interface, 1, NULL,
		NULL) == 0);
	strcpy(dpy.clip_mime, "text/plain");
	strcpy(dpy.prim_mime, "text/plain");
	atom_widget *win = atom_win_offscreen(250, 150, 120);
	atom__win(win)->wl.dpy = &dpy;
	atom_widget *field = atom_entry_add(win);
	atom_widget *other = atom_entry_add(win);
	atom_focus(field);
	atom_win_render(win);
	CHECK(atom_entry_text_set(field, "") == 0);
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_V);
	int fd = receive_request(&server, &dpy, dpy.clip_offer, false);
	CHECK(fd >= 0);
	if (fd >= 0) {
		CHECK(write(fd, "caf\xc3", 4) == 4);
		settle();
		CHECK(strcmp(atom_entry_text_get(field), "") == 0);
		CHECK(write(fd, "\xa9\nnotes", 7) == 7);
		close(fd);
		settle();
		CHECK(strcmp(atom_entry_text_get(field), "café notes") == 0);
	}
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_V);
	fd = receive_request(&server, &dpy, dpy.clip_offer, false);
	CHECK(fd >= 0);
	atom_focus(other);
	if (fd >= 0)
		close(fd);
	settle();
	CHECK(strcmp(atom_entry_text_get(field), "café notes") == 0);
	CHECK(strcmp(atom_entry_text_get(other), "") == 0);
	atom_win_render(win);
	struct atom_rect r = atom_geometry(other);
	atom__test_pointer(win, r.x + 3, r.y + 3);
	atom__test_middle(win);
	fd = receive_request(&server, &dpy, dpy.prim_offer, true);
	CHECK(fd >= 0);
	if (fd >= 0) {
		CHECK(write(fd, "focus", 5) == 5);
		close(fd);
		settle();
		CHECK(strcmp(atom_entry_text_get(other), "focus") == 0);
	}
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_V);
	fd = receive_request(&server, &dpy, dpy.clip_offer, false);
	CHECK(fd >= 0);
	atom_visible_set(other, false);
	if (fd >= 0)
		close(fd);
	settle();
	CHECK(!atom_focused(other) && strcmp(atom_entry_text_get(other), "focus") == 0);
	atom_del(win);
	settle();
	peer_close(&server);
	tam_wire_destroy(dpy.wire);
}

/* A compositor that goes away is told apart from one that breaks the
 * protocol, also when it leaves our requests unread. */
static void test_display_closed(void)
{
	for (int round = 0; round < 3; round++) {
		int sockets[2];
		if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) != 0) {
			CHECK(false);
			return;
		}
		struct atom_wl_display dpy = {0};
		dpy.wire = tam_wire_create(sockets[0], TAM_WIRE_CLIENT, NULL);
		if (round == 1)
			CHECK(write(sockets[0], "unread", 6) == 6);
		if (round == 2) {
			const uint32_t bad[2] = { 1, 0 }; /* size 0 */
			CHECK(write(sockets[1], bad, sizeof(bad)) == sizeof(bad));
		}
		close(sockets[1]);
		CHECK(atom_wl_display_dispatch(&dpy) == -1);
		CHECK(dpy.closed == (round != 2));
		tam_wire_destroy(dpy.wire);
	}
}

static void add_one(void *data)
{
	(*(int *)data)++;
}

/* Each caller hears of its own answer, once, and none is left behind when
 * the connection closes. */
static void test_display_after(void)
{
	int sockets[2], first = 0, second = 0, never = 0;
	CHECK(atom_display_sync(add_one, &never) == -1); /* no connection yet */
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) != 0) {
		CHECK(false);
		return;
	}
	struct atom_wl_display dpy = {0};
	dpy.wire = tam_wire_create(sockets[0], TAM_WIRE_CLIENT, NULL);
	struct peer peer;
	peer_init(&peer, sockets[1]);
	CHECK(atom_wl_display_after(&dpy, add_one, &first) == 0);
	CHECK(atom_wl_display_after(&dpy, add_one, &second) == 0);
	CHECK(atom_wl_display_after(&dpy, add_one, &never) == 0);
	CHECK(atom_wl_display_flush(&dpy) == 0);
	uint32_t callbacks[3] = {0};
	struct peer_event ev;
	CHECK(peer_read(&peer) > 0);
	for (int i = 0; i < 3; i++) {
		CHECK(peer_next(&peer, &ev) == 1 && ev.object == 1 && ev.opcode == 0);
		callbacks[i] = ev_u32(&ev);
	}
	CHECK(first == 0 && second == 0);
	for (int i = 1; i >= 0; i--) {
		struct peer_msg done, gone;
		msg_init(&done);
		msg_u32(&done, 7);
		CHECK(peer_send(&peer, callbacks[i], 0, &done) == 0);
		msg_init(&gone);
		msg_u32(&gone, callbacks[i]);
		CHECK(peer_send(&peer, 1, 1, &gone) == 0); /* delete_id */
		CHECK(atom_wl_display_dispatch(&dpy) == 0);
		CHECK(second == 1 && first == 1 - i);
	}
	atom_wl_display_close(&dpy);
	CHECK(first == 1 && second == 1 && never == 0);
	peer_close(&peer);
}

static void hover_widget(atom_widget *w, unsigned scale)
{
	struct atom_rect g = atom_geometry(w);
	atom__test_pointer(atom_window(w), (g.x + g.w / 2) * 120.0 / scale,
		(g.y + g.h / 2) * 120.0 / scale);
}

static void confirmed(atom_widget *owner, bool accepted, void *data)
{
	CHECK(atom_focused(owner));
	*(int *)data += accepted ? 10 : 1;
}

static void test_transients(unsigned scale)
{
	atom_widget *win = atom_win_offscreen(430, 335, scale);
	struct atom_win *state = atom__win(win);
	atom_widget *split = atom_panes_add(win, ATOM_HORIZONTAL);
	atom_widget *left = atom_panes_first(split), *right = atom_panes_second(split);
	atom_expand(split, 1, 1);
	atom_min_size(left, 70, 0);
	atom_min_size(right, 85, 0);
	atom_widget *vertical = atom_panes_add(right, ATOM_VERTICAL);
	atom_expand(vertical, 1, 1);
	atom_label_add(atom_panes_first(vertical), "Top");
	atom_label_add(atom_panes_second(vertical), "Bottom");
	static const char *const labels[] = {
		"All", "A", "B", "C", "D", "E", "F", "G", "H", "Last"
	};
	atom_widget *menu = atom_dropdown_add(left, labels, 10);
	atom_widget *owner = atom_button_add(left, "Confirm");
	CHECK(atom_on(menu, ATOM_SELECTED, on_click, NULL) == 0);
	CHECK(atom_on(owner, ATOM_CLICKED, on_click, NULL) == 0);
	CHECK(atom_win_key(win, 0, ATOM_KEY_ESC, on_escape, NULL) == 0);
	CHECK(atom_tooltip_set(owner, "A hover hint") == 0);
	CHECK(atom_win_render(win) != NULL);
	struct atom_rect a = atom_geometry(left), b = atom_geometry(right);
	struct atom_rect top = atom_geometry(atom_panes_first(vertical));
	struct atom_rect bottom = atom_geometry(atom_panes_second(vertical));
	CHECK(b.x > a.x + a.w && bottom.y > top.y + top.h);
	double x = (a.x + a.w + 2) * 120.0 / scale;
	double y = (a.y + 8) * 120.0 / scale;
	atom__test_pointer(win, x, y);
	atom__test_button(win, true);
	atom__test_pointer(win, x + 32, y);
	atom__test_button(win, false);
	CHECK(atom_panes_ratio_get(split) > 0.5);
	CHECK(atom_win_render(win) != NULL);
	int old_width = atom_geometry(left).w;
	tap(win, ATOM_KEY_RIGHT);
	CHECK(atom_win_render(win) != NULL && atom_geometry(left).w > old_width);
	atom_panes_ratio_set(split, 1);
	CHECK(atom_win_render(win) != NULL && atom_geometry(right).w >= (int)(85 * scale / 120));

	int before = clicks, esc_before = escapes;
	atom_focus(menu);
	tap(win, ATOM_KEY_ENTER);
	CHECK(state->popup.menu && state->popup.local);
	tap(win, ATOM_KEY_END);
	CHECK(state->popup.row == 9 && state->popup.first == 2);
	tap(win, ATOM_KEY_ENTER);
	CHECK(atom_dropdown_selected_get(menu) == 9 && clicks == before + 1);
	tap(win, ATOM_KEY_ENTER);
	tap(win, ATOM_KEY_ESC);
	CHECK(!state->popup.menu && escapes == esc_before);
	hover_widget(menu, scale);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(state->popup.menu);
	atom__test_pointer(win, 1, 1);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(!state->popup.menu);
	atom_dropdown_selected_set(menu, 0);
	CHECK(clicks == before + 1);
	CHECK(atom__test_dropdown_open(menu));
	struct atom_rect popup_rect = state->popup.rect;
	int row_height = popup_rect.h / 8;
	atom__test_pointer(win, (popup_rect.x + 8) * 120.0 / scale,
		(popup_rect.y + row_height + row_height / 2) * 120.0 / scale);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(!state->popup.menu && atom_dropdown_selected_get(menu) == 1);
	CHECK(clicks == before + 2);

	hover_widget(owner, scale);
	CHECK(state->popup.timer > 0);
	atom_disabled_set(owner, true);
	CHECK(state->popup.timer == 0);
	/* Hovering an already-disabled widget still shows its passive tooltip,
	 * while a disabled dropdown refuses to open its menu. */
	hover_widget(owner, scale);
	CHECK(state->popup.timer > 0);
	for (unsigned attempt = 0; state->popup.timer > 0 && attempt < 10; attempt++)
		atom_loop_iterate(atom_main_loop(), 650);
	CHECK(state->popup.timer == 0 && state->popup.anchor == owner &&
		state->popup.local && !state->popup.menu);
	atom_disabled_set(menu, true);
	CHECK(!atom__test_dropdown_open(menu));
	atom_disabled_set(menu, false);
	atom_disabled_set(owner, false);
	atom__test_pointer(win, 1, 1);
	hover_widget(owner, scale);
	CHECK(state->popup.timer > 0);
	int pending_timer = state->popup.timer;
	CHECK(atom_tooltip_set(owner, "A hover hint") == 0);
	CHECK(state->popup.timer == pending_timer);
	atom__test_pointer(win, 1, 1);
	CHECK(state->popup.timer == 0 && state->popup.anchor == NULL);
	hover_widget(owner, scale);
	for (unsigned attempt = 0; state->popup.timer > 0 && attempt < 10; attempt++)
		atom_loop_iterate(atom_main_loop(), 650);
	CHECK(state->popup.timer == 0 && state->popup.anchor == owner && state->popup.local);
	CHECK(atom_win_render(win) != NULL);
	/* Re-setting identical tooltip text must not cancel or blink an open tooltip. */
	CHECK(atom_tooltip_set(owner, "A hover hint") == 0);
	CHECK(state->popup.timer == 0 && state->popup.anchor == owner);
	/* Changing the tooltip text refreshes the open tooltip in place without blinking. */
	CHECK(atom_tooltip_set(owner, "Updated hover hint") == 0);
	CHECK(state->popup.timer == 0 && state->popup.anchor == owner && state->popup.local);
	CHECK(state->popup.tip_text != NULL &&
		strcmp(state->popup.tip_text, "Updated hover hint") == 0);
	tap(win, ATOM_KEY_LEFTSHIFT);
	CHECK(state->popup.anchor == NULL);

	int answers = 0;
	atom_focus(owner);
	CHECK(atom_confirm(owner, "Confirm?", "Change the setting?", "Change",
		confirmed, &answers) == 0);
	CHECK(atom_confirm(owner, "Another?", "One at a time.", "Yes", NULL, NULL) < 0);
	CHECK(!atom_focused(owner) && state->modal != NULL);
	atom_focus(owner);
	CHECK(!atom_focused(owner));
	hover_widget(owner, scale);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(clicks == before + 2 && answers == 0);
	tap(win, ATOM_KEY_ESC);
	CHECK(answers == 1 && escapes == esc_before && state->modal == NULL);
	CHECK(atom_confirm(owner, "Confirm?", "Change the setting?", "Change",
		confirmed, &answers) == 0);
	tap(win, ATOM_KEY_TAB);
	tap(win, ATOM_KEY_TAB);
	tap(win, ATOM_KEY_RIGHT);
	tap(win, ATOM_KEY_ENTER);
	CHECK(answers == 11 && state->modal == NULL);
	CHECK(atom_confirm(owner, "Confirm?", "Owner removed.", "Change",
		confirmed, &answers) == 0);
	atom_del(owner);
	CHECK(answers == 11 && state->modal == NULL && state->focus == NULL);
	CHECK(atom__test_dropdown_open(menu));
	atom_del(menu);
	CHECK(state->popup.anchor == NULL);
	atom_del(win);
	settle();
}

static bool capture_a(atom_widget *win, uint32_t code, unsigned mods,
	const char *keysym, bool pressed, void *data)
{
	(void)win;
	if (code != ATOM_KEY_A)
		return false;
	CHECK(mods == 0 && keysym != NULL && strcmp(keysym, "a") == 0);
	*(int *)data += pressed ? 1 : 10;
	return true;
}

static void test_capture_ui(void)
{
	atom_widget *win = atom_win_offscreen(320, 160, 120);
	atom_widget *entry = atom_entry_add(win);
	atom_focus(entry);
	int events = 0;
	CHECK(!atom_win_shortcuts_inhibit_available(win));
	CHECK(!atom_win_shortcuts_inhibit_active(win));
	CHECK(atom_win_inhibit_shortcuts(win, true) == -1);
	atom_win_key_filter_set(win, capture_a, &events);
	atom__test_repeat_info(win, 30, 200);
	atom__test_key(win, ATOM_KEY_A, true);
	CHECK(events == 1 && atom__win(win)->repeat_timer == 0);
	atom__test_key(win, ATOM_KEY_A, false);
	CHECK(events == 11);
	CHECK(strcmp(atom_entry_text_get(entry), "") == 0);
	tap(win, ATOM_KEY_B);
	CHECK(strcmp(atom_entry_text_get(entry), "b") == 0);
	CHECK(atom_confirm(entry, "Confirm", "Continue?", "Continue", NULL, NULL) == 0);
	tap(win, ATOM_KEY_A);
	CHECK(events == 11);
	tap(win, ATOM_KEY_ESC);
	atom_win_key_filter_set(win, NULL, NULL);
	tap(win, ATOM_KEY_A);
	CHECK(strcmp(atom_entry_text_get(entry), "ba") == 0);
	atom_del(win);
	settle();
}

static void test_styles(unsigned scale)
{
	atom_widget *win = atom_win_offscreen(200, 180, scale);
	atom_widget *card = atom_box_add(win, ATOM_VERTICAL);
	atom_style(card, "card");
	atom_widget *label = atom_label_add(card, "Ctrl");
	atom_align(label, ATOM_START, ATOM_CENTER);
	CHECK(atom_win_render(win) != NULL);
	int plain_height = atom_geometry(label).h;
	const char *styles[] = { "badge", "pill", "keycap" };
	const unsigned colors[] = { 0x40381c, 0x2a362d, 0x2a362d };
	for (size_t i = 0; i < sizeof(styles) / sizeof(styles[0]); i++) {
		atom_style(label, styles[i]);
		const struct atom_surface *s = atom_win_render(win);
		struct atom_rect r = atom_geometry(label);
		CHECK(s != NULL && r.h > plain_height && r.w > 20);
		CHECK((s->px[(r.y + 2) * s->stride + r.x + r.w / 2] & 0xffffffu)
			== colors[i]);
		struct atom_rect c = atom_geometry(card);
		CHECK((s->px[(c.y + c.h / 2) * s->stride + c.x + 2] & 0xffffffu)
			== 0x202a23);
	}
	int min, natural, height;
	atom_label_text_set(label, "Ctrl Shift Backspace");
	atom__measure(label, ATOM_HORIZONTAL, -1, &min, &natural);
	CHECK(min < natural);
	atom_label_wrap_set(label, true);
	atom__measure(label, ATOM_VERTICAL, natural, &min, &height);
	atom__measure(label, ATOM_VERTICAL, natural / 2, &min, &natural);
	CHECK(natural > height);
	atom_del(win);
	settle();
}

static void test_divider_cursor(enum atom_orient axis, uint32_t shape)
{
	atom_widget *win = atom_win_offscreen(280, 240, 120);
	atom_widget *panes = atom_panes_add(win, axis);
	atom_expand(panes, 1, 1);
	atom_widget *entry = atom_entry_add(atom_panes_second(panes));
	CHECK(atom_win_render(win) != NULL);
	hover_widget(panes->first->next, 120);
	CHECK(atom__win(win)->wl.cursor_shape == shape);
	atom__test_button(win, true);
	hover_widget(entry, 120);
	CHECK(atom__win(win)->wl.cursor_shape == shape);
	atom__test_pointer(win, 1, 1);
	atom__test_button(win, false);
	CHECK(atom__win(win)->wl.cursor_shape == ATOM_CURSOR_SHAPE_DEFAULT);
	hover_widget(entry, 120);
	CHECK(atom__win(win)->wl.cursor_shape == ATOM_CURSOR_SHAPE_TEXT);
	atom_del(win);
	settle();
}

struct popup_probe {
	atom_widget *win, *menu, *tip;
	unsigned phase;
	uint64_t deadline;
};

static bool probe_tick(void *data)
{
	struct popup_probe *test = data;
	struct atom_win *win = atom__win(test->win);
	struct atom_popup_state *popup = &win->popup;
	if (atom_now_ms() > test->deadline) {
		fprintf(stderr, "popup probe timed out at step %u\n", test->phase);
		atom_quit(1);
		return false;
	}
	switch (test->phase) {
	case 0:
		if (!win->configured ||
		    (win->frames.good_gen[0] == 0 && win->frames.good_gen[1] == 0) ||
		    atom_wl_window_frame_pending(&win->wl))
			return true;
		if (!atom_win_shortcuts_inhibit_available(test->win) ||
		    atom_win_inhibit_shortcuts(test->win, true) != 0 ||
		    !atom__test_dropdown_open(test->menu)) {
			atom_quit(1);
			return false;
		}
		break;
	case 1:
	case 3:
		if (!popup->mapped)
			return true;
		tap(test->win, ATOM_KEY_ESC);
		if (popup->anchor != NULL) {
			atom_quit(1);
			return false;
		}
		break;
	case 2:
		if (atom_win_inhibit_shortcuts(test->win, false) != 0 ||
		    atom_win_shortcuts_inhibit_active(test->win) ||
		    !atom__test_dropdown_open(test->menu)) {
			atom_quit(1);
			return false;
		}
		break;
	case 4:
		hover_widget(test->tip, win->scale120);
		break;
	case 5:
		if (!popup->mapped)
			return true;
		atom__test_pointer(test->win, 1, 1);
		if (popup->anchor != NULL || popup->timer != 0) {
			atom_quit(1);
			return false;
		}
		puts("headless: dropdown, tooltip, and shortcut inhibitor lifecycle: ok");
		atom_quit(0);
		return false;
	}
	test->phase++;
	return true;
}

static int probe_popups(void)
{
	if (atom_init() != 0)
		return 1;
	struct popup_probe test = {0};
	test.win = atom_win_add("Popup probe", "org.tamlinux.atom-popup-probe", 320, 240);
	if (test.win == NULL)
		return 1;
	static const char *const labels[] = { "One", "Two", "Three" };
	test.menu = atom_dropdown_add(test.win, labels, 3);
	test.tip = atom_button_add(test.win, "Hover");
	if (test.menu == NULL || atom_tooltip_set(test.tip, "A popup with no input") < 0) {
		atom_shutdown();
		return 1;
	}
	test.deadline = atom_now_ms() + 4000;
	atom_loop_timer(atom_main_loop(), 20, probe_tick, &test);
	int result = atom_run();
	atom_shutdown();
	return result;
}

struct click_probe {
	atom_widget *hit;
	int count, x, y;
};

static void record_surface_click(atom_widget *hit, int x, int y, void *data)
{
	struct click_probe *probe = data;
	*probe = (struct click_probe){hit, probe->count + 1, x, y};
}

static void test_surface_click(void)
{
	atom_widget *win = atom_win_offscreen(200, 90, 150);
	atom_widget *button = atom_button_add(win, "Launch");
	atom_align(button, ATOM_START, ATOM_START);
	atom_win_render(win);

	struct click_probe probe = {0};
	atom_win_click_set(win, record_surface_click, &probe);
	atom__test_pointer(win, 180, 70);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(probe.count == 1);
	CHECK(probe.hit == win && probe.x == 180 && probe.y == 70);

	atom__test_button(win, true);
	struct atom_rect rect = atom_geometry(button);
	atom__test_pointer(win, (rect.x + rect.w / 2) / 1.25,
		(rect.y + rect.h / 2) / 1.25);
	atom__test_button(win, false);
	CHECK(probe.count == 1);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(probe.count == 2 && probe.hit == button);
	atom_del(win);
	settle();
}

static void test_centered_row(int width, unsigned scale)
{
	atom_widget *win = atom_win_offscreen(width, 48, scale);
	atom_widget *row = atom_box_add(win, ATOM_HORIZONTAL);
	atom_box_padding_set(row, 0);
	atom_box_spacing_set(row, 4);
	atom_widget *left = atom_button_add(row, "Wide left group");
	atom_widget *left_gap = atom_box_add(row, ATOM_HORIZONTAL);
	atom_box_padding_set(left_gap, 0);
	atom_expand(left_gap, 1, 1);
	atom_widget *before = atom_button_add(row, "Before");
	atom_widget *anchor = atom_button_add(row, "Anchor");
	atom_widget *after = atom_button_add(row, "After");
	atom_widget *right_gap = atom_box_add(row, ATOM_HORIZONTAL);
	atom_box_padding_set(right_gap, 0);
	atom_expand(right_gap, 1, 1);
	atom_widget *right = atom_button_add(row, "R");

	CHECK(atom_box_center_on(row, anchor, right_gap, left_gap) == -1);
	CHECK(atom_box_center_on(row, anchor, left_gap, right_gap) == 0);
	atom_win_render(win);
	struct atom_rect r = atom_geometry(row);
	struct atom_rect a = atom_geometry(anchor);
	struct atom_rect b = atom_geometry(before);
	struct atom_rect c = atom_geometry(after);
	int spacing = (int)(4 * scale / 120);
	CHECK(atom_box_fits(row, r.w, true) == (width > 400));
	CHECK(atom_box_fits(row, r.w, false) == (width > 400));
	CHECK(!atom_box_fits(row, 1, false));
	atom_visible_set(row, false);
	CHECK(atom_box_fits(row, r.w, true) == (width > 400));
	atom_visible_set(row, true);
	CHECK(b.x + b.w + spacing == a.x);
	CHECK(a.x + a.w + spacing == c.x);
	CHECK(atom_geometry(left).x == r.x);
	if (width > 400) {
		struct atom_rect last = atom_geometry(right);
		int left_width = atom_geometry(left).w + b.w + 3 * spacing;
		int right_width = c.w + last.w + 3 * spacing;
		int sequential = left_width + a.w + right_width;
		int centered = 2 * left_width + a.w;
		CHECK(left_width > right_width);
		CHECK(atom_box_fits(row, sequential, false));
		CHECK(!atom_box_fits(row, sequential - 1, false));
		CHECK(!atom_box_fits(row, centered - 1, true));
		CHECK(atom_box_fits(row, centered, true));
		CHECK(last.x + last.w == r.x + r.w);
		int offset = 2 * (a.x - r.x) + a.w - r.w;
		CHECK(offset >= -1 && offset <= 1);
		CHECK(atom_box_center_on(row, NULL, NULL, NULL) == 0);
		atom_win_render(win);
		CHECK(atom_geometry(anchor).x != a.x);
	} else {
		CHECK(atom_geometry(left_gap).w == atom_geometry(right_gap).w);
	}
	atom_del(win);
	settle();
}

void atom__test_pointer_leave(atom_widget *root);

static void record_hover(atom_widget *win, bool inside, void *data)
{
	(void)win;
	unsigned *counts = data;
	counts[inside]++;
}

struct widget_hover_probe {
	unsigned enters, leaves;
	atom_widget *last;
};

static void record_widget_hover(atom_widget *win, atom_widget *hover, void *data)
{
	(void)win;
	struct widget_hover_probe *probe = data;
	if (hover != NULL) {
		probe->enters++;
		probe->last = hover;
	} else {
		probe->leaves++;
	}
}

static void test_surface_hover(void)
{
	atom_widget *win = atom_win_offscreen(200, 80, 150);
	atom_button_add(win, "First");
	atom_button_add(win, "Second");
	atom_win_render(win);
	unsigned counts[2] = {0};
	atom_win_hover_set(win, record_hover, counts);
	atom__test_pointer(win, 5, 5);
	atom__test_pointer(win, 100, 35);
	CHECK(counts[1] == 1 && counts[0] == 0);
	atom__test_pointer_leave(win);
	atom__test_pointer_leave(win);
	CHECK(counts[1] == 1 && counts[0] == 1);
	atom__test_pointer(win, 100, 35);
	CHECK(counts[1] == 2);
	atom_win_hover_set(win, NULL, NULL);
	atom__test_pointer_leave(win);
	CHECK(counts[0] == 1);
	atom_del(win);
}

static void test_widget_hover(void)
{
	atom_widget *win = atom_win_offscreen(200, 80, 150);
	atom_widget *first = atom_button_add(win, "First");
	atom_button_add(win, "Second");
	atom_win_render(win);
	struct widget_hover_probe probe = {0, 0, NULL};
	atom_win_widget_hover_set(win, record_widget_hover, &probe);
	atom__test_pointer(win, 20, 20);
	CHECK(probe.enters == 1 && probe.last == first);
	atom__test_pointer(win, 20, 55);
	CHECK(probe.enters == 2 && probe.last != first && probe.last != NULL);
	atom__test_pointer_leave(win);
	CHECK(probe.leaves == 1);
	atom_win_widget_hover_set(win, NULL, NULL);
	atom__test_pointer(win, 20, 20);
	CHECK(probe.enters == 2);
	atom_del(win);
}

/* Moving between a button and the containers around it redraws the button
 * only. A container redraws when the theme gives it a hover look. */
static void test_container_hover(void)
{
	struct atom_theme saved = *atom_theme_get(), theme = saved;
	atom_widget *win = atom_win_offscreen(400, 300, 120);
	struct atom_win *state = atom__win(win);
	atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
	atom_expand(box, 1, 1);
	atom_style(box, "plain-area");
	atom_widget *button = atom_button_add(box, "Row");
	atom_align(button, ATOM_START, ATOM_START);
	atom_win_render(win);
	struct atom_rect g = atom_geometry(button), b = atom_geometry(box);
	int x = g.x + g.w / 2, y = g.y + g.h / 2, below = b.y + b.h - 4;

	atom__test_pointer(win, x, below);
	CHECK(state->hover == box && atom_damage_empty(&state->damage));
	atom__test_pointer(win, x, y);
	CHECK(state->hover == button && !atom_damage_empty(&state->damage));
	atom_win_render(win);
	atom__test_pointer(win, x, below);
	const struct atom_rect *rects;
	int n = atom_damage_rects(&state->damage, &rects);
	CHECK(n == 1 && rects[0].h < g.h + 10 && rects[0].w < g.w + 10);
	atom_win_render(win);
	atom__test_pointer(win, 1, 1);
	CHECK(state->hover == win && atom_damage_empty(&state->damage));

	CHECK(atom_theme_load_string(&theme,
		"[style]\nbox.plain-area:hover.bg = #ff0000\n") == 0);
	atom_theme_set(&theme);
	atom_win_render(win);
	atom__test_pointer(win, x, below);
	CHECK(state->hover == box && !atom_damage_empty(&state->damage));
	atom_win_render(win);
	atom__test_pointer(win, 1, 1);
	CHECK(!atom_damage_empty(&state->damage));
	atom_theme_set(&saved);
	atom_del(win);
	settle();
}

struct canvas_probe {
	unsigned draws, motions, leaves, presses, releases, keys, scrolls;
	struct atom_rect area;
	int x, y;
	uint32_t key, cp, button;
	unsigned mods;
	double delta;
	enum atom_orient axis;
	bool use_scroll;
};

static void probe_draw(atom_widget *canvas, struct atom_surface *s,
	struct atom_rect area, void *data)
{
	struct canvas_probe *p = data;
	p->draws++;
	p->area = area;
	CHECK(s->clip.x >= area.x && s->clip.x + s->clip.w <= area.x + area.w);
	atom_draw_fill(s, area, atom_widget_color(canvas, "accent"));
	float line[] = { (float)area.x, (float)area.y,
		(float)(area.x + area.w), (float)(area.y + area.h) };
	CHECK(atom_draw_polyline(s, line, 2, (float)atom_widget_px(canvas, 2),
		atom_widget_color(canvas, "fg")) == 0);
	CHECK(atom_widget_font(canvas, ATOM_FONT_SANS, 12) != NULL);
}

static bool probe_input(atom_widget *canvas, const struct atom_canvas_input *in,
	void *data)
{
	(void)canvas;
	struct canvas_probe *p = data;
	switch (in->type) {
	case ATOM_CANVAS_MOTION: p->motions++; p->x = in->x; p->y = in->y; return true;
	case ATOM_CANVAS_LEAVE: p->leaves++; return true;
	case ATOM_CANVAS_PRESS:
		p->presses++;
		p->button = in->button;
		p->mods = in->mods;
		return true;
	case ATOM_CANVAS_RELEASE: p->releases++; p->button = in->button; return true;
	case ATOM_CANVAS_KEY:
		p->keys++;
		p->key = in->key;
		p->cp = in->cp;
		return in->key == ATOM_KEY_RIGHT || in->cp == '7';
	case ATOM_CANVAS_SCROLL:
		p->scrolls++;
		p->x = in->x;
		p->y = in->y;
		p->delta = in->delta;
		p->axis = in->axis;
		return p->use_scroll;
	}
	return false;
}

static void test_canvas(unsigned scale)
{
	struct canvas_probe probe = { 0 };
	atom_widget *win = atom_win_offscreen(200, 120, scale);
	atom_widget *col = atom_box_add(win, ATOM_VERTICAL);
	atom_widget *before = atom_button_add(col, "Before");
	atom_widget *canvas = atom_canvas_add(col, probe_draw, &probe);
	atom_min_size(canvas, 100, 40);
	const struct atom_surface *s = atom_win_render(win);
	struct atom_rect g = atom_geometry(canvas);
	CHECK(s != NULL && probe.draws == 1 && g.w >= atom_widget_px(canvas, 100) &&
		g.h == atom_widget_px(canvas, 40));
	CHECK(probe.area.x == g.x && probe.area.y == g.y && probe.area.w == g.w);
	/* The accent fill stays inside the canvas. */
	CHECK((s->px[(g.y + g.h - 2) * s->stride + g.x + 2] & 0xffffffu) == 0xe2b44a);
	CHECK((s->px[(g.y - 1) * s->stride + g.x + 2] & 0xffffffu) != 0xe2b44a);
	/* No redraw without a reason; atom_canvas_redraw gives one. */
	atom_win_render(win);
	CHECK(probe.draws == 1);
	atom_canvas_redraw(canvas);
	atom_win_render(win);
	CHECK(probe.draws == 2);

	/* Without an input callback the canvas ignores the pointer and
	 * cannot take focus. */
	hover_widget(canvas, scale);
	CHECK(probe.motions == 0);
	atom_focus(canvas);
	CHECK(!atom_focused(canvas));

	atom_canvas_input_set(canvas, probe_input, &probe);
	atom_win_render(win);
	hover_widget(canvas, scale);
	CHECK(probe.motions == 1 && probe.x == g.w / 2 && probe.y == g.h / 2);
	CHECK(atom__win(win)->wl.cursor_shape == ATOM_CURSOR_SHAPE_COL_RESIZE);
	atom__test_button(win, true);
	/* A drag outside keeps reporting to the canvas. */
	atom__test_pointer(win, 1, 1);
	CHECK(probe.presses == 1 && probe.motions == 2);
	atom__test_button(win, false);
	CHECK(probe.releases == 1);
	hover_widget(before, scale);
	CHECK(probe.leaves >= 1);

	/* Keyboard: focus comes by Tab, Right is used, Left is passed on. */
	atom_focus(before);
	tap(win, ATOM_KEY_TAB);
	CHECK(atom_focused(canvas));
	atom_win_render(win);
	unsigned draws = probe.draws;
	tap(win, ATOM_KEY_RIGHT);
	CHECK(probe.keys == 1 && probe.key == ATOM_KEY_RIGHT && atom_focused(canvas));
	/* A used key redraws only when the app asks. */
	atom_win_render(win);
	CHECK(probe.draws == draws);
	tap(win, ATOM_KEY_UP);
	CHECK(probe.keys == 2 && !atom_focused(canvas));

	/* A key reports the character it types. */
	atom_focus(canvas);
	tap(win, ATOM_KEY_7);
	CHECK(probe.key == ATOM_KEY_7 && probe.cp == '7');

	/* Right and middle buttons reach the canvas and hold the pointer;
	 * a second button during a drag goes to it too. */
	hover_widget(canvas, scale);
	unsigned presses = probe.presses, releases = probe.releases;
	atom__test_button_n(win, 0x111, true);
	CHECK(probe.presses == presses + 1 && probe.button == 0x111);
	atom__test_pointer(win, 1, 1);
	atom__test_button_n(win, 0x112, true);
	CHECK(probe.presses == presses + 2 && probe.button == 0x112);
	atom__test_button_n(win, 0x112, false);
	CHECK(probe.releases == releases + 1);
	CHECK(atom__win(win)->grab == canvas);
	atom__test_button_n(win, 0x111, false);
	CHECK(probe.releases == releases + 2 && atom__win(win)->grab == NULL);

	/* The wheel reaches the canvas at the pointer, in device pixels. */
	hover_widget(canvas, scale);
	probe.use_scroll = true;
	atom__test_axis(win, 0, 10, 120);
	CHECK(probe.scrolls == 1 && probe.axis == ATOM_VERTICAL &&
		probe.delta > 0 && probe.x == g.w / 2 && probe.y == g.h / 2);
	atom__test_axis(win, 1, -10, -120);
	CHECK(probe.scrolls == 2 && probe.axis == ATOM_HORIZONTAL &&
		probe.delta < 0);

	/* The app chooses the pointer shape. */
	atom_canvas_cursor_set(canvas, ATOM_CANVAS_CURSOR_GRAB);
	CHECK(atom__win(win)->wl.cursor_shape == ATOM_CURSOR_SHAPE_GRAB);
	atom_canvas_cursor_set(canvas, ATOM_CANVAS_CURSOR_CROSSHAIR);
	hover_widget(before, scale);
	hover_widget(canvas, scale);
	CHECK(atom__win(win)->wl.cursor_shape == ATOM_CURSOR_SHAPE_CROSSHAIR);

	atom_focus(before);
	atom_canvas_input_set(canvas, NULL, NULL);
	atom_focus(canvas);
	CHECK(!atom_focused(canvas));
	/* Without input, the right button does not reach it. */
	presses = probe.presses;
	hover_widget(canvas, scale);
	atom__test_button_n(win, 0x111, true);
	atom__test_button_n(win, 0x111, false);
	CHECK(probe.presses == presses);
	atom_del(win);
	settle();
}

static void test_entry_secret(void)
{
	atom_widget *win = atom_win_offscreen(320, 120, 120);
	atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
	atom_widget *plain = atom_entry_add(box);
	atom_widget *secret = atom_entry_add(box);
	atom_entry_secret_set(secret, true);

	CHECK(atom_entry_text_set(plain, "hunter2") == 0);
	CHECK(atom_entry_text_set(secret, "hunter2") == 0);
	CHECK(strcmp(atom_entry_text_get(secret), "hunter2") == 0);

	/* Rendering differs from plaintext (bullets instead of letters). */
	const struct atom_surface *s = atom_win_render(win);
	struct atom_rect rp = atom_geometry(plain), rs = atom_geometry(secret);
	CHECK(rp.w == rs.w && rp.h == rs.h);
	bool differs = false;
	for (int y = 0; y < rp.h && !differs; y++) {
		for (int x = 0; x < rp.w; x++) {
			if (s->px[(rp.y + y) * s->stride + (rp.x + x)] !=
			    s->px[(rs.y + y) * s->stride + (rs.x + x)]) {
				differs = true;
				break;
			}
		}
	}
	CHECK(differs);

	/* Secret mode disables undo (Ctrl+Z) and cut (Ctrl+X). */
	atom_focus(secret);
	CHECK(atom_entry_insert(secret, "!") == 0);
	CHECK(strcmp(atom_entry_text_get(secret), "hunter2!") == 0);
	atom__test_key(win, ATOM_KEY_LEFTCTRL, true);
	atom__test_key(win, ATOM_KEY_Z, true);
	atom__test_key(win, ATOM_KEY_Z, false);
	atom__test_key(win, ATOM_KEY_A, true);
	atom__test_key(win, ATOM_KEY_A, false);
	atom__test_key(win, ATOM_KEY_X, true);
	atom__test_key(win, ATOM_KEY_X, false);
	atom__test_key(win, ATOM_KEY_LEFTCTRL, false);
	CHECK(strcmp(atom_entry_text_get(secret), "hunter2!") == 0);

	/* Clearing and destroying must leave no residual text. */
	CHECK(atom_entry_text_set(secret, "") == 0);
	CHECK(strcmp(atom_entry_text_get(secret), "") == 0);
	atom_del(win);
	settle();
}

/* A window that reads its keymap and group from a display, as a real one. */
static void test_entry_session_keymap(void)
{
	int sv[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	struct atom_wl_display dpy;
	memset(&dpy, 0, sizeof(dpy));
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	const struct tam_keymap_spec spec = { .layouts = "us,de",
		.options = "compose:menu,compose:caps" };
	CHECK(tam_keymap_compile(&dpy.keymap, &spec, NULL) == TAM_KEYMAP_OK);

	atom_widget *win = atom_win_offscreen(320, 120, 120);
	atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
	atom_widget *field = atom_entry_add(box);
	atom_widget *secret = atom_entry_add(box);
	atom_entry_secret_set(secret, true);
	atom__win(win)->wl.dpy = &dpy;
	atom_focus(field);

	/* Menu ' e, with no input method, gives one é; so does Caps as Compose. */
	tap(win, ATOM_KEY_COMPOSE);
	tap(win, ATOM_KEY_APOSTROPHE);
	tap(win, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "é") == 0);
	tap(win, ATOM_KEY_CAPSLOCK);
	tap(win, ATOM_KEY_APOSTROPHE);
	tap(win, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "éé") == 0);

	/* A group change takes effect and drops a pending accent. */
	CHECK(atom_entry_text_set(field, "") == 0);
	tap(win, ATOM_KEY_COMPOSE);
	tap(win, ATOM_KEY_APOSTROPHE);
	dpy.group = 1;
	tap(win, ATOM_KEY_Y);
	CHECK(strcmp(atom_entry_text_get(field), "z") == 0);
	tap(win, ATOM_KEY_EQUAL); /* German dead acute */
	dpy.group = 0;
	tap(win, ATOM_KEY_E);
	CHECK(strcmp(atom_entry_text_get(field), "ze") == 0);

	/* Shortcuts keep their positions: Ctrl+Z undoes on the German group. */
	dpy.group = 1;
	atom__test_key(win, ATOM_KEY_LEFTCTRL, true);
	tap(win, ATOM_KEY_Z);
	atom__test_key(win, ATOM_KEY_LEFTCTRL, false);
	CHECK(strcmp(atom_entry_text_get(field), "z") == 0);

	/* A password entry sends the input method no surrounding text. */
	dpy.text_input = object(&dpy, &tam_wire_zwp_text_input_v3_interface, &dpy);
	dpy.ti_focus = &atom__win(win)->wl;
	atom__win(win)->keyboard_inside = true;
	CHECK(atom_win_render(win) != NULL);
	CHECK(atom_wl_display_flush(&dpy) == 0);
	atom__entry_ime_sync(field);
	CHECK(dpy.ti_enabled && tam_wire_wants_write(dpy.wire));
	atom_focus(secret);
	CHECK(atom_entry_text_set(secret, "hunter2") == 0);
	CHECK(atom_wl_display_flush(&dpy) == 0);
	atom__entry_ime_sync(secret);
	CHECK(!dpy.ti_enabled);
	CHECK(atom_wl_display_flush(&dpy) == 0);
	atom__entry_ime_sync(secret);
	CHECK(!tam_wire_wants_write(dpy.wire));
	atom__entry_ime_batch(secret, 0, 0, "x", NULL, 0);
	CHECK(strcmp(atom_entry_text_get(secret), "hunter2") == 0);

	atom__win(win)->wl.dpy = NULL;
	atom_del(win);
	settle();
	tam_wire_destroy(dpy.wire);
	close(sv[1]);
}

struct panel_header_state {
	int closed;
	atom_widget *destroy_win;
};

static void on_panel_header_close(atom_widget *w, void *data)
{
	(void)w;
	struct panel_header_state *st = data;
	st->closed++;
	if (st->destroy_win != NULL) {
		atom_widget *win = st->destroy_win;
		st->destroy_win = NULL;
		atom_del(win);
	}
}

static bool rect_pixels_differ(const struct atom_surface *s, struct atom_rect r,
	const uint32_t *before)
{
	for (int y = 0; y < r.h; y++)
		for (int x = 0; x < r.w; x++)
			if (s->px[(r.y + y) * s->stride + (r.x + x)] !=
			    before[y * r.w + x])
				return true;
	return false;
}

static void copy_rect_pixels(const struct atom_surface *s, struct atom_rect r,
	uint32_t *out)
{
	for (int y = 0; y < r.h; y++)
		for (int x = 0; x < r.w; x++)
			out[y * r.w + x] = s->px[(r.y + y) * s->stride + (r.x + x)];
}

static void test_panel_header(unsigned scale120)
{
	struct panel_header_state st = { 0 };
	atom_widget *win = atom_win_offscreen(300, 140, scale120);
	atom_widget *body = atom_box_add(win, ATOM_VERTICAL);
	atom_box_padding_set(body, 8);
	atom_expand(body, 1, 1);

	atom_widget *slot = atom_panel_header_add(body, on_panel_header_close, &st);
	CHECK(slot != NULL);
	atom_widget *title = atom_label_add(slot, "Panel Title");
	atom_expand(title, 1, 0);
	atom_widget *other = atom_button_add(body, "Other");

	const struct atom_surface *s = atom_win_render(win);
	atom_widget *close_btn = atom_panel_header_close_get(slot);
	CHECK(close_btn != NULL && atom_panel_header_close_get(other) == NULL);

	struct atom_rect rb = atom_geometry(body);
	struct atom_rect rs = atom_geometry(slot);
	struct atom_rect rc = atom_geometry(close_btn);
	int expected_px = (28 * (int)scale120 + 60) / 120;
	CHECK(rc.w == expected_px && rc.h == expected_px);
	CHECK(rc.x >= rs.x + rs.w);
	CHECK(rc.x + rc.w <= rb.x + rb.w);
	CHECK(close_btn->tooltip != NULL && strcmp(close_btn->tooltip, "Close") == 0);
	CHECK(close_btn->cls->cursor != NULL &&
		close_btn->cls->cursor(close_btn) == ATOM_CURSOR_SHAPE_POINTER);

	/* Capture idle close-button pixels, then check hover and focus change them. */
	uint32_t *idle_px = malloc((size_t)rc.w * (size_t)rc.h * sizeof(*idle_px));
	CHECK(idle_px != NULL);
	copy_rect_pixels(s, rc, idle_px);

	double cx = (rc.x + rc.w * 0.5) * 120.0 / (double)scale120;
	double cy = (rc.y + rc.h * 0.5) * 120.0 / (double)scale120;
	atom__test_pointer(win, cx, cy);
	s = atom_win_render(win);
	CHECK(rect_pixels_differ(s, rc, idle_px));

	/* Secondary (right/middle) clicks on X and primary presses elsewhere
	 * must not close the panel. */
	atom__test_button_n(win, 0x111u, true);
	atom__test_button_n(win, 0x111u, false);
	atom__test_middle(win);
	CHECK(st.closed == 0);

	struct atom_rect ro = atom_geometry(other);
	atom__test_pointer(win, (ro.x + ro.w * 0.5) * 120.0 / (double)scale120,
		(ro.y + ro.h * 0.5) * 120.0 / (double)scale120);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(st.closed == 0);

	/* Tab focus onto close button draws focus highlight and activates on Enter/Space. */
	atom_focus(other);
	atom__test_key(win, ATOM_KEY_TAB, true);
	atom__test_key(win, ATOM_KEY_TAB, false);
	CHECK(atom_focused(close_btn));
	s = atom_win_render(win);
	CHECK(rect_pixels_differ(s, rc, idle_px));
	free(idle_px);

	atom__test_key(win, ATOM_KEY_ENTER, true);
	atom__test_key(win, ATOM_KEY_ENTER, false);
	CHECK(st.closed == 1);

	atom__test_key(win, ATOM_KEY_SPACE, true);
	atom__test_key(win, ATOM_KEY_SPACE, false);
	CHECK(st.closed == 2);

	/* Primary press activates immediately on press, even when the callback
	 * destroys the panel synchronously. */
	st.destroy_win = win;
	atom__test_pointer(win, cx, cy);
	atom__test_button(win, true);
	CHECK(st.closed == 3 && st.destroy_win == NULL);
	atom__test_button(win, false);
	settle();

	/* Keyboard activation destroying the panel synchronously is also safe. */
	st.closed = 0;
	atom_widget *win2 = atom_win_offscreen(240, 100, scale120);
	atom_widget *slot2 = atom_panel_header_add(win2, on_panel_header_close, &st);
	CHECK(slot2 != NULL);
	atom_win_render(win2);
	atom_widget *close2 = atom_parent(slot2)->last;
	st.destroy_win = win2;
	atom_focus(close2);
	atom__test_key(win2, ATOM_KEY_ENTER, true);
	CHECK(st.closed == 1 && st.destroy_win == NULL);
	atom__test_key(win2, ATOM_KEY_ENTER, false);
	settle();
}

struct win_header_state {
	int closed;
	bool refuse;
};

static void on_win_header_close(atom_widget *win, void *data)
{
	struct win_header_state *st = data;
	st->closed++;
	if (!st->refuse)
		atom_del(win);
}

static void press_middle_of(atom_widget *win, atom_widget *w, unsigned scale120)
{
	struct atom_rect r = atom_geometry(w);
	atom__test_pointer(win, (r.x + r.w * 0.5) * 120.0 / (double)scale120,
		(r.y + r.h * 0.5) * 120.0 / (double)scale120);
	atom__test_button(win, true);
	atom__test_button(win, false);
}

static void test_win_header(unsigned scale120)
{
	struct win_header_state st = { .refuse = true };
	atom_widget *win = atom_win_offscreen(400, 200, scale120);
	atom_style(win, "flush");
	atom_widget *body = atom_box_add(win, ATOM_VERTICAL);
	atom_box_padding_set(body, 0);
	atom_expand(body, 1, 1);
	atom_widget *header = atom_win_header_add(body, "tam-test", "1.2.3");
	atom_widget *button = atom_button_add(body, "Only");
	CHECK(header != NULL && atom_on(win, ATOM_CLOSE, on_win_header_close, &st) == 0);
	atom_win_render(win);
	int width = (400 * (int)scale120 + 60) / 120;
	int px = (28 * (int)scale120 + 60) / 120;
	struct atom_rect r = atom_geometry(header);
	atom_widget *x = atom_win_header_close_get(header);
	struct atom_rect rx = atom_geometry(x);
	CHECK(r.x == 0 && r.y == 0 && r.w == width && r.h >= px);
	CHECK(rx.w == px && rx.h == px && rx.x + rx.w <= width && width - rx.x < 2 * px);
	/* The name and version stand next to the X, at the right. */
	atom_widget *number = x->prev, *label = number->prev;
	CHECK(strcmp(atom_label_text_get(label), "tam-test") == 0);
	CHECK(strcmp(atom_label_text_get(number), "v1.2.3") == 0);
	struct atom_rect rn = atom_geometry(number), rl = atom_geometry(label);
	CHECK(rl.x > width / 2 && rn.x >= rl.x + rl.w && rx.x >= rn.x + rn.w &&
		rx.x - rn.x - rn.w < px / 2);
	CHECK(atom_win_header_close_get(body) == NULL);

	/* The longest subject never moves the X, or pushes it out. */
	CHECK(strcmp(atom_win_header_subject_get(header), "") == 0);
	char name[600];
	memset(name, 'w', sizeof name - 1);
	name[sizeof name - 1] = '\0';
	atom_win_header_subject_set(header, name);
	atom_win_render(win);
	CHECK(strcmp(atom_win_header_subject_get(header), name) == 0);
	struct atom_rect now = atom_geometry(x);
	CHECK(now.x == rx.x && now.y == rx.y && now.w == rx.w);
	now = atom_geometry(label);
	CHECK(now.x == rl.x && now.w == rl.w);
	atom_win_header_subject_set(header, NULL);
	CHECK(strcmp(atom_win_header_subject_get(header), "") == 0);

	/* The keyboard passes by the X. */
	atom_focus(button);
	atom__test_key(win, ATOM_KEY_TAB, true);
	atom__test_key(win, ATOM_KEY_TAB, false);
	CHECK(atom_focused(button) && !atom_focused(x));

	/* It asks, as the compositor does: a window may stay. */
	press_middle_of(win, x, scale120);
	CHECK(st.closed == 1 && atom_focused(button));
	atom__test_button_n(win, 0x111u, true);
	atom__test_button_n(win, 0x111u, false);
	CHECK(st.closed == 1);
	st.refuse = false;
	press_middle_of(win, x, scale120);
	CHECK(st.closed == 2);
	settle();
}

static void test_navigation_rows(void)
{
	atom_widget *win = atom_win_offscreen(180, 400, 150);
	atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
	atom_widget *first = atom_button_add(box, "A heading that needs several lines to fit");
	atom_widget *next = atom_button_add(box, "Next");
	atom_style(first, "nav");
	atom_style(next, "current");
	atom_win_render(win);
	struct atom_rect a = atom_geometry(first), b = atom_geometry(next);
	CHECK(a.h > b.h && a.y + a.h <= b.y);
	atom_del(win);
}

int main(int argc, char **argv)
{
	if (argc == 2 && strcmp(argv[1], "--headless-popups") == 0)
		return probe_popups();
	CHECK(atom_init() == 0);
	test_navigation_rows();
	/* The tests use their own theme so a user's file cannot change them. */
	struct atom_theme t;
	atom_theme_defaults(&t);
	atom_theme_set(&t);
	CHECK(atom_font_find(ATOM_FONT_SANS) != NULL);
	test_wait_for_buffer();
	test_close_pending_window();
	test_display_closed();
	test_display_after();
	test_surface_click();
	test_list();
	test_scroll();
	test_label_clip(120);
	test_label_clip(150);
	test_nested_scroll();
	test_table();
	test_styles(120);
	test_styles(150);
	test_capture_ui();
	test_divider_cursor(ATOM_HORIZONTAL, ATOM_CURSOR_SHAPE_COL_RESIZE);
	test_divider_cursor(ATOM_VERTICAL, ATOM_CURSOR_SHAPE_ROW_RESIZE);
	test_canvas(120);
	test_canvas(150);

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

	/* A wrapped label in a wide column wraps at its capped natural width,
	 * so the column must reserve the full wrapped height, not one line. */
	atom_widget *win_wide = atom_win_offscreen(960, 400, 120);
	atom_widget *col_wide = atom_box_add(win_wide, ATOM_VERTICAL);
	atom_widget *wide_para = atom_label_add(col_wide,
		"Ctrl+E lists every action and function by name. Meta keys belong "
		"to the desktop and are never used here.");
	atom_label_wrap_set(wide_para, true);
	atom_win_render(win_wide);
	struct atom_rect rw = atom_geometry(wide_para);
	int wmin = 0, wnat = 0;
	atom__measure(wide_para, ATOM_VERTICAL, rw.w, &wmin, &wnat);
	CHECK(rw.w <= 500 && rw.h == wnat && rw.h >= 2 * 14);
	atom_del(win_wide);
	settle();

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

	test_keyboard_scroller(120);
	test_keyboard_scroller(150);
	test_unconfigured_reveal(120);
	test_unconfigured_reveal(150);
	test_scroll_drag_without_layout(120);
	test_scroll_drag_without_layout(150);
	test_scroll_sticky_hover(120);
	test_scroll_sticky_hover(150);
	test_navigation();
	test_surface_hover();
	test_widget_hover();
	test_container_hover();
	test_repeat();
	test_entry(120);
	test_entry(150);
	test_entry_paste();
	test_entry_dead_key_enter();
	test_entry_dead_key_cancel();
	test_entry_insert();
	test_entry_secret();
	test_entry_session_keymap();
	test_transients(120);
	test_transients(150);
	test_centered_row(801, 120);
	test_centered_row(801, 150);
	test_centered_row(190, 120);
	test_centered_row(190, 150);
	test_panel_header(120);
	test_panel_header(150);
	test_win_header(120);
	test_win_header(180);
	CHECK(strcmp(atom_version(), ATOM_VERSION_STRING) == 0);
	atom_shutdown();
	CHECK_DONE("test_ui");
}
