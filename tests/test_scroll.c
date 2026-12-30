/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Scrolling lists and scrollers move their pixels (src/ui/win.c, list.c,
 * scroller.c). After any input, the frame must equal a full redraw of the
 * same window.
 *
 *   test_scroll                 the named cases, then short random runs
 *   test_scroll --soak          long random runs (make soak)
 *   test_scroll NAME            only the cases with NAME in their name
 *   test_scroll --list          the case names
 *   test_scroll --frames N      frames in each random run
 *   test_scroll --jobs N        cases at once (default: processors, up to 8)
 *
 * Each case runs in its own process and prints its line when it ends. It
 * stops at its first bad frame and prints the input that led there, where
 * the pixels differ and the command that repeats it.
 *
 * Most frames go through the window's own two-buffer path, with this file
 * standing in for the compositor: it picks the buffer, and copies to its
 * screen only what the window reports as damaged. */
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <tam_wire.h>
#include <tam_wire_protocol.h>
#include <time.h>
#include <unistd.h>

#include "check.h"
#include "atom/atom.h"
#include "win.h"

/* Test hooks. */
void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_button(atom_widget *root, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);
void atom__test_axis(atom_widget *root, uint32_t axis, double value, int32_t v120);

enum { UP_DOWN = 0, SIDEWAYS = 1 };   /* wheel axes */
enum { SURFACE = 2, DAMAGE_BUFFER = 9 };
enum { NOTES = 24, QUICK_FRAMES = 150, SOAK_FRAMES = 1500, JOBS_MAX = 8 };

static const unsigned scales[] = { 120, 150, 210, 240 };

struct scene {
	const char *name;             /* the case */
	unsigned scale120;
	bool live;                    /* two buffers, else offscreen */
	atom_widget *win, *top, *drop;
	atom_widget *list;            /* the list scene */
	atom_widget *outer, *inner, *wide, *edit;  /* the scroller scene */
	struct atom_buffer bufs[2];
	uint32_t *screen;             /* what the compositor shows */
	uint32_t *copy;               /* an offscreen frame */
	int newest;                   /* the buffer drawn last */
	int frame;
	unsigned moved;               /* frames that moved pixels */
	bool bad;
	char notes[NOTES][80];        /* the latest input */
	unsigned nnotes;
};

static struct atom_wl_display display; /* only collects requests */
static unsigned char requests[16384];
static size_t requests_len;

/* A socket that keeps what is written to it. */
static long keep(int fd, const void *buf, size_t len, const int *fds, size_t nfds,
	void *ctx, int *error)
{
	(void)fd, (void)fds, (void)nfds, (void)ctx;
	if (len > sizeof(requests) - requests_len) {
		*error = ENOBUFS;
		return -1;
	}
	memcpy(requests + requests_len, buf, len);
	requests_len += len;
	return (long)len;
}

static long nothing(int fd, void *buf, size_t cap, int *fds, size_t fds_cap,
	size_t *nfds, bool *truncated, void *ctx, int *error)
{
	(void)fd, (void)buf, (void)cap, (void)fds, (void)fds_cap, (void)ctx;
	*nfds = 0;
	*truncated = false;
	*error = EAGAIN;
	return -1;
}

static double now_ms(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

/* Remember one input, for the report. */
__attribute__((format(printf, 2, 3)))
static void note(struct scene *s, const char *fmt, ...)
{
	char *line = s->notes[s->nnotes++ % NOTES];
	int n = snprintf(line, sizeof(s->notes[0]), "frame %d: ", s->frame);
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(line + n, sizeof(s->notes[0]) - (size_t)n, fmt, ap);
	va_end(ap);
}

/* ---- input ---- */

static void wheel(struct scene *s, uint32_t axis, int value)
{
	note(s, "wheel %s %d", axis == UP_DOWN ? "down" : "right", value);
	atom__test_axis(s->win, axis, value, 0);
}

static void key(struct scene *s, uint32_t code)
{
	note(s, "key %u (atom/evdev.h)", code);
	atom__test_key(s->win, code, true);
}

static void point(struct scene *s, double x, double y)
{
	note(s, "pointer to %.1f, %.1f", x, y);
	atom__test_pointer(s->win, x, y);
}

static void point_at(struct scene *s, atom_widget *w)
{
	struct atom_rect r = atom_geometry(w);
	double scale = s->scale120 / 120.0;
	point(s, (r.x + r.w / 2) / scale, (r.y + r.h / 2) / scale);
}

static void button(struct scene *s, bool pressed)
{
	note(s, "button %s", pressed ? "down" : "up");
	atom__test_button(s->win, pressed);
}

static void focus(struct scene *s, atom_widget *w, const char *name)
{
	note(s, "focus %s", name);
	atom_focus(w);
}

static void damage(struct scene *s, atom_widget *w, const char *name)
{
	note(s, "redraw %s", name);
	atom__damage(w);
}

static void open_dropdown(struct scene *s)
{
	note(s, "open the dropdown");
	atom__test_dropdown_open(s->drop);
}

/* ---- frames ---- */

static bool equal(struct scene *s, const char *what, const uint32_t *got,
	const uint32_t *want)
{
	const struct atom_win *win = atom__win(s->win);
	int w = win->w, h = win->h;
	if (memcmp(got, want, (size_t)w * (size_t)h * sizeof(*got)) == 0)
		return true;
	int x0 = w, y0 = h, x1 = -1, y1 = -1, n = 0;
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++) {
			if (got[y * w + x] == want[y * w + x])
				continue;
			n++;
			x0 = x < x0 ? x : x0;
			x1 = x > x1 ? x : x1;
			y0 = y < y0 ? y : y0;
			y1 = y > y1 ? y : y1;
		}
	/* One write, so that reports from other cases do not mix in. */
	char text[NOTES * 100 + 600];
	size_t len = (size_t)snprintf(text, sizeof(text),
		"FAILED %s, scale %u, frame %d: %s differs from a full redraw\n"
		"  %d of %dx%d pixels, x %d to %d, y %d to %d\n"
		"  input, newest last:\n", s->name, s->scale120, s->frame,
		what, n, w, h, x0, x1, y0, y1);
	unsigned first = s->nnotes > NOTES ? s->nnotes - NOTES : 0;
	for (unsigned i = first; i < s->nnotes; i++)
		len += (size_t)snprintf(text + len, sizeof(text) - len,
			"    %s\n", s->notes[i % NOTES]);
	fflush(stdout);
	if (write(STDOUT_FILENO, text, len) < 0)
		perror("test_scroll");
	return false;
}

/* The compositor: take from the buffer only what the window says changed. */
static void show(struct scene *s, const struct atom_buffer *b)
{
	struct atom_rect all = { 0, 0, b->width, b->height };
	if (tam_wire_flush(display.wire, NULL) != 0)
		s->bad = true;
	for (size_t at = 0; at + 8 <= requests_len; ) {
		uint32_t m[6];
		memcpy(m, requests + at, 8);
		size_t size = m[1] >> 16;
		if (m[0] == SURFACE && (m[1] & 0xffff) == DAMAGE_BUFFER) {
			memcpy(m, requests + at, sizeof(m));
			struct atom_rect r = atom_rect_intersect(all,
				(struct atom_rect){ (int)m[2], (int)m[3],
					(int)m[4], (int)m[5] });
			for (int y = r.y; y < r.y + r.h; y++)
				memcpy(s->screen + y * b->width + r.x,
					b->pixels + y * b->width + r.x,
					(size_t)r.w * sizeof(uint32_t));
		}
		at += size;
	}
}

/* Draw what is pending as a window on a compositor does. */
static void draw_live(struct scene *s)
{
	/* The compositor hands back either buffer, often the same one. */
	static const char order[] = "ABAAABABBAAB";
	int idx = order[s->frame % 12] - 'A';
	struct atom_win *win = atom__win(s->win);
	const struct tam_wire_io_ops ops = { .sendmsg = keep, .recvmsg = nothing };
	requests_len = 0;
	tam_wire_destroy(display.wire);
	display.wire = tam_wire_create_with(-1, TAM_WIRE_CLIENT, &ops, NULL, NULL);
	if (tam_wire_object_new(display.wire, &tam_wire_surface_interface, 6, NULL,
			NULL) != SURFACE)
		s->bad = true;
	win->offscreen = false;
	win->wl.dpy = &display;
	win->wl.surface = SURFACE;
	for (int i = 0; i < 2; i++) {
		win->wl.bufs[i] = s->bufs[i];
		win->wl.bufs[i].busy = i != idx;
	}
	atom__win_update(s->win);
	if (win->wl.bufs[idx].busy) {  /* not when nothing changed */
		s->newest = idx;
		show(s, &win->wl.bufs[idx]);
	}
	memset(&win->wl, 0, sizeof(win->wl));
	win->offscreen = true;
}

/* Draw the pending frame, then everything again, and compare. */
static bool frame(struct scene *s)
{
	if (s->bad)
		return false;
	struct atom_win *win = atom__win(s->win);
	size_t size = (size_t)win->w * (size_t)win->h * sizeof(uint32_t);
	bool moves = win->shift_widget != NULL;
	if (s->live)
		draw_live(s);
	else
		memcpy(s->copy, atom_win_render(s->win)->px, size);
	s->moved += moves;
	atom__damage(s->win);
	const uint32_t *want = atom_win_render(s->win)->px;
	if (s->live) {
		static const char *const names[] = { "buffer A", "buffer B" };
		s->bad = !equal(s, names[s->newest], s->bufs[s->newest].pixels,
				want) ||
			!equal(s, "the screen (damage not reported)",
				s->screen, want);
	} else {
		s->bad = !equal(s, "the offscreen frame", s->copy, want);
	}
	s->frame++;
	return !s->bad;
}

/* ---- scenes ---- */

static void build_row(atom_widget *row, void *data)
{
	(void)data;
	atom_widget *name = atom_label_add(row, "");
	atom_expand(name, 1, 0);
	atom_data_set(row, name);
	atom_button_add(row, "Edit");
}

static void fill_row(atom_widget *row, size_t index, void *data)
{
	(void)data;
	char text[64];
	snprintf(text, sizeof(text), "Row %zu %.*s", index, (int)(index % 9),
		"gjpqy|WM.");
	atom_label_text_set(atom_data_get(row), text);
}

static void open_window(struct scene *s, int w, int h)
{
	s->win = atom_win_offscreen(w, h, s->scale120);
	s->top = atom_button_add(s->win, "Above");
}

/* Lay out, and draw the first frame. */
static void first_frame(struct scene *s)
{
	const struct atom_win *win = atom__win(s->win);
	size_t n = (size_t)win->w * (size_t)win->h;
	s->screen = calloc(n, sizeof(uint32_t));
	s->copy = calloc(n, sizeof(uint32_t));
	for (int i = 0; i < 2; i++)
		s->bufs[i] = (struct atom_buffer){ .id = 10 + (uint32_t)i,
			.pixels = calloc(n, sizeof(uint32_t)), .width = win->w,
			.height = win->h, .gen = 1 + (unsigned)i };
	frame(s);
}

static void close_window(struct scene *s)
{
	atom_del(s->win);
	free(s->screen);
	free(s->copy);
	free(s->bufs[0].pixels);
	free(s->bufs[1].pixels);
}

static void list_scene(struct scene *s)
{
	static const char *const choices[] = { "One", "Two", "Three", "Four" };
	open_window(s, 360, 420);
	s->list = atom_list_add(s->win, 27, build_row, fill_row, NULL);
	atom_expand(s->list, 1, 1);
	s->drop = atom_dropdown_add(s->win, choices, 4);
	CHECK(atom_list_count_set(s->list, 200) == 0);
	first_frame(s);
}

/* A card with no padding has its rounded corners in the view. */
static atom_widget *card_add(atom_widget *parent, bool padded)
{
	atom_widget *card = atom_box_add(parent, ATOM_VERTICAL);
	atom_style(card, "card");
	if (!padded)
		atom_box_padding_set(card, 0);
	return card;
}

/* Returns the first card's button. */
static atom_widget *fill_content(atom_widget *column, int rows)
{
	atom_widget *first = NULL;
	for (int i = 0; i < rows; i++) {
		atom_widget *card = card_add(column, true);
		char text[128];
		snprintf(text, sizeof(text), "Card %d gjpqy|WM. and a line long "
			"enough to scroll sideways %.*s", i, i % 9, "........");
		atom_label_text_set(atom_label_add(card, ""), text);
		atom_widget *edit = atom_button_add(card, "Edit");
		first = first == NULL ? edit : first;
	}
	return first;
}

/* Scrollers moving each way, one of them nested. */
static void scroller_scene(struct scene *s, bool padded)
{
	open_window(s, 360, 480);
	atom_widget *card = card_add(s->win, padded);
	atom_expand(card, 1, 1);
	s->outer = atom_scroller_add(card);
	atom_expand(s->outer, 1, 1);
	atom_scroller_keyboard_set(s->outer, true);
	atom_widget *column = atom_box_add(s->outer, ATOM_VERTICAL);
	s->edit = fill_content(column, 3);
	s->inner = atom_scroller_add(card_add(column, padded));
	atom_min_size(s->inner, 0, 150);
	atom_scroller_policy_set(s->inner, ATOM_SCROLL_AUTO, ATOM_SCROLL_AUTO);
	atom_scroller_keyboard_set(s->inner, true);
	fill_content(atom_box_add(s->inner, ATOM_VERTICAL), 8);
	fill_content(column, 6);
	s->wide = atom_scroller_add(card_add(s->win, padded));
	atom_scroller_policy_set(s->wide, ATOM_SCROLL_AUTO, ATOM_SCROLL_OFF);
	atom_scroller_keyboard_set(s->wide, true);
	atom_widget *row = atom_box_add(s->wide, ATOM_HORIZONTAL);
	for (int i = 0; i < 12; i++)
		atom_button_add(row, i % 2 ? "Sideways" : "Along");
	first_frame(s);
}

/* A scroller straight inside another, with no card between: only the
 * window paints what is behind it. */
static void bare_scene(struct scene *s)
{
	open_window(s, 360, 480);
	s->outer = atom_scroller_add(s->win);
	atom_expand(s->outer, 1, 1);
	atom_widget *column = atom_box_add(s->outer, ATOM_VERTICAL);
	s->inner = atom_scroller_add(column);
	atom_min_size(s->inner, 0, 200);
	fill_content(atom_box_add(s->inner, ATOM_VERTICAL), 8);
	fill_content(column, 6);
	first_frame(s);
}

/* ---- named cases: one rule each ---- */

/* Put the pointer over w and draw what hovering changes: a view with a
 * redraw waiting in it does not move its pixels. */
static void hover(struct scene *s, atom_widget *w)
{
	point_at(s, w);
	frame(s);
}

/* Six frames one way, then six back. */
static void there_and_back(struct scene *s, uint32_t axis, int step)
{
	for (int i = 0; i < 12; i++) {
		wheel(s, axis, i < 6 ? step : -step);
		frame(s);
	}
}

static void list_wheel(struct scene *s)
{
	hover(s, s->list);
	there_and_back(s, UP_DOWN, 17);
}

static void list_focus_ring(struct scene *s)
{
	hover(s, s->list);
	focus(s, s->list, "the list");
	key(s, ATOM_KEY_DOWN);
	frame(s);
	there_and_back(s, UP_DOWN, 11);
}

static void list_steps_add_up(struct scene *s)
{
	hover(s, s->list);
	focus(s, s->list, "the list");
	frame(s);
	for (int i = 0; i < 8; i++) {
		wheel(s, UP_DOWN, 9);
		wheel(s, UP_DOWN, 14);
		frame(s);
	}
}

static void list_steps_reverse(struct scene *s)
{
	hover(s, s->list);
	wheel(s, UP_DOWN, 200);
	frame(s);
	for (int i = 0; i < 6; i++) {
		wheel(s, UP_DOWN, 30);
		wheel(s, UP_DOWN, -12);
		frame(s);
	}
}

static void list_selection(struct scene *s)
{
	focus(s, s->list, "the list");
	for (int i = 0; i < 24; i++) {
		key(s, ATOM_KEY_DOWN);
		frame(s);
	}
	key(s, ATOM_KEY_END);
	frame(s);
	key(s, ATOM_KEY_PAGEUP);
	frame(s);
}

static void list_hovered_button(struct scene *s)
{
	struct atom_rect r = atom_geometry(s->list);
	double scale = s->scale120 / 120.0;
	point(s, (r.x + r.w) / scale - 40, (r.y + r.h / 2) / scale);
	frame(s);
	there_and_back(s, UP_DOWN, 13);
}

/* Other frames in between, so each buffer misses some that moved. */
static void list_other_frames(struct scene *s)
{
	hover(s, s->list);
	for (int i = 0; i < 16; i++) {
		if (i % 3 == 0)
			damage(s, s->top, "the top button");
		else
			wheel(s, UP_DOWN, 13);
		frame(s);
	}
}

static void list_under_popup(struct scene *s)
{
	hover(s, s->list);
	for (int i = 0; i < 4; i++) {
		wheel(s, UP_DOWN, 20);
		open_dropdown(s);
		frame(s);
		/* The wheel would go to the popup. */
		for (int j = 0; j < 3; j++) {
			size_t row = 30 + (size_t)(i * 3 + j);
			note(s, "select row %zu", row);
			atom_list_selected_set(s->list, row);
			frame(s);
		}
		key(s, ATOM_KEY_ESC);
		wheel(s, UP_DOWN, 20);
		frame(s);
	}
}

static void scroller_wheel(struct scene *s)
{
	point(s, 180, 80);
	frame(s);
	there_and_back(s, UP_DOWN, 8);
}

static void scroller_focus_ring(struct scene *s)
{
	point(s, 180, 80);
	focus(s, s->outer, "the outer scroller");
	key(s, ATOM_KEY_DOWN);
	frame(s);
	there_and_back(s, UP_DOWN, 8);
}

static void sideways_focus_ring(struct scene *s)
{
	point_at(s, s->wide);
	focus(s, s->wide, "the wide scroller");
	key(s, ATOM_KEY_RIGHT);
	frame(s);
	there_and_back(s, SIDEWAYS, 15);
}

/* The inner scroller, brought into the outer one's view. */
static void show_inner(struct scene *s)
{
	focus(s, s->inner, "the inner scroller");
	key(s, ATOM_KEY_DOWN);
	frame(s);
	point_at(s, s->inner);
	frame(s);
}

static void nested_bare(struct scene *s)
{
	hover(s, s->inner);
	there_and_back(s, UP_DOWN, 9);
}

static void nested_focus_ring(struct scene *s)
{
	show_inner(s);
	there_and_back(s, UP_DOWN, 9);
	there_and_back(s, SIDEWAYS, 5);
}

static void nested_axis_change(struct scene *s)
{
	show_inner(s);
	for (int i = 0; i < 8; i++) {
		wheel(s, i % 2 ? UP_DOWN : SIDEWAYS, i < 4 ? 7 : -7);
		wheel(s, i % 2 ? SIDEWAYS : UP_DOWN, i < 4 ? 9 : -9);
		frame(s);
	}
}

/* A focused neighbour's ring reaches into the view. */
static void neighbour_focus_ring(struct scene *s)
{
	focus(s, s->top, "the top button");
	frame(s);
	point(s, 180, 80);
	frame(s);
	there_and_back(s, UP_DOWN, 8);
	focus(s, s->wide, "the wide scroller");
	frame(s);
	there_and_back(s, UP_DOWN, 8);
}

static void two_views_in_one_frame(struct scene *s)
{
	show_inner(s);
	for (int i = 0; i < 6; i++) {
		point_at(s, s->inner);
		wheel(s, UP_DOWN, 9);
		point_at(s, s->wide);
		wheel(s, SIDEWAYS, 9);
		frame(s);
	}
}

/* What changes between two steps moves with the second one. */
static void hover_between_steps(struct scene *s)
{
	point(s, 180, 80);
	frame(s);
	for (int i = 0; i < 6; i++) {
		int step = i % 2 ? -8 : 8;
		wheel(s, UP_DOWN, step);
		point_at(s, s->edit);
		wheel(s, UP_DOWN, step);
		frame(s);
		wheel(s, UP_DOWN, step);
		point(s, 20, 80);
		wheel(s, UP_DOWN, step);
		frame(s);
	}
}

/* Small steps, so that the gaps between cards pass the corners. */
static void card_corners(struct scene *s)
{
	point(s, 180, 80);
	frame(s);
	for (int i = 0; i < 40; i++) {
		wheel(s, UP_DOWN, 3);
		frame(s);
	}
}

static void drag_thumb(struct scene *s)
{
	struct atom_rect r = atom_geometry(s->outer);
	double scale = s->scale120 / 120.0;
	double x = (r.x + r.w) / scale - 4, y = r.y / scale + 8;
	point(s, x, y);
	button(s, true);
	frame(s);
	for (int i = 1; i <= 10; i++) {
		point(s, x, y + (i <= 6 ? i : 12 - i) * 3);
		frame(s);
	}
	button(s, false);
	frame(s);
}

static void sticky_thumb(struct scene *s)
{
	struct atom_rect r = atom_geometry(s->outer);
	double scale = s->scale120 / 120.0;
	double x = (r.x + r.w) / scale - 4, y = r.y / scale + 8;
	point(s, x, y);
	frame(s);
	for (int i = 1; i <= 10; i++) {
		point(s, x, y + (i <= 6 ? i : 12 - i) * 3);
		frame(s);
	}
	key(s, ATOM_KEY_PAGEDOWN);
	frame(s);
	key(s, ATOM_KEY_HOME);
	frame(s);
	point(s, x - 40, y + 12);
	frame(s);
}

static void lock_thumb(struct scene *s)
{
	struct atom_rect r = atom_geometry(s->outer);
	double scale = s->scale120 / 120.0;
	double x = (r.x + r.w) / scale - 4, y = r.y / scale + 8;
	point(s, x, y);
	button(s, true);
	button(s, false);
	frame(s);
	for (int i = 1; i <= 10; i++) {
		point(s, x - 40, y + (i <= 6 ? i : 12 - i) * 3);
		frame(s);
	}
	button(s, true);
	button(s, false);
	frame(s);
}

static const struct {
	const char *name;
	enum { LIST, PADDED, CORNERS, BARE } scene;
	void (*run)(struct scene *s);
	unsigned moves;               /* frames that must move pixels */
} named[] = {
	{ "list-wheel", LIST, list_wheel, 12 },
	{ "list-focus-ring", LIST, list_focus_ring, 12 },
	{ "list-steps-add-up", LIST, list_steps_add_up, 8 },
	{ "list-steps-reverse", LIST, list_steps_reverse, 1 },
	{ "list-selection", LIST, list_selection, 6 },
	{ "list-hovered-button", LIST, list_hovered_button, 12 },
	{ "list-other-frames", LIST, list_other_frames, 8 },
	{ "list-under-popup", LIST, list_under_popup, 4 },
	{ "scroller-wheel", PADDED, scroller_wheel, 12 },
	{ "scroller-focus-ring", PADDED, scroller_focus_ring, 12 },
	{ "scroller-card-corners", CORNERS, card_corners, 40 },
	{ "scroller-hover-between", PADDED, hover_between_steps, 6 },
	{ "scroller-neighbour-ring", PADDED, neighbour_focus_ring, 0 },
	{ "corners-neighbour-ring", CORNERS, neighbour_focus_ring, 0 },
	{ "scroller-drag-thumb", PADDED, drag_thumb, 8 },
	{ "scroller-sticky-thumb", PADDED, sticky_thumb, 8 },
	{ "scroller-lock-thumb", PADDED, lock_thumb, 8 },
	{ "sideways-focus-ring", PADDED, sideways_focus_ring, 12 },
	{ "sideways-card-corners", CORNERS, sideways_focus_ring, 12 },
	{ "nested-no-card", BARE, nested_bare, 12 },
	{ "nested-focus-ring", PADDED, nested_focus_ring, 20 },
	{ "nested-card-corners", CORNERS, nested_focus_ring, 20 },
	{ "nested-axis-change", PADDED, nested_axis_change, 0 },
	{ "two-views-in-one-frame", PADDED, two_views_in_one_frame, 0 },
};

/* Every scale, offscreen and through the two buffers. */
static void run_named(int index, struct scene *total)
{
	for (int i = 0; i < 8 && !total->bad; i++) {
		struct scene s = { .name = named[index].name,
			.scale120 = scales[i / 2], .live = i % 2 != 0 };
		if (named[index].scene == LIST)
			list_scene(&s);
		else if (named[index].scene == BARE)
			bare_scene(&s);
		else
			scroller_scene(&s, named[index].scene == PADDED);
		named[index].run(&s);
		if (!s.bad && s.moved < named[index].moves) {
			printf("FAILED %s, scale %u, %s: %u frames moved pixels, "
				"expected %u\n", s.name, s.scale120,
				s.live ? "two buffers" : "offscreen", s.moved,
				named[index].moves);
			s.bad = true;
		}
		total->bad = s.bad;
		total->frame += s.frame;
		total->moved += s.moved;
		close_window(&s);
	}
}

/* ---- random runs ---- */

static void random_list_input(struct scene *s, double x, double y)
{
	static const uint32_t keys[] = { ATOM_KEY_UP, ATOM_KEY_DOWN,
		ATOM_KEY_PAGEUP, ATOM_KEY_PAGEDOWN, ATOM_KEY_HOME, ATOM_KEY_END,
		ATOM_KEY_TAB };
	switch (rand() % 24) {
	case 0:
		key(s, keys[rand() % 7]);
		break;
	case 1: {
		size_t row = (size_t)rand() % 200;
		note(s, "select row %zu", row);
		atom_list_selected_set(s->list, row);
		break;
	}
	case 2: {
		double px = x + rand() % 80 - 40;
		point(s, px, rand() % 420);
		break;
	}
	case 3:
		button(s, true);
		button(s, false);
		point(s, x, y);
		break;
	case 4:
		wheel(s, UP_DOWN, rand() % 1600 - 800);
		break;
	case 5:
		if (rand() % 2)
			focus(s, s->list, "the list");
		else
			focus(s, s->top, "the top button");
		break;
	case 6:
		if (rand() % 4 == 0)
			open_dropdown(s);
		break;
	case 7:
		damage(s, s->top, "the top button");
		break;
	default:
		wheel(s, UP_DOWN, rand() % 81 - 40);
		break;
	}
}

static void random_scroller_input(struct scene *s, double x, double y)
{
	static const uint32_t keys[] = { ATOM_KEY_UP, ATOM_KEY_DOWN,
		ATOM_KEY_PAGEUP, ATOM_KEY_PAGEDOWN, ATOM_KEY_HOME, ATOM_KEY_END,
		ATOM_KEY_LEFT, ATOM_KEY_RIGHT, ATOM_KEY_TAB };
	static const char *const names[] = { "the outer scroller",
		"the inner scroller", "the wide scroller" };
	atom_widget *targets[] = { s->outer, s->inner, s->wide };
	switch (rand() % 24) {
	case 0:
		key(s, keys[rand() % 9]);
		break;
	case 1: {
		int i = rand() % 4;
		if (i == 3)
			focus(s, s->top, "the top button");
		else
			focus(s, targets[i], names[i]);
		break;
	}
	case 2: {
		double px = rand() % 360;
		point(s, px, rand() % 480);
		break;
	}
	case 3: {
		button(s, true);
		double px = x + rand() % 40 - 20;
		point(s, px, y + rand() % 40 - 20);
		button(s, false);
		break;
	}
	case 4: {
		uint32_t axis = (uint32_t)rand() % 2;
		wheel(s, axis, rand() % 1600 - 800);
		break;
	}
	case 5:
		if (rand() % 8 == 0) {
			int h = 120 + rand() % 60;
			note(s, "inner scroller at least %d high", h);
			atom_min_size(s->inner, 0, h);
		}
		break;
	case 6: {
		int at = rand() % 600;
		note(s, "show y %d of the outer scroller", at);
		atom_scroller_region_show(s->outer, 0, at, 50, 50);
		break;
	}
	case 7:
		damage(s, s->top, "the top button");
		break;
	case 8: case 9: case 10: case 11:
		wheel(s, SIDEWAYS, rand() % 81 - 40);
		break;
	default:
		wheel(s, UP_DOWN, rand() % 81 - 40);
		break;
	}
}

static void run_random(struct scene *s, bool list, unsigned seed, int frames)
{
	s->live = true;
	if (list)
		list_scene(s);
	else
		scroller_scene(s, seed % 2 == 0);
	double scale = s->scale120 / 120.0, x = 0, y = 0;
	srand(seed);
	for (int f = 0; f < frames && !s->bad; f++) {
		/* Stay over one view for a while, as a hand does. */
		if (f % 30 == 0) {
			atom_widget *views[] = { s->outer, s->inner, s->wide };
			struct atom_rect r = atom_geometry(list ? s->list :
				views[rand() % 3]);
			x = (r.x + r.w / 2) / scale;
			y = (r.y + r.h / 2) / scale;
			key(s, ATOM_KEY_ESC); /* close the dropdown */
			point(s, x, y);
		}
		int steps = 1 + (rand() % 4 == 0 ? rand() % 3 : 0);
		for (int i = 0; i < steps; i++) {
			if (list)
				random_list_input(s, x, y);
			else
				random_scroller_input(s, x, y);
		}
		frame(s);
		if ((f + 1) % 500 == 0 && f + 1 < frames)
			printf("  ... %s: %d of %d frames\n", s->name, f + 1,
				frames);
	}
	/* Without this the comparisons could pass by never moving. */
	if (!s->bad && s->moved < (unsigned)frames / 6) {
		printf("FAILED %s: only %u of %d frames moved pixels\n", s->name,
			s->moved, frames);
		s->bad = true;
	}
	close_window(s);
}

/* ---- the runner ---- */

enum { NAMED = sizeof(named) / sizeof(named[0]), LISTS = 12, SCROLLERS = 8,
	CASES = NAMED + LISTS + SCROLLERS };

/* Case i's name, and for a random run its scale and seed. */
static void describe(int i, char *name, size_t size, unsigned *scale,
	unsigned *seed)
{
	*scale = *seed = 0;
	if (i < NAMED) {
		snprintf(name, size, "%s", named[i].name);
		return;
	}
	i -= NAMED;
	bool list = i < LISTS;
	int seeds = list ? 3 : 2;
	if (!list)
		i -= LISTS;
	*scale = scales[i / seeds];
	*seed = 1 + (unsigned)(i % seeds);
	snprintf(name, size, "random-%s-%u-%u", list ? "list" : "scrollers",
		*scale, *seed);
}

static int run_case(int i, const char *self, int frames)
{
	char name[64];
	double start = now_ms();
	struct scene s = { .name = name };
	unsigned seed;
	describe(i, name, sizeof(name), &s.scale120, &seed);
	if (atom_init() != 0) {
		printf("FAILED %s: %s\n", name, atom_error());
		return 1;
	}
	if (i < NAMED)
		run_named(i, &s);
	else
		run_random(&s, i < NAMED + LISTS, seed, frames);
	atom_shutdown();
	bool bad = s.bad || check_failures != 0;
	printf("%-6s %-26s %5d frames, %4u moved, %5.0f ms\n",
		bad ? "FAILED" : "ok", name, s.frame, s.moved, now_ms() - start);
	if (bad && i < NAMED)
		printf("  repeat: %s %s\n", self, name);
	else if (bad)
		printf("  repeat: %s --frames %d %s\n", self, frames, name);
	return bad;
}

int main(int argc, char **argv)
{
	bool soak = false, names = false;
	int frames = 0;
	long jobs = sysconf(_SC_NPROCESSORS_ONLN);
	const char *only = NULL;
	jobs = jobs < 1 ? 1 : jobs > JOBS_MAX ? JOBS_MAX : jobs;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--soak") == 0) {
			soak = true;
		} else if (strcmp(argv[i], "--list") == 0) {
			names = true;
		} else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc &&
			   atoi(argv[i + 1]) > 0) {
			frames = atoi(argv[++i]);
		} else if (strcmp(argv[i], "--jobs") == 0 && i + 1 < argc &&
			   atoi(argv[i + 1]) > 0) {
			jobs = atoi(argv[++i]);
		} else if (argv[i][0] != '-' && only == NULL) {
			only = argv[i];
		} else {
			fprintf(stderr, "usage: test_scroll [--soak] [--list] "
				"[--frames N] [--jobs N] [NAME]\n");
			return 2;
		}
	}
	if (frames == 0)
		frames = soak ? SOAK_FRAMES : QUICK_FRAMES;

	int todo[CASES], count = 0;
	for (int i = soak ? NAMED : 0; i < CASES; i++) {
		char name[64];
		unsigned scale, seed;
		describe(i, name, sizeof(name), &scale, &seed);
		if (only != NULL && strstr(name, only) == NULL)
			continue;
		if (names)
			puts(name);
		todo[count++] = i;
	}
	if (count == 0) {
		fprintf(stderr, "test_scroll: no case matches %s\n", only);
		return 2;
	}
	if (names)
		return 0;

	double start = now_ms();
	setvbuf(stdout, NULL, _IOLBF, 0);
	printf("test_scroll: %d cases, %ld at a time, %d frames in a random run\n",
		count, jobs, frames);
	pid_t pids[CASES];
	int next = 0, live = 0, failed = 0;
	while (next < count || live > 0) {
		if (next < count && live < jobs) {
			pid_t pid = fork();
			if (pid == 0)
				exit(run_case(todo[next], argv[0], frames));
			if (pid < 0) {
				perror("test_scroll: fork");
				failed++;
			} else {
				live++;
			}
			pids[next++] = pid;
			continue;
		}
		int status = 0;
		pid_t pid = wait(&status);
		live--;
		if (status == 0)
			continue;
		failed++;
		if (WIFEXITED(status) && WEXITSTATUS(status) == 1)
			continue; /* it has said why */
		for (int i = 0; i < next; i++) {
			char name[64];
			unsigned scale, seed;
			if (pids[i] != pid)
				continue;
			describe(todo[i], name, sizeof(name), &scale, &seed);
			printf("FAILED %s: %s %d\n  repeat: %s --frames %d %s\n",
				name, WIFSIGNALED(status) ? "killed by signal" :
				"exit status", WIFSIGNALED(status) ?
				WTERMSIG(status) : WEXITSTATUS(status), argv[0],
				frames, name);
		}
	}
	printf("test_scroll: %d cases, %d failed, %.1f s\n", count, failed,
		(now_ms() - start) / 1e3);
	return failed != 0;
}
