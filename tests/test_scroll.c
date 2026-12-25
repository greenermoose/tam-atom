/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A scrolling list moves its pixels (src/ui/win.c, src/ui/list.c). After
 * random input, each frame must equal a full redraw of the same window. */
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "atom/atom.h"
#include "win.h"

/* Test hooks. */
void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_button(atom_widget *root, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);
void atom__test_axis(atom_widget *root, uint32_t axis, double value, int32_t v120);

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

static unsigned moved_frames;

/* Draw the pending frame, then everything again, and compare. */
static bool same(atom_widget *win)
{
	static uint32_t *copy;
	moved_frames += atom__win(win)->shift_widget != NULL;
	const struct atom_surface *s = atom_win_render(win);
	size_t size = (size_t)s->w * (size_t)s->h * sizeof(uint32_t);
	copy = realloc(copy, size);
	memcpy(copy, s->px, size);
	atom__damage(win);
	s = atom_win_render(win);
	bool ok = memcmp(copy, s->px, size) == 0;
	return ok;
}

static void run(unsigned scale120, unsigned seed)
{
	static const uint32_t keys[] = { ATOM_KEY_UP, ATOM_KEY_DOWN,
		ATOM_KEY_PAGEUP, ATOM_KEY_PAGEDOWN, ATOM_KEY_HOME, ATOM_KEY_END,
		ATOM_KEY_TAB };
	static const char *const choices[] = { "One", "Two", "Three", "Four" };
	atom_widget *win = atom_win_offscreen(360, 420, scale120);
	atom_widget *top = atom_button_add(win, "Above");
	atom_widget *list = atom_list_add(win, 27, build_row, fill_row, NULL);
	atom_expand(list, 1, 1);
	atom_widget *drop = atom_dropdown_add(win, choices, 4);
	CHECK(atom_list_count_set(list, 200) == 0);
	CHECK(atom_win_render(win) != NULL);
	double scale = scale120 / 120.0;
	struct atom_rect r = atom_geometry(list);
	double x = (r.x + r.w / 2) / scale, y = (r.y + r.h / 2) / scale;
	atom__test_pointer(win, x, y);
	srand(seed);
	int bad = 0;
	for (int f = 0; f < 1500; f++) {
		int steps = 1 + (rand() % 4 == 0 ? rand() % 3 : 0);
		for (int i = 0; i < steps; i++) {
			switch (rand() % 24) {
			case 0:
				atom__test_key(win, keys[rand() % 7], true);
				break;
			case 1:
				atom_list_selected_set(list, (size_t)rand() % 200);
				break;
			case 2:
				atom__test_pointer(win, x + rand() % 80 - 40,
					rand() % 420);
				break;
			case 3:
				atom__test_button(win, true);
				atom__test_button(win, false);
				atom__test_pointer(win, x, y);
				break;
			case 4:
				atom__test_axis(win, 0, rand() % 1600 - 800, 0);
				break;
			case 5:
				atom_focus(rand() % 2 ? list : top);
				break;
			case 6:
				if (rand() % 4 == 0)
					atom__test_dropdown_open(drop);
				break;
			case 7:
				atom__damage(top);
				break;
			default:
				atom__test_axis(win, 0, rand() % 81 - 40, 0);
				break;
			}
		}
		if (!same(win) && bad++ == 0)
			fprintf(stderr, "scale %u seed %u frame %d differs\n",
				scale120, seed, f);
	}
	CHECK(bad == 0);
	atom_del(win);
}

int main(void)
{
	if (atom_init() != 0) {
		fprintf(stderr, "test_scroll: %s\n", atom_error());
		return 1;
	}
	static const unsigned scales[] = { 120, 150, 210, 240 };
	for (unsigned i = 0; i < 4; i++)
		for (unsigned seed = 1; seed <= 3; seed++)
			run(scales[i], seed);
	/* Without this the comparisons could pass by never moving. */
	CHECK(moved_frames > 2000);
	printf("test_scroll: %u frames moved\n", moved_frames);
	CHECK_DONE("test_scroll");
}
