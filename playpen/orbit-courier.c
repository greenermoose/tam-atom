/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "play.h"

#define SIDE 7

struct point { int x, y; };

static const struct point dock = { 0, 0 };
static const struct point signals[] = { { 6, 0 }, { 3, 3 }, { 6, 6 } };
static const struct point patrol[] = {
	{ 2, 2 }, { 3, 2 }, { 4, 2 }, { 4, 3 },
	{ 4, 4 }, { 3, 4 }, { 2, 4 }, { 2, 3 },
};

struct game {
	atom_widget *cells[SIDE][SIDE], *status;
	struct point courier;
	unsigned turn, cargo;
	bool finished;
};

struct move {
	struct game *game;
	int dx, dy;
};

static bool same(struct point a, struct point b)
{
	return a.x == b.x && a.y == b.y;
}

static bool rock(struct point p)
{
	return (p.x == 1 && p.y >= 2 && p.y <= 4) ||
		(p.x == 5 && p.y >= 2 && p.y <= 4);
}

static void paint(struct game *g, const char *message)
{
	struct point drone = patrol[g->turn % (sizeof(patrol) / sizeof(patrol[0]))];
	for (int y = 0; y < SIDE; y++) {
		for (int x = 0; x < SIDE; x++) {
			struct point p = { x, y };
			const char *mark = "·", *style = "muted";
			if (same(p, dock)) {
				mark = "D";
				style = "info";
			} else if (rock(p)) {
				mark = "#";
			}
			for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); i++) {
				if (!(g->cargo & (1u << i)) && same(p, signals[i])) {
					mark = "*";
					style = "accent";
				}
			}
			if (same(p, g->courier)) {
				mark = "@";
				style = "title";
			}
			if (same(p, drone)) {
				mark = "!";
				style = "danger";
			}
			atom_label_text_set(g->cells[y][x], mark);
			atom_style(g->cells[y][x], style);
		}
	}
	char text[128];
	unsigned cargo = (g->cargo & 1u) + ((g->cargo >> 1) & 1u) + ((g->cargo >> 2) & 1u);
	snprintf(text, sizeof(text), "%u/3 signals · Turn %u · %s", cargo, g->turn, message);
	atom_label_text_set(g->status, text);
}

static void restart(atom_widget *w, void *data)
{
	(void)w;
	struct game *g = data;
	g->courier = dock;
	g->turn = g->cargo = 0;
	g->finished = false;
	paint(g, "Ready");
}

static void step(atom_widget *w, void *data)
{
	(void)w;
	struct move *move = data;
	struct game *g = move->game;
	if (g->finished)
		return;
	struct point next = { g->courier.x + move->dx, g->courier.y + move->dy };
	if (next.x < 0 || next.y < 0 || next.x >= SIDE || next.y >= SIDE || rock(next))
		return;
	const size_t orbit = sizeof(patrol) / sizeof(patrol[0]);
	bool collision = same(next, patrol[g->turn % orbit]);
	g->courier = next;
	g->turn++;
	if (collision || same(next, patrol[g->turn % orbit])) {
		g->finished = true;
		paint(g, "Drone intercepted you");
		return;
	}
	for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); i++)
		if (same(next, signals[i]))
			g->cargo |= 1u << i;
	g->finished = g->cargo == 7u && same(next, dock);
	paint(g, g->finished ? "Delivery complete" : g->cargo == 7u ? "Return to dock" : "In flight");
}

int main(int argc, char **argv)
{
	bool smoke = false;
	int args = play_args(argc, argv, "Orbit Courier: collect three signals and return to dock.", &smoke);
	if (args != 0)
		return args < 0 ? 2 : 0;
	if (atom_init() != 0)
		return 1;
	atom_widget *win = play_window("Orbit Courier", "org.tamlinux.orbit-courier", 480, 445);
	if (win == NULL) {
		atom_shutdown();
		return 1;
	}

	struct game game = { 0 };
	atom_style(atom_label_add(win, "Orbit Courier"), "title");
	atom_label_add(win, "Collect the three * signals and return to D. Avoid the ! drone.");
	atom_label_add(win, "Arrows move · Space waits · R restarts");
	atom_widget *board = atom_table_add(win, SIDE, SIDE);
	atom_table_spacing_set(board, 0, 1);
	for (int x = 0; x < SIDE; x++)
		atom_table_column_expand_set(board, x, 1);
	for (int y = 0; y < SIDE; y++) {
		for (int x = 0; x < SIDE; x++) {
			atom_widget *cell = atom_table_cell_add(board, x, y, 1, 1);
			atom_widget *label = atom_label_add(cell, "");
			atom_min_size(label, 0, 32);
			atom_align(label, ATOM_CENTER, ATOM_FILL);
			game.cells[y][x] = label;
		}
	}
	game.status = atom_label_add(win, "");
	atom_style(game.status, "info");

	static const char *names[] = { "Left", "Up", "Down", "Right", "Wait" };
	static const uint32_t keys[] = {
		ATOM_KEY_LEFT, ATOM_KEY_UP, ATOM_KEY_DOWN, ATOM_KEY_RIGHT, ATOM_KEY_SPACE,
	};
	struct move moves[] = {
		{ &game, -1, 0 }, { &game, 0, -1 }, { &game, 0, 1 },
		{ &game, 1, 0 }, { &game, 0, 0 },
	};
	atom_widget *controls = atom_box_add(win, ATOM_HORIZONTAL);
	atom_box_padding_set(controls, 0);
	atom_widget *buttons[sizeof(moves) / sizeof(moves[0])];
	for (size_t i = 0; i < sizeof(moves) / sizeof(moves[0]); i++) {
		buttons[i] = atom_button_add(controls, names[i]);
		atom_on(buttons[i], ATOM_CLICKED, step, &moves[i]);
		atom_win_key(win, 0, keys[i], step, &moves[i]);
	}
	atom_widget *reset = atom_button_add(controls, "Restart");
	atom_on(reset, ATOM_CLICKED, restart, &game);
	atom_win_key(win, 0, ATOM_KEY_R, restart, &game);
	restart(NULL, &game);
	if (smoke) {
		/* Wait at the center for the drone to clear the southern crossing. */
		static const struct { size_t button; int turns; } route[] = {
			{ 3, 6 }, { 0, 3 }, { 2, 3 }, { 4, 2 }, { 2, 3 },
			{ 3, 3 }, { 0, 6 }, { 1, 6 },
		};
		for (size_t leg = 0; leg < sizeof(route) / sizeof(route[0]); leg++)
			for (int n = 0; n < route[leg].turns; n++)
				atom_emit(buttons[route[leg].button], ATOM_CLICKED);
		if (!game.finished || game.cargo != 7u || game.turn != 32 ||
		    !same(game.courier, dock)) {
			atom_shutdown();
			return 1;
		}
		atom_emit(reset, ATOM_CLICKED);
		if (game.finished || game.cargo != 0 || game.turn != 0) {
			atom_shutdown();
			return 1;
		}
	}
	return play_run(smoke);
}
