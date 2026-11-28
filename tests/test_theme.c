/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Themes: the built-in Tamarack values, the lookup chain, overrides,
 * and bad input. */
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "atom/theme.h"

static struct atom_theme T;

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

	CHECK_DONE("test_theme");
}
