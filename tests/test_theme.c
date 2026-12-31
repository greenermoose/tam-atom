/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Themes: the built-in Tamarack values, the lookup chain, overrides,
 * and bad input. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "check.h"
#include "atom/theme.h"
#include "atom/ui.h"

static struct atom_theme T;

static int reload_overlay_hits;
static void on_test_reload(struct atom_theme *t, void *data)
{
	(void)data;
	reload_overlay_hits++;
	atom_theme_load_string(t, "[style]\nbutton.custom-tag.radius = 11\n");
}

int main(void)
{
	atom_theme_defaults(&T);
	CHECK(T.bad_line == 0);
	CHECK(atom_theme_palette(&T, "bg") == 0xff0f1410u);
	CHECK(atom_theme_palette(&T, "accent") == 0xffe2b44au);
	CHECK(atom_theme_core_metric(&T, "spacing") == 6);

	/* class.prop, with the value naming a palette colour. */
	CHECK(atom_theme_color(&T, "button", NULL, NULL, "bg") == 0xff18201au);
	/* class:state.prop */
	CHECK(atom_theme_color(&T, "button", NULL, "hover", "bg") == 0xff202a23u);
	/* class.style.prop beats class:state.prop... */
	CHECK(atom_theme_color(&T, "button", "accent", NULL, "fg") == 0xffe2b44au);
	/* ...and class.style:state.prop beats both. */
	CHECK(atom_theme_color(&T, "button", "accent", "hover", "bg") ==
		0xff4d4321u);
	/* A style with no entry falls back to the class. */
	CHECK(atom_theme_color(&T, "button", "nosuch", NULL, "fg") == 0xffe4e6d8u);
	/* Metrics may name core metrics. */
	CHECK(atom_theme_metric(&T, "button", NULL, NULL, "radius") == 4);
	CHECK(atom_theme_metric(&T, "label", "title", NULL, "font") == 17);
	CHECK(atom_theme_metric(&T, "label", NULL, NULL, "font") == 14);
	/* Unknown things are 0, not a crash. */
	CHECK(atom_theme_color(&T, "nosuch", NULL, NULL, "bg") == 0);
	CHECK(atom_theme_metric(&T, "nosuch", NULL, NULL, "x") == 0);

	/* A user file changes only what it names; a palette change reaches
	 * every style that points at it. */
	CHECK(atom_theme_load_string(&T,
		"[palette]\naccent = #ff0000\n[style]\nbutton.radius = 9\n") == 0);
	CHECK(atom_theme_color(&T, "button", "accent", NULL, "fg") == 0xffff0000u);
	CHECK(atom_theme_color(&T, "label", "accent", NULL, "fg") == 0xffff0000u);
	CHECK(atom_theme_metric(&T, "button", NULL, NULL, "radius") == 9);
	CHECK(atom_theme_palette(&T, "bg") == 0xff0f1410u);

	/* Bad lines are reported; the good lines around them still apply;
	 * unknown sections are ignored. */
	int r = atom_theme_load_string(&T,
		"[palette]\nfg = #010203\nthis is not a pair\n[later]\nx = 1\n");
	CHECK(r == 3 && T.bad_line == 3);
	CHECK(atom_theme_palette(&T, "fg") == 0xff010203u);

	/* Names that loop, values that are not colours, and huge numbers
	 * resolve to nothing. */
	atom_theme_load_string(&T, "[palette]\na = b\nb = a\nbad = #12\n"
		"[metrics]\nbig = 99999999\n");
	CHECK(atom_theme_palette(&T, "a") == 0);
	CHECK(atom_theme_palette(&T, "bad") == 0);
	CHECK(atom_theme_core_metric(&T, "big") == 0);

	/* Over-long keys and values are refused, not truncated. */
	char line[300];
	memset(line, 'k', 100);
	strcpy(line + 100, " = 1\n");
	char text[320] = "[metrics]\n";
	strcat(text, line);
	size_t before = T.n;
	atom_theme_load_string(&T, text);
	CHECK(T.n == before && T.bad_line == -1);

	/* A missing file is -1. */
	CHECK(atom_theme_load_file(&T, "/nonexistent/theme.ini") == -1);

	/* The environment picks the user theme. */
	setenv("ATOM_THEME", "/nonexistent/theme.ini", 1);
	atom_theme_load_user(&T);
	CHECK(atom_theme_palette(&T, "accent") == 0xffe2b44au);

	/* Active Tamlinux state theme loads automatically, personal config
	 * overrides it, and live reload picks up theme swaps via inotify. */
	{
		char dir[] = "/tmp/atom-theme-XXXXXX";
		CHECK(mkdtemp(dir) != NULL);
		char state_root[256], cur_dir[256], theme_dir[256], atom_ini[300],
			theme_name[300], cfg_root[256], cfg_tam[256], cfg_atom[256],
			cfg_ini[300];
		snprintf(state_root, sizeof(state_root), "%s/state", dir);
		snprintf(cur_dir, sizeof(cur_dir), "%s/tamlinux/current", state_root);
		snprintf(theme_dir, sizeof(theme_dir), "%s/theme", cur_dir);
		snprintf(atom_ini, sizeof(atom_ini), "%s/atom.ini", theme_dir);
		snprintf(theme_name, sizeof(theme_name), "%s/theme.name", cur_dir);
		snprintf(cfg_root, sizeof(cfg_root), "%s/cfg", dir);
		snprintf(cfg_tam, sizeof(cfg_tam), "%s/tamlinux", cfg_root);
		snprintf(cfg_atom, sizeof(cfg_atom), "%s/atom", cfg_tam);
		snprintf(cfg_ini, sizeof(cfg_ini), "%s/theme.ini", cfg_atom);

		CHECK(mkdir(state_root, 0700) == 0);
		char state_tam[256];
		snprintf(state_tam, sizeof(state_tam), "%s/tamlinux", state_root);
		CHECK(mkdir(state_tam, 0700) == 0);
		CHECK(mkdir(cur_dir, 0700) == 0);
		CHECK(mkdir(theme_dir, 0700) == 0);
		CHECK(mkdir(cfg_root, 0700) == 0);
		CHECK(mkdir(cfg_tam, 0700) == 0);
		CHECK(mkdir(cfg_atom, 0700) == 0);

		FILE *f = fopen(atom_ini, "w");
		CHECK(f != NULL);
		fputs("[palette]\nbg = #112233\naccent = #445566\n", f);
		fclose(f);

		unsetenv("ATOM_THEME");
		setenv("XDG_STATE_HOME", state_root, 1);
		setenv("XDG_CONFIG_HOME", cfg_root, 1);

		atom_theme_load_user(&T);
		CHECK(atom_theme_palette(&T, "bg") == 0xff112233u);
		CHECK(atom_theme_palette(&T, "accent") == 0xff445566u);

		/* Personal config overrides state theme. */
		f = fopen(cfg_ini, "w");
		CHECK(f != NULL);
		fputs("[palette]\naccent = #abcdef\n", f);
		fclose(f);
		atom_theme_load_user(&T);
		CHECK(atom_theme_palette(&T, "bg") == 0xff112233u);
		CHECK(atom_theme_palette(&T, "accent") == 0xffabcdefu);
		unlink(cfg_ini);

		/* Live reload via inotify + overlay callback. */
		CHECK(atom_init() == 0);
		CHECK(atom_theme_palette(atom_theme_get(), "bg") == 0xff112233u);
		CHECK(atom_theme_on_reload(on_test_reload, NULL) == 0);

		f = fopen(atom_ini, "w");
		CHECK(f != NULL);
		fputs("[palette]\nbg = #223344\naccent = #778899\n", f);
		fclose(f);
		f = fopen(theme_name, "w");
		CHECK(f != NULL);
		fputs("tokyo-night\n", f);
		fclose(f);

		atom_loop_iterate(atom_main_loop(), 100);
		CHECK(reload_overlay_hits >= 1);
		CHECK(atom_theme_palette(atom_theme_get(), "bg") == 0xff223344u);
		CHECK(atom_theme_palette(atom_theme_get(), "accent") == 0xff778899u);
		CHECK(atom_theme_metric(atom_theme_get(), "button", "custom-tag", NULL,
			"radius") == 11);
		atom_shutdown();

		unlink(theme_name);
		unlink(atom_ini);
		rmdir(theme_dir);
		rmdir(cur_dir);
		rmdir(state_tam);
		rmdir(state_root);
		rmdir(cfg_atom);
		rmdir(cfg_tam);
		rmdir(cfg_root);
		rmdir(dir);
	}

	CHECK_DONE("test_theme");
}
