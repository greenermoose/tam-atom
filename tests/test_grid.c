/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The character grid on an offscreen window: cells, the cursor, the mouse,
 * the wheel, the scrollbar, keys with accents, and drawing only what
 * changed. */
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <tam_loop.h>
#include <tam_wire.h>
#include <tam_wire_protocol.h>

#include "check.h"
#include "atom/atom.h"
#include "peer.h"
#include "scroll.h"
#include "win.h"

void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_pointer_leave(atom_widget *root);
void atom__test_button(atom_widget *root, bool pressed);
void atom__test_button_n(atom_widget *root, uint32_t button, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);
void atom__test_axis(atom_widget *root, uint32_t axis, double value, int32_t v120);

static const struct atom_grid_style plain = { -1, -1, 0 };

struct app {
	int paints, rows, cols;
	size_t first, lines;
	int cursor_row, cursor_col;
	enum atom_grid_cursor shape;
	int step; /* what the picture has */
	tam_key_event_t key, mouse;
	int keys, clicks;
	int wheel_row, wheel_col, wheel_lines;
	int pastes, texts;
	size_t pasted;
	bool as_sent;
};

static void app_paint(atom_widget *g, int rows, int cols, void *data)
{
	struct app *a = data;
	a->paints++;
	a->rows = rows;
	a->cols = cols;
	for (int r = 0; r < rows; r++) {
		char text[32];
		snprintf(text, sizeof(text), "%zu", a->first + (size_t)r);
		for (int i = 0; text[i] != '\0'; i++)
			atom_grid_put(g, r, i, 1, text + i, 1, plain);
	}
	if (a->step == 1) {
		atom_grid_put(g, 1, 6, 2, "\xe6\xbc\xa2", 3, (struct atom_grid_style){
			ATOM_GRID_RGB(0xff0000), 4, ATOM_GRID_BOLD });
		atom_grid_put(g, 1, 9, 1, "e\xcc\x81", 3, (struct atom_grid_style){
			200, 240, ATOM_GRID_ITALIC | ATOM_GRID_UNDERLINE });
		atom_grid_fill(g, 2, 5, 2, 1000, (struct atom_grid_style){ -1, -1,
			ATOM_GRID_REVERSE });
		atom_grid_put(g, 3, cols - 1, 1, "|", 1, (struct atom_grid_style){
			9, -1, ATOM_GRID_DIM });
	}
	/* None of these may write anywhere. */
	atom_grid_put(g, -1, 0, 1, "x", 1, plain);
	atom_grid_put(g, rows, 0, 1, "x", 1, plain);
	atom_grid_put(g, 0, cols, 1, "x", 1, plain);
	atom_grid_put(g, 0, cols - 1, 2, "\xe6\xbc\xa2", 3, plain);
	atom_grid_fill(g, -5, -5, 5, 1000, plain);
	atom_grid_cursor_set(g, a->cursor_row, a->cursor_col, a->shape);
	atom_grid_bar_set(g, a->first, a->lines > (size_t)rows ? a->lines - (size_t)rows : 0);
}

static bool app_key(atom_widget *g, const tam_key_event_t *key, void *data)
{
	(void)g;
	struct app *a = data;
	a->key = *key;
	a->keys++;
	return true;
}

static void app_mouse(atom_widget *g, const tam_key_event_t *mouse, void *data)
{
	(void)g;
	struct app *a = data;
	a->mouse = *mouse;
	a->clicks++;
}

static void app_wheel(atom_widget *g, int row, int col, int lines, void *data)
{
	(void)g;
	struct app *a = data;
	a->wheel_row = row;
	a->wheel_col = col;
	a->wheel_lines += lines;
}

static void app_scroll(atom_widget *g, size_t first, void *data)
{
	struct app *a = data;
	a->first = first;
	atom_grid_refresh(g);
}

static void app_paste(atom_widget *g, const char *text, size_t len, void *data)
{
	(void)g;
	struct app *a = data;
	a->pastes++;
	a->texts += text != NULL;
	a->pasted = len;
	a->as_sent = true;
	for (size_t i = 0; i < len; i++)
		a->as_sent &= text[i] == (char)('a' + i % 23);
}

static struct app app;
static atom_widget *win, *grid;

static uint64_t picture(void)
{
	const struct atom_surface *s = atom_win_render(win);
	uint64_t h = 1469598103934665603u;
	for (int y = 0; y < s->h; y++)
		for (int x = 0; x < s->w; x++)
			h = (h ^ s->px[(size_t)y * (size_t)s->stride + (size_t)x]) *
				1099511628211u;
	return h;
}

/* The same frame drawn from nothing: what is damaged must be enough. */
static void check_picture(void)
{
	uint64_t partial = picture();
	atom__damage(win);
	atom_damage_all(&atom__win(win)->damage);
	CHECK(picture() == partial);
}

static void open_grid(unsigned scale)
{
	app = (struct app){ .lines = 500, .cursor_row = 0, .cursor_col = 3 };
	win = atom_win_offscreen(500, 300, scale);
	atom_style(win, "flush");
	const struct atom_grid_model model = { app_paint, app_key, app_mouse,
		app_wheel, app_scroll, app_paste, &app };
	grid = atom_grid_add(win, &model);
	CHECK(grid != NULL);
	atom_focus(grid);
	atom_win_render(win);
}

static const char *cell(int row, int col)
{
	const char *text;
	return atom_grid_cell_get(grid, row, col, &text, NULL) ? text : "past the edge";
}

static struct atom_rect view(void) { return atom__scroll_clip(grid); }
static int cell_w(void) { return view().w / app.cols; }
static int cell_h(void) { return atom__font(grid, ATOM_FONT_MONO, 14)->line_h; }

static void test_cells(unsigned scale)
{
	open_grid(scale);
	int rows, cols;
	atom_grid_size_get(grid, &rows, &cols);
	CHECK(rows > 10 && cols > 40 && rows == app.rows && cols == app.cols);
	CHECK(app.paints == 1);
	CHECK(strcmp(cell(0, 0), "0") == 0 && strcmp(cell(9, 0), "9") == 0);
	CHECK(strcmp(cell(0, 1), " ") == 0 && strcmp(cell(rows, 0), "past the edge") == 0);
	CHECK(strcmp(cell(0, cols - 1), " ") == 0);
	int row, col;
	CHECK(atom_grid_cursor_get(grid, &row, &col) && row == 0 && col == 3);

	uint64_t before = picture();
	app.step = 1;
	atom_grid_refresh(grid);
	CHECK(app.paints == 2 && picture() != before);
	check_picture();
	CHECK(strcmp(cell(1, 6), "\xe6\xbc\xa2") == 0 && strcmp(cell(1, 7), "") == 0);
	CHECK(strcmp(cell(1, 9), "e\xcc\x81") == 0);
	struct atom_grid_style style;
	CHECK(atom_grid_cell_get(grid, 2, cols - 1, NULL, &style) &&
		style.attrs == ATOM_GRID_REVERSE);
	/* Nothing changed, so nothing is drawn. */
	atom_grid_refresh(grid);
	CHECK(atom__win(win)->damage.n == 0);

	/* The cursor moves, changes shape and goes. */
	uint64_t last = picture();
	const struct { int row, col; enum atom_grid_cursor shape; } places[] = {
		{ 1, 6, ATOM_GRID_CURSOR_BLOCK }, { 1, 6, ATOM_GRID_CURSOR_BAR },
		{ 3, cols - 1, ATOM_GRID_CURSOR_BLOCK }, { -1, 0, ATOM_GRID_CURSOR_BAR },
	};
	for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
		app.cursor_row = places[i].row;
		app.cursor_col = places[i].col;
		app.shape = places[i].shape;
		atom_grid_refresh(grid);
		uint64_t now = picture();
		CHECK(now != last);
		last = now;
		check_picture();
	}
	CHECK(!atom_grid_cursor_get(grid, NULL, NULL));
	app.step = 0;
	atom_grid_refresh(grid);
	check_picture();

	/* Zoom gives another number of cells. */
	atom_grid_zoom_set(grid, 200);
	atom_win_render(win);
	CHECK(atom_grid_zoom_get(grid) == 200 && app.rows < rows && app.cols < cols);
	check_picture();
	atom_grid_zoom_set(grid, 1);
	CHECK(atom_grid_zoom_get(grid) == 50);
	atom_del(win);
}

static void test_mouse(unsigned scale)
{
	open_grid(scale);
	double s = 120.0 / scale;
	int w = cell_w(), h = cell_h();
	atom__test_pointer(win, (4.5 * w) * s, (2.5 * h) * s);
	atom__test_button(win, true);
	CHECK(app.clicks == 1 && app.mouse.type == TAM_KEY_MOUSE && app.mouse.row == 3 &&
		app.mouse.col == 5 && app.mouse.button == TAM_MOUSE_LEFT &&
		!app.mouse.motion && !app.mouse.release);
	atom__test_pointer(win, (6.5 * w) * s, (3.5 * h) * s);
	CHECK(app.mouse.motion && app.mouse.row == 4 && app.mouse.col == 7);
	/* A drag goes on past the edge. */
	atom__test_pointer(win, (6.5 * w) * s, -(0.5 * h) * s);
	CHECK(app.mouse.motion && app.mouse.row == 0);
	atom__test_pointer(win, -(1.5 * w) * s, (3.5 * h) * s);
	CHECK(app.mouse.col == -1 && app.mouse.row == 4);
	atom__test_button(win, false);
	CHECK(app.mouse.release);
	int clicks = app.clicks;
	atom__test_pointer(win, (2.5 * w) * s, (3.5 * h) * s);
	CHECK(app.clicks == clicks);
	atom__test_button_n(win, 0x111, true);
	CHECK(app.clicks == clicks + 1 && app.mouse.button == TAM_MOUSE_RIGHT);
	atom__test_button_n(win, 0x111, false);

	/* The wheel, also in small steps, and back. */
	atom__test_axis(win, 0, 0, 120);
	int notch = app.wheel_lines;
	CHECK(notch >= 1 && app.wheel_row == 4 && app.wheel_col == 3);
	app.wheel_lines = 0;
	for (int i = 0; i < 40; i++)
		atom__test_axis(win, 0, 48.0 / 40, 0);
	CHECK(app.wheel_lines >= notch - 1 && app.wheel_lines <= notch + 1);
	app.wheel_lines = 0;
	atom__test_axis(win, 0, 0, -240);
	CHECK(app.wheel_lines < 0);

	/* The scrollbar: a page, the thumb, and the thumb back to the top. */
	double bar = (view().x + view().w + 2) * s;
	clicks = app.clicks;
	atom__test_pointer(win, bar, 290);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(app.first > 0 && app.first <= (size_t)app.rows + 1 && app.clicks == clicks);
	check_picture();
	app.first = 0;
	atom_grid_refresh(grid);
	atom__test_pointer(win, bar, 2);
	atom__test_button(win, true);
	atom__test_pointer(win, bar, 150);
	CHECK(app.first > 150 && app.first < 350);
	atom__test_pointer(win, bar, 299);
	CHECK(app.first == 500 - (size_t)app.rows);
	atom__test_pointer(win, bar, 2);
	CHECK(app.first == 0);
	atom__test_button(win, false);
	CHECK(app.clicks == clicks);
	check_picture();
	/* Clicking the thumb locked focus; click once to unlock before testing hover-sticky. */
	CHECK(atom__win(win)->sticky_scroll == grid && atom__win(win)->sticky_locked);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(atom__win(win)->sticky_scroll == NULL);
	atom__test_pointer(win, 20, 20);

	/* Sticky hover drag, keys, leave, and selection-drag guard. */
	atom__test_pointer(win, bar, 2);
	CHECK(app.first == 0);
	atom__test_pointer(win, bar, 150);
	CHECK(app.first > 150 && app.first < 350);
	size_t before = app.first;
	atom__test_key(win, ATOM_KEY_DOWN, true);
	atom__test_key(win, ATOM_KEY_DOWN, false);
	CHECK(app.first == before + 1);
	atom__test_key(win, ATOM_KEY_HOME, true);
	atom__test_key(win, ATOM_KEY_HOME, false);
	CHECK(app.first == 0);
	atom__test_key(win, ATOM_KEY_END, true);
	atom__test_key(win, ATOM_KEY_END, false);
	CHECK(app.first == 500 - (size_t)app.rows);
	atom__test_pointer(win, (view().x + view().w - 20) * s, 150);
	size_t after_exit = app.first;
	atom__test_pointer(win, (view().x + view().w - 20) * s, 2);
	CHECK(app.first == after_exit);
	/* Pointer leave releases sticky grab. */
	app.first = 0;
	atom_grid_refresh(grid);
	atom__test_pointer(win, bar, 2);
	atom__test_pointer_leave(win);
	CHECK(atom__win(win)->sticky_scroll == NULL);
	/* Click thumb to lock across horizontal exit; click anywhere to unstick without click callback. */
	app.first = 0;
	atom_grid_refresh(grid);
	clicks = app.clicks;
	atom__test_pointer(win, bar, 2);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(atom__win(win)->sticky_scroll == grid && atom__win(win)->sticky_locked);
	atom__test_pointer(win, 20, 2);
	atom__test_pointer(win, 20, 150);
	CHECK(app.first > 150 && app.first < 350);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(atom__win(win)->sticky_scroll == NULL && !atom__win(win)->sticky_locked);
	CHECK(app.clicks == clicks);
	size_t unstuck = app.first;
	atom__test_pointer(win, 20, 2);
	CHECK(app.first == unstuck);

	/* Selection drag across thumb does not auto-grab. */
	atom__test_pointer(win, 20, 20);
	atom__test_button(win, true);
	atom__test_pointer(win, bar, 2);
	CHECK(atom__win(win)->sticky_scroll == NULL);
	atom__test_button(win, false);
	atom_del(win);
}

static void type(uint32_t code)
{
	atom__test_key(win, code, true);
	atom__test_key(win, code, false);
}

static void test_keys(void)
{
	open_grid(120);
	type(ATOM_KEY_A);
	CHECK(app.keys == 1 && app.key.type == TAM_KEY_CHAR && app.key.codepoint == 'a');
	type(ATOM_KEY_TAB);
	CHECK(app.keys == 2 && app.key.type == TAM_KEY_TAB);
	atom__test_key(win, ATOM_KEY_LEFTCTRL, true);
	type(ATOM_KEY_S);
	CHECK(app.key.codepoint == 's' && app.key.mods == TAM_MOD_CTRL);
	atom__test_key(win, ATOM_KEY_LEFTCTRL, false);

	/* An accent waits for its letter, and Backspace takes it back. */
	tam_kbd_set_layout(&atom__win(win)->kbd, tam_kbd_layout_find("us-intl"));
	app.keys = 0;
	type(ATOM_KEY_APOSTROPHE);
	CHECK(app.keys == 0);
	type(ATOM_KEY_E);
	CHECK(app.keys == 1 && app.key.codepoint == 0xe9);
	type(ATOM_KEY_APOSTROPHE);
	type(ATOM_KEY_BACKSPACE);
	CHECK(app.keys == 1);
	type(ATOM_KEY_E);
	CHECK(app.keys == 2 && app.key.codepoint == 'e');
	type(ATOM_KEY_APOSTROPHE);
	type(ATOM_KEY_LEFT);
	CHECK(app.keys == 3 && app.key.type == TAM_KEY_LEFT);

	/* Without a display there is nothing to paste, and it says so. */
	atom_grid_paste(grid);
	CHECK(app.pastes == 1 && app.texts == 0);
	CHECK(!atom_grid_copy(grid, "x", 1));
	atom_del(win);
}

/* The end of the pipe that a paste waits for. */
static int paste_asked(struct peer *server, struct atom_wl_display *dpy)
{
	struct peer_event event;
	atom_grid_paste(grid);
	CHECK(atom_wl_display_flush(dpy) == 0 && peer_read(server) > 0);
	CHECK(peer_next(server, &event) == 1 && event.object == dpy->clip_offer);
	CHECK(strcmp(ev_str(&event), "text/plain") == 0);
	return ev_fd(&event);
}

static void turn(void)
{
	for (int i = 0; i < 3; i++)
		tam_loop_iterate(atom_main_loop(), 0);
}

static void test_paste(void)
{
	enum { LONG = 300000, PIECE = 50000 };
	static char text[LONG];
	int sockets[2];
	open_grid(120);
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) != 0) {
		CHECK(false);
		return;
	}
	struct peer server;
	peer_init(&server, sockets[1]);
	struct atom_wl_display dpy = {0};
	dpy.wire = tam_wire_create(sockets[0], TAM_WIRE_CLIENT, NULL);
	dpy.clip_offer = TAM_WIRE_SERVER_ID_MIN;
	CHECK(tam_wire_object_add(dpy.wire, dpy.clip_offer,
		&tam_wire_data_offer_interface, 3, NULL, NULL) == 0);
	strcpy(dpy.clip_mime, "text/plain");
	atom__win(win)->wl.dpy = &dpy;

	/* More than a pipe holds, in pieces, asked for twice: given twice. */
	for (size_t i = 0; i < LONG; i++)
		text[i] = (char)('a' + i % 23);
	int fd = paste_asked(&server, &dpy);
	atom_grid_paste(grid);
	for (size_t at = 0; at < LONG; at += PIECE) {
		CHECK(write(fd, text + at, PIECE) == PIECE);
		turn();
		CHECK(app.pastes == 0);
	}
	close(fd);
	turn();
	CHECK(app.pastes == 2 && app.texts == 2 && app.pasted == LONG && app.as_sent);

	/* What is not UTF-8, and nothing at all. */
	fd = paste_asked(&server, &dpy);
	CHECK(write(fd, "a\xff", 2) == 2);
	close(fd);
	turn();
	CHECK(app.pastes == 3 && app.texts == 2);
	fd = paste_asked(&server, &dpy);
	close(fd);
	turn();
	CHECK(app.pastes == 4 && app.texts == 2);

	/* The widget goes while the text is on its way. */
	fd = paste_asked(&server, &dpy);
	CHECK(write(fd, "late", 4) == 4);
	atom_del(grid);
	turn();
	close(fd);
	turn();
	CHECK(app.pastes == 4);
	atom__win(win)->wl.dpy = NULL;
	atom_del(win);
	turn();
	atom_wl_display_close(&dpy);
	peer_close(&server);
}

/* ---- The bars that take a line ---- */

static char line_text[64], line_ran[64], line_chosen[64];
static uint32_t line_key;

static bool line_edit(atom_widget *from, uint32_t key, bool shift, const char *text,
	char *out, size_t cap, void *data)
{
	(void)from;
	(void)data;
	line_key = key;
	snprintf(out, cap, "%s%s", text, shift ? "<" : ">");
	return true;
}

static bool line_takes(const char *text, void *data)
{
	(void)data;
	return strncmp(text, "open ", 5) == 0;
}

static void line_run(atom_widget *owner, const char *text, void *data)
{
	(void)owner;
	(void)data;
	snprintf(line_ran, sizeof(line_ran), "%s", text);
}

static void line_pick(atom_widget *owner, const char *id, void *data)
{
	(void)owner;
	(void)data;
	snprintf(line_chosen, sizeof(line_chosen), "%s", id);
}

static void line_changed(atom_widget *bar, const char *text, void *data)
{
	(void)bar;
	(void)data;
	snprintf(line_text, sizeof(line_text), "%s", text);
}

static void test_lines(void)
{
	open_grid(120);
	atom_del(grid);
	atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
	const struct atom_grid_model model = { .paint = app_paint, .data = &app };
	grid = atom_grid_add(box, &model);
	const struct atom_find_bar_model bar_model = { .changed = line_changed,
		.edit = line_edit };
	atom_widget *bar = atom_find_bar_add(box, &bar_model);
	atom_find_bar_open(bar, "Save as", "a", false);
	atom_win_render(win);
	type(ATOM_KEY_TAB);
	CHECK(strcmp(atom_find_bar_text_get(bar), "a>") == 0 && line_key == ATOM_KEY_TAB);
	CHECK(strcmp(line_text, "a>") == 0);
	type(ATOM_KEY_UP);
	CHECK(line_key == ATOM_KEY_UP && strcmp(atom_find_bar_text_get(bar), "a>>") == 0);
	atom_find_bar_close(bar);
	CHECK(atom__win(win)->focus == grid);

	const struct atom_command commands[] = { { "open", "Open file", "Ctrl+O" },
		{ "quit", "Quit", NULL } };
	const struct atom_command_line line = { line_takes, line_edit, line_run };
	static const struct { const char *typed, *ran, *chosen; } cases[] = {
		{ "open x", "open x", "" }, { "zz", "zz", "" }, { "qu", "", "quit" },
		{ "", "", "open" },
	};
	for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		line_ran[0] = line_chosen[0] = '\0';
		CHECK(atom_commands_open_line(grid, "Commands", commands, 2, &line,
			line_pick, NULL) == 0);
		atom_win_render(win);
		atom_entry_text_set(atom__win(win)->focus, cases[i].typed);
		type(ATOM_KEY_ENTER);
		CHECK(strcmp(line_ran, cases[i].ran) == 0);
		CHECK(strcmp(line_chosen, cases[i].chosen) == 0);
	}
	CHECK(atom_commands_open_line(grid, "Commands", commands, 2, &line, line_pick,
		NULL) == 0);
	type(ATOM_KEY_Q);
	type(ATOM_KEY_TAB);
	CHECK(strcmp(atom_entry_text_get(atom__win(win)->focus), "q>") == 0);
	atom_del(win);
}

static void test_bad(void)
{
	open_grid(120);
	CHECK(atom_grid_add(win, NULL) == NULL);
	atom_grid_refresh(NULL);
	atom_grid_paste(win);
	atom_grid_bar_set(NULL, 1, 1);
	atom_grid_put(grid, 0, 0, 1, "x", 1, plain); /* outside paint */
	CHECK(strcmp(cell(0, 0), "0") == 0);
	CHECK(!atom_grid_cell_get(NULL, 0, 0, NULL, NULL));
	atom_del(win);
	/* A window too small for one cell. */
	app = (struct app){ 0 };
	win = atom_win_offscreen(4, 4, 120);
	atom_style(win, "flush");
	const struct atom_grid_model model = { .paint = app_paint, .data = &app };
	grid = atom_grid_add(win, &model);
	atom_win_render(win);
	CHECK(app.paints == 0);
	atom_grid_refresh(grid);
	atom_del(win);
}

int main(void)
{
	CHECK(atom_init() == 0);
	test_cells(120);
	test_cells(180);
	test_mouse(120);
	test_mouse(180);
	test_keys();
	test_paste();
	test_lines();
	test_bad();
	atom_shutdown();
	CHECK_DONE("test_grid");
}
