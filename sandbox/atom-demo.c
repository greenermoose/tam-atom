/* SPDX-License-Identifier: GPL-3.0-or-later */
/* atom-demo: the tam-atom look and API in one small window, and the
 * template for a new app. Build it with make; run build/atom-demo.
 *
 *   atom-demo                       open the window (Escape closes it,
 *                                   Ctrl+Q quits)
 *   atom-demo --screenshot F.ppm    draw it offscreen into a PPM file
 *   atom-demo --scale 150           with --screenshot: at 1.5x
 *   atom-demo --exit-after MS       close by itself (the headless check)
 *   atom-demo --version
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atom/atom.h>

struct demo {
	atom_widget *count, *capture_button, *capture_status;
	bool capturing;
	int clicks;
};

static void on_count(atom_widget *button, void *data)
{
	(void)button;
	struct demo *d = data;
	char text[64];
	d->clicks++;
	snprintf(text, sizeof(text), "Pressed %d time%s.", d->clicks,
		d->clicks == 1 ? "" : "s");
	atom_label_text_set(d->count, text);
}

static void reset_result(atom_widget *owner, bool accepted, void *data)
{
	(void)owner;
	if (!accepted)
		return;
	struct demo *d = data;
	d->clicks = 0;
	atom_label_text_set(d->count, "Not pressed yet.");
}

static void on_reset(atom_widget *button, void *data)
{
	atom_confirm(button, "Reset the counter?", "The count will return to zero.",
		"Reset", reset_result, data);
}

static void capture_status(atom_widget *win, void *data)
{
	struct demo *d = data;
	const char *text = "Capture off";
	if (!atom_win_shortcuts_inhibit_available(win))
		text = "Capture unavailable";
	else if (d->capturing)
		text = atom_win_shortcuts_inhibit_active(win) ?
			"Capture active" : "Waiting for compositor";
	atom_label_text_set(d->capture_status, text);
	atom_button_text_set(d->capture_button, d->capturing ? "Stop capture" : "Try capture");
}

static void toggle_capture(atom_widget *button, void *data)
{
	struct demo *d = data;
	atom_widget *win = atom_window(button);
	bool enabled = !d->capturing;
	if (atom_win_inhibit_shortcuts(win, enabled) == 0)
		d->capturing = enabled;
	capture_status(win, d);
}

static bool capture_key(atom_widget *win, uint32_t code, unsigned mods,
	const char *keysym, bool pressed, void *data)
{
	struct demo *d = data;
	if (!d->capturing)
		return false;
	if (pressed && code == ATOM_KEY_ESC) {
		toggle_capture(d->capture_button, d);
		return true;
	}
	(void)mods;
	if (pressed && atom_win_shortcuts_inhibit_active(win)) {
		char text[96];
		if (keysym != NULL)
			snprintf(text, sizeof(text), "Captured %s", keysym);
		else
			snprintf(text, sizeof(text), "Captured key %u", code);
		atom_label_text_set(d->capture_status, text);
	}
	return true;
}

static void on_close(atom_widget *w, void *data)
{
	(void)data;
	atom_del(atom_window(w));
}

static void on_quit(atom_widget *w, void *data)
{
	(void)w;
	(void)data;
	atom_quit(0);
}

static void build_shortcut(atom_widget *row, void *data)
{
	(void)data;
	atom_widget *name = atom_label_add(row, "");
	atom_expand(name, 1, 0);
	atom_widget *shortcut = atom_label_add(row, "");
	atom_style(shortcut, "keycap");
	atom_data_set(name, shortcut);
	atom_data_set(row, name);
}

static void fill_shortcut(atom_widget *row, size_t index, void *data)
{
	size_t group = atom_dropdown_selected_get(data);
	if (group != 0 && group != SIZE_MAX)
		index = index / 3 * 6 + index % 3 + (group == 1 ? 0 : 3);
	static const char *actions[] = {
		"Open the application menu", "Switch workspace", "Open a terminal",
		"Move window", "Toggle floating", "Focus next window",
	};
	char shortcut[32];
	snprintf(shortcut, sizeof(shortcut), "Meta + F%zu", index % 12 + 1);
	atom_widget *name = atom_data_get(row);
	if (name != NULL) {
		atom_label_text_set(name, actions[index % (sizeof(actions) / sizeof(actions[0]))]);
		atom_label_text_set(atom_data_get(name), shortcut);
	}
}

static void filter_shortcuts(atom_widget *dropdown, void *data)
{
	atom_widget *list = data;
	atom_list_selected_set(list, 0);
	atom_list_count_set(list, atom_dropdown_selected_get(dropdown) == 0 ? 240 : 120);
}

static void build_gallery(atom_widget *parent)
{
	atom_widget *gallery = atom_panes_add(parent, ATOM_HORIZONTAL);
	atom_panes_ratio_set(gallery, 0.55);
	atom_expand(gallery, 1, 1);

	atom_widget *shortcuts = atom_panes_first(gallery);
	atom_box_padding_set(shortcuts, 0);
	atom_expand(shortcuts, 1, 1);
	atom_style(atom_label_add(shortcuts, "Shortcuts"), "heading");
	static const char *const groups[] = { "All shortcuts", "Desktop shortcuts", "Window shortcuts" };
	atom_widget *group = atom_dropdown_add(shortcuts, groups, sizeof(groups) / sizeof(groups[0]));
	atom_tooltip_set(group, "Filter the example shortcuts by group");
	atom_widget *list = atom_list_add(shortcuts, 30, build_shortcut,
		fill_shortcut, group);
	atom_on(group, ATOM_SELECTED, filter_shortcuts, list);
	atom_min_size(list, 250, 168);
	atom_style(shortcuts, "card");
	atom_box_padding_set(shortcuts, 8);
	atom_expand(list, 1, 1);
	atom_list_count_set(list, 240);
	atom_list_selected_set(list, 0);

	atom_widget *availability = atom_panes_second(gallery);
	atom_box_padding_set(availability, 0);
	atom_expand(availability, 1, 1);
	atom_style(atom_label_add(availability, "Key availability"), "heading");
	atom_widget *scroller = atom_scroller_add(availability);
	atom_min_size(scroller, 190, 168);
	atom_expand(scroller, 1, 1);
	atom_widget *table = atom_table_add(scroller, 2, 14);
	atom_table_spacing_set(table, 10, 6);
	atom_table_column_expand_set(table, 1, 1);
	atom_widget *title = atom_table_cell_add(table, 0, 0, 2, 1);
	atom_style(atom_label_add(title, "Function keys"), "muted");
	atom_style(atom_label_add(atom_table_cell_add(table, 0, 1, 1, 1),
		"Key"), "accent");
	atom_style(atom_label_add(atom_table_cell_add(table, 1, 1, 1, 1),
		"Meta + key"), "accent");
	for (size_t i = 0; i < 12; i++) {
		char key[12];
		snprintf(key, sizeof(key), "F%zu", i + 1);
		atom_label_add(atom_table_cell_add(table, 0, i + 2, 1, 1), key);
		atom_widget *status = atom_label_add(atom_table_cell_add(table, 1, i + 2, 1, 1),
			i % 3 == 0 ? "Available" : "Assigned");
		atom_style(status, i % 3 == 0 ? "badge" : "pill");
		atom_align(status, ATOM_START, ATOM_CENTER);
	}
}

static void build(atom_widget *win, struct demo *d)
{
	atom_widget *col = atom_box_add(win, ATOM_VERTICAL);
	atom_expand(col, 1, 1);

	/* The version, so a screenshot says which build was running. */
	char heading[64];
	snprintf(heading, sizeof(heading), "tam-atom %s", atom_version());
	atom_widget *title = atom_label_add(col, heading);
	atom_style(title, "title");
	atom_widget *sub = atom_label_add(col, "The Tamlinux widget toolkit");
	atom_style(sub, "muted");
	atom_separator_add(col);

	atom_widget *about = atom_label_add(col,
		"Drag the divider to resize. Use Tab and the arrow keys to browse.");
	atom_label_wrap_set(about, true);
	build_gallery(col);
	atom_separator_add(col);
	atom_widget *entry = atom_entry_add(col);
	atom_style(entry, "search");
	atom_entry_placeholder_set(entry, "Search field example");
	atom_widget *notes = atom_text_view_add(col);
	atom_entry_text_set(notes, "Try selecting this line and pasting it into the entry.\n"
		"Or type a note with an accent: café, déjà vu, Zürich.");
	atom_min_size(notes, 0, 76);
	atom_separator_add(col);

	atom_widget *capture = atom_box_add(col, ATOM_HORIZONTAL);
	d->capture_button = atom_button_add(capture, "Try capture");
	d->capture_status = atom_label_add(capture, "");
	atom_style(d->capture_status, "pill");
	atom_on(d->capture_button, ATOM_CLICKED, toggle_capture, d);
	atom_on(win, ATOM_SHORTCUTS_INHIBIT_CHANGED, capture_status, d);
	atom_win_key_filter_set(win, capture_key, d);
	capture_status(win, d);

	d->count = atom_label_add(col, "Not pressed yet.");
	atom_style(d->count, "info");

	atom_widget *row = atom_box_add(col, ATOM_HORIZONTAL);
	atom_widget *press = atom_button_add(row, "Press me");
	atom_style(press, "accent");
	atom_on(press, ATOM_CLICKED, on_count, d);
	atom_widget *reset = atom_button_add(row, "Reset");
	atom_on(reset, ATOM_CLICKED, on_reset, d);
	atom_tooltip_set(reset, "Reset the counter");
	atom_scope_key(row, ATOM_MOD_CTRL, ATOM_KEY_R, on_reset, d);
	atom_widget *gap = atom_box_add(row, ATOM_HORIZONTAL);
	atom_expand(gap, 1, 0);
	atom_widget *close = atom_button_add(row, "Close");
	atom_on(close, ATOM_CLICKED, on_close, NULL);

	/* Escape dismisses this little window; Ctrl+Q quits, as in every
	 * Tamlinux program (keys/keybindings.md). */
	atom_win_key(win, 0, ATOM_KEY_ESC, on_close, NULL);
	atom_win_key(win, ATOM_MOD_CTRL, ATOM_KEY_Q, on_quit, NULL);
	atom_focus(press);
}

static int screenshot(const char *path, unsigned scale120)
{
	struct demo d = { 0 };
	atom_widget *win = atom_win_offscreen(650, 610, scale120);
	if (win == NULL) {
		fprintf(stderr, "atom-demo: cannot make an offscreen window\n");
		return 1;
	}
	build(win, &d);
	const struct atom_surface *s = atom_win_render(win);
	FILE *f = fopen(path, "wb");
	if (s == NULL || f == NULL) {
		fprintf(stderr, "atom-demo: cannot write %s\n", path);
		if (f != NULL)
			fclose(f);
		return 1;
	}
	fprintf(f, "P6\n%d %d\n255\n", s->w, s->h);
	for (int y = 0; y < s->h; y++) {
		for (int x = 0; x < s->w; x++) {
			uint32_t p = s->px[(size_t)y * (size_t)s->stride + (size_t)x];
			unsigned char rgb[3] = { (unsigned char)(p >> 16),
				(unsigned char)(p >> 8), (unsigned char)p };
			fwrite(rgb, 1, 3, f);
		}
	}
	int bad = fclose(f) != 0;
	atom_shutdown();
	return bad;
}

static bool quit_timer(void *data)
{
	(void)data;
	atom_quit(0);
	return false;
}

int main(int argc, char **argv)
{
	const char *shot = NULL;
	unsigned scale120 = 120;
	long exit_after = -1;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-v") == 0) {
			printf("atom-demo %s\n", atom_version());
			return 0;
		} else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
			shot = argv[++i];
		} else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) {
			scale120 = (unsigned)strtoul(argv[++i], NULL, 10);
		} else if (strcmp(argv[i], "--exit-after") == 0 && i + 1 < argc) {
			exit_after = strtol(argv[++i], NULL, 10);
		} else {
			fprintf(stderr, "usage: atom-demo [--screenshot FILE.ppm "
				"[--scale 120..960]] [--exit-after MS] [--version]\n");
			return strcmp(argv[i], "--help") == 0 ? 0 : 2;
		}
	}
	if (atom_init() != 0)
		return 1;
	if (shot != NULL)
		return screenshot(shot, scale120);

	struct demo d = { 0 };
	char win_title[64];
	snprintf(win_title, sizeof(win_title), "tam-atom demo %s", atom_version());
	atom_widget *win = atom_win_add(win_title, "org.tamlinux.atom-demo",
		650, 610);
	if (win == NULL) {
		fprintf(stderr, "atom-demo: %s\n", atom_error());
		return 1;
	}
	build(win, &d);
	if (exit_after >= 0)
		atom_loop_timer(atom_main_loop(), (uint64_t)exit_after, quit_timer,
			NULL);
	int code = atom_run();
	atom_shutdown();
	return code;
}
