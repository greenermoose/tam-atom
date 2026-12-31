/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Themes are data. A theme is INI text (parsed with libtam's tam_ini) in
 * three sections:
 *
 *   [palette]  core colours by name: bg, surface, fg, accent, ...
 *   [metrics]  core sizes in logical pixels: spacing, padding, radius, ...
 *   [style]    per-widget values, as class[.style][:state].property,
 *              for example button.accent:hover.bg = #f0c45a. A value is a
 *              colour (#rrggbb, #rrggbbaa), a number, or the name of a
 *              palette colour or metric.
 *
 * A lookup tries class.style:state.prop, class.style.prop,
 * class:state.prop and class.prop, in that order: EFL's colour classes
 * that point at palette variables, with GTK-like style classes and
 * LVGL-like states (ideas/synthesis.md). The built-in Tamarack dark
 * theme is complete, so a user file only lists what it changes. */
#ifndef ATOM_THEME_H
#define ATOM_THEME_H

#include <stdbool.h>
#include <stddef.h>

#include "atom/draw.h"

#define ATOM_THEME_KEY 64
#define ATOM_THEME_VALUE 64
#define ATOM_THEME_MAX 512

struct atom_theme_entry {
	char section; /* 'p' palette, 'm' metrics, 's' style */
	char key[ATOM_THEME_KEY];
	char value[ATOM_THEME_VALUE];
};

struct atom_theme {
	struct atom_theme_entry e[ATOM_THEME_MAX];
	size_t n;
	int bad_line; /* first rejected line of the last load, 0 if none */
};

/* The built-in Tamarack dark theme, as INI text. */
extern const char atom_theme_tamarack_dark[];

/* Reset t to the built-in theme. */
void atom_theme_defaults(struct atom_theme *t);
/* Apply INI text or a file over what t has. Later entries win. Returns 0,
 * the first bad line number (the good lines still apply), or -1 when the
 * file cannot be read. */
int atom_theme_load_string(struct atom_theme *t, const char *text);
int atom_theme_load_file(struct atom_theme *t, const char *path);
/* Defaults, then $ATOM_THEME if set, else
 * $XDG_STATE_HOME/tamlinux/current/theme/atom.ini (if it exists) followed by
 * $XDG_CONFIG_HOME/tamlinux/atom/theme.ini (if it exists). */
void atom_theme_load_user(struct atom_theme *t);

/* A style value for a widget class. style and state may be NULL. */
atom_color atom_theme_color(const struct atom_theme *t, const char *cls,
	const char *style, const char *state, const char *prop);
int atom_theme_metric(const struct atom_theme *t, const char *cls,
	const char *style, const char *state, const char *prop);
/* Whether the theme has any value of its own for a class in this state. */
bool atom_theme_has_state(const struct atom_theme *t, const char *cls,
	const char *style, const char *state);
/* A palette colour or metric by its core name (black or 0 if absent). */
atom_color atom_theme_palette(const struct atom_theme *t, const char *name);
int atom_theme_core_metric(const struct atom_theme *t, const char *name);

#endif
