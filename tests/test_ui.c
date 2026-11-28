/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Widgets on an offscreen window: layout, drawing, signals, pointer and
 * keyboard input (fed as the compositor would), focus order, and
 * deletion (ASan's leak check covers the frees in make sanitize). */
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "check.h"
#include "atom/atom.h"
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

static int receive_request(struct atom_wire *server, struct atom_wl_display *dpy,
	uint32_t offer, bool primary)
{
	CHECK(atom_wl_display_flush(dpy) == 0);
	CHECK(atom_wire_read(server) > 0);
	struct atom_wire_event event;
	if (atom_wire_next(server, &event) != 1) {
		CHECK(false);
		return -1;
	}
	CHECK(event.object == offer && event.opcode == (primary ? 0 : 1));
	CHECK(strcmp(atom_ev_str(&event), "text/plain") == 0);
	return atom_ev_fd(&event);
}

static void test_entry_paste(void)
{
	int sockets[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) != 0) {
		CHECK(false);
		return;
	}
	struct atom_wire server;
	atom_wire_init(&server, sockets[1]);
	struct atom_wl_display dpy = {0};
	atom_wire_init(&dpy.wire, sockets[0]);
	dpy.clip_offer = ATOM_WIRE_SERVER_ID_START;
	dpy.prim_offer = dpy.clip_offer + 1;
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
	atom_wire_close(&server);
	atom_wire_close(&dpy.wire);
}

int main(void)
{
	CHECK(atom_init() == 0);
	/* The tests use their own theme so a user's file cannot change them. */
	struct atom_theme t;
	atom_theme_defaults(&t);
	atom_theme_set(&t);
	CHECK(atom_font_find(ATOM_FONT_SANS) != NULL);
	test_list();
	test_scroll();
	test_nested_scroll();
	test_table();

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
	test_entry(120);
	test_entry(150);
	test_entry_paste();
	CHECK(strcmp(atom_version(), ATOM_VERSION_STRING) == 0);
	atom_shutdown();
	CHECK_DONE("test_ui");
}
