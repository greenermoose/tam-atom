/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "play.h"

static const struct palette {
	const char *name, *bg, *surface, *accent;
} palettes[] = {
	{ "Tamarack", "#0f1410", "#18201a", "#e2b44a" },
	{ "Northern Ice", "#101824", "#19283b", "#8bd5f3" },
	{ "Orchid", "#1d1327", "#2d1d37", "#e1acef" },
	{ "Dune", "#201910", "#35291b", "#efc488" },
	{ "Ember", "#221513", "#37231d", "#f4aa8f" },
	{ "Deep Sea", "#0b2023", "#123034", "#85dec7" },
	{ "Blue Hour", "#15172a", "#222641", "#b7bdff" },
	{ "Wild Rose", "#21151d", "#352432", "#f4a8cb" },
};

#define PALETTE_COUNT (sizeof(palettes) / sizeof(palettes[0]))

struct lab {
	atom_widget *list, *preview;
	unsigned density;
};

static void apply(struct lab *lab)
{
	size_t index = atom_list_selected_get(lab->list);
	if (index == ATOM_LIST_NONE)
		index = 0;
	const struct palette *p = &palettes[index];
	static const int spacing[] = { 3, 6, 10 };
	static const char *density[] = { "Compact", "Standard", "Roomy" };
	struct atom_theme theme;
	atom_theme_defaults(&theme);
	char overlay[512];
	snprintf(overlay, sizeof(overlay),
		"[palette]\nbg=%s\nsurface=%s\naccent=%s\n"
		"[metrics]\nspacing=%d\npadding=%d\n"
		"[style]\nbutton.accent.border=accent\n",
		p->bg, p->surface, p->accent, spacing[lab->density], spacing[lab->density] + 4);
	atom_theme_load_string(&theme, overlay);
	atom_theme_set(&theme);
	char text[128];
	snprintf(text, sizeof(text), "%s · %s · %s", p->name, density[lab->density], p->accent);
	atom_label_text_set(lab->preview, text);
}

static void selected(atom_widget *w, void *data)
{
	(void)w;
	apply(data);
}

static void next_palette(atom_widget *w, void *data)
{
	(void)w;
	struct lab *lab = data;
	atom_list_selected_set(lab->list, (atom_list_selected_get(lab->list) + 1) % PALETTE_COUNT);
}

static void next_density(atom_widget *w, void *data)
{
	(void)w;
	struct lab *lab = data;
	lab->density = (lab->density + 1) % 3;
	apply(lab);
}

static void reset(atom_widget *w, void *data)
{
	(void)w;
	struct lab *lab = data;
	lab->density = 1;
	if (atom_list_selected_get(lab->list) == 0)
		apply(lab);
	else
		atom_list_selected_set(lab->list, 0);
}

static void build_row(atom_widget *row, void *data)
{
	(void)data;
	atom_widget *label = atom_label_add(row, "");
	atom_expand(label, 1, 0);
	atom_data_set(row, label);
}

static void fill_row(atom_widget *row, size_t index, void *data)
{
	(void)data;
	atom_label_text_set(atom_data_get(row), palettes[index].name);
}

int main(int argc, char **argv)
{
	bool smoke = false;
	int args = play_args(argc, argv, "Palette Lab: mix colors and spacing in a live preview.", &smoke);
	if (args != 0)
		return args < 0 ? 2 : 0;
	if (atom_init() != 0)
		return 1;
	atom_widget *win = play_window("Palette Lab", "org.tamlinux.palette-lab", 545, 325);
	if (win == NULL) {
		atom_shutdown();
		return 1;
	}

	struct lab lab = { .density = 1 };
	atom_style(atom_label_add(win, "Palette Lab"), "title");
	atom_label_add(win, "Choose a palette, then try the three spacing settings.");
	atom_widget *body = atom_box_add(win, ATOM_HORIZONTAL);
	atom_box_padding_set(body, 0);
	atom_expand(body, 1, 1);
	lab.list = atom_list_add(body, 31, build_row, fill_row, NULL);
	atom_min_size(lab.list, 165, 80);
	atom_expand(lab.list, 1, 0);
	atom_list_count_set(lab.list, PALETTE_COUNT);

	atom_widget *preview = atom_box_add(body, ATOM_VERTICAL);
	atom_expand(preview, 1, 1);
	atom_style(atom_label_add(preview, "Live preview"), "heading");
	lab.preview = atom_label_add(preview, "");
	atom_style(lab.preview, "info");
	atom_separator_add(preview);
	atom_widget *next = atom_button_add(preview, "Next palette");
	atom_style(next, "accent");
	atom_on(next, ATOM_CLICKED, next_palette, &lab);
	atom_widget *density = atom_button_add(preview, "Change spacing");
	atom_on(density, ATOM_CLICKED, next_density, &lab);
	atom_widget *defaults = atom_button_add(preview, "Reset");
	atom_style(defaults, "flat");
	atom_on(defaults, ATOM_CLICKED, reset, &lab);
	atom_on(lab.list, ATOM_SELECTED, selected, &lab);
	atom_list_selected_set(lab.list, 0);
	atom_focus(lab.list);

	if (smoke) {
		atom_emit(next, ATOM_CLICKED);
		atom_emit(density, ATOM_CLICKED);
		if (atom_list_selected_get(lab.list) != 1 || lab.density != 2 ||
		    atom_theme_palette(atom_theme_get(), "accent") != ATOM_RGB(139, 213, 243) ||
		    atom_theme_core_metric(atom_theme_get(), "spacing") != 10) {
			atom_shutdown();
			return 1;
		}
		atom_emit(defaults, ATOM_CLICKED);
		if (atom_list_selected_get(lab.list) != 0 || lab.density != 1) {
			atom_shutdown();
			return 1;
		}
	}
	return play_run(smoke);
}
