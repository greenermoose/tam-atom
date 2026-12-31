/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Theme loading and lookup. */
#include "atom/theme.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <tam.h>

/* Palette and metric names may chain (a metric naming another), but
 * never far; the bound stops a loop in a broken theme. */
#define RESOLVE_DEPTH 4

static struct atom_theme_entry *find(const struct atom_theme *t, char section,
	const char *key)
{
	/* Newest first, so later loads override. */
	for (size_t i = t->n; i-- > 0;)
		if (t->e[i].section == section && strcmp(t->e[i].key, key) == 0)
			return (struct atom_theme_entry *)&t->e[i];
	return NULL;
}

static int put(struct atom_theme *t, char section, const char *key,
	const char *value)
{
	if (strlen(key) >= ATOM_THEME_KEY || strlen(value) >= ATOM_THEME_VALUE)
		return -1;
	struct atom_theme_entry *e = find(t, section, key);
	if (e == NULL) {
		if (t->n >= ATOM_THEME_MAX)
			return -1;
		e = &t->e[t->n++];
		e->section = section;
		snprintf(e->key, sizeof(e->key), "%s", key);
	}
	snprintf(e->value, sizeof(e->value), "%s", value);
	return 0;
}

static int on_pair(void *user, const char *section, const char *name,
	const char *value)
{
	struct atom_theme *t = user;
	char s;
	if (strcmp(section, "palette") == 0)
		s = 'p';
	else if (strcmp(section, "metrics") == 0)
		s = 'm';
	else if (strcmp(section, "style") == 0)
		s = 's';
	else
		return 0; /* unknown sections are for later versions */
	if (put(t, s, name, value) != 0 && t->bad_line == 0)
		t->bad_line = -1;
	return 0;
}

int atom_theme_load_string(struct atom_theme *t, const char *text)
{
	t->bad_line = 0;
	int r = tam_ini_parse_string(text, on_pair, t);
	if (r > 0)
		t->bad_line = r;
	return r;
}

int atom_theme_load_file(struct atom_theme *t, const char *path)
{
	t->bad_line = 0;
	int r = tam_ini_parse_file(path, on_pair, t);
	if (r > 0)
		t->bad_line = r;
	return r;
}

void atom_theme_defaults(struct atom_theme *t)
{
	t->n = 0;
	t->bad_line = 0;
	atom_theme_load_string(t, atom_theme_tamarack_dark);
}

static char *tamlinux_theme_path(void)
{
	const char *xdg = getenv("XDG_STATE_HOME");
	char buf[512];
	int n;
	if (xdg != NULL && xdg[0] == '/') {
		n = snprintf(buf, sizeof(buf), "%s/tamlinux/current/theme/atom.ini", xdg);
	} else {
		const char *home = getenv("HOME");
		if (home == NULL || home[0] == '\0')
			return NULL;
		n = snprintf(buf, sizeof(buf), "%s/.local/state/tamlinux/current/theme/atom.ini", home);
	}
	if (n <= 0 || (size_t)n >= sizeof(buf))
		return NULL;
	return strdup(buf);
}

void atom_theme_load_user(struct atom_theme *t)
{
	atom_theme_defaults(t);
	const char *env = getenv("ATOM_THEME");
	if (env != NULL && env[0] != '\0') {
		int r = atom_theme_load_file(t, env);
		if (r < 0)
			tam_log_warn("atom: theme %s: cannot read it", env);
		else if (r > 0)
			tam_log_warn("atom: theme %s: line %d not understood", env, r);
		return;
	}
	char *state_path = tamlinux_theme_path();
	if (state_path != NULL && access(state_path, R_OK) == 0) {
		int r = atom_theme_load_file(t, state_path);
		if (r > 0)
			tam_log_warn("atom: theme %s: line %d not understood",
				state_path, r);
	}
	free(state_path);
	char *path = tam_xdg_path(TAM_XDG_CONFIG, "atom", "theme.ini", false);
	if (path != NULL && access(path, R_OK) == 0) {
		int r = atom_theme_load_file(t, path);
		if (r != 0)
			tam_log_warn("atom: theme %s: line %d not understood",
				path, r);
	}
	free(path);
}

static bool color_value(const struct atom_theme *t, const char *v,
	atom_color *out, int depth)
{
	if (v[0] == '#')
		return atom_color_parse(v, out);
	if (depth >= RESOLVE_DEPTH)
		return false;
	const struct atom_theme_entry *e = find(t, 'p', v);
	return e != NULL && color_value(t, e->value, out, depth + 1);
}

static bool metric_value(const struct atom_theme *t, const char *v, int *out,
	int depth)
{
	int64_t n = 0;
	if (tam_parse_i64(v, strlen(v), 10, 0, &n) == 0) {
		if (n < -10000 || n > 10000)
			return false;
		*out = (int)n;
		return true;
	}
	if (depth >= RESOLVE_DEPTH)
		return false;
	const struct atom_theme_entry *e = find(t, 'm', v);
	return e != NULL && metric_value(t, e->value, out, depth + 1);
}

/* The style entry for a widget, trying the fallback chain. */
static const char *style_value(const struct atom_theme *t, const char *cls,
	const char *style, const char *state, const char *prop)
{
	char key[ATOM_THEME_KEY];
	const struct atom_theme_entry *e;
	bool has_style = style != NULL && style[0] != '\0';
	bool has_state = state != NULL && state[0] != '\0';
	if (has_style && has_state) {
		snprintf(key, sizeof(key), "%s.%s:%s.%s", cls, style, state, prop);
		if ((e = find(t, 's', key)) != NULL)
			return e->value;
	}
	if (has_style) {
		snprintf(key, sizeof(key), "%s.%s.%s", cls, style, prop);
		if ((e = find(t, 's', key)) != NULL)
			return e->value;
	}
	if (has_state) {
		snprintf(key, sizeof(key), "%s:%s.%s", cls, state, prop);
		if ((e = find(t, 's', key)) != NULL)
			return e->value;
	}
	snprintf(key, sizeof(key), "%s.%s", cls, prop);
	if ((e = find(t, 's', key)) != NULL)
		return e->value;
	return NULL;
}

atom_color atom_theme_color(const struct atom_theme *t, const char *cls,
	const char *style, const char *state, const char *prop)
{
	const char *v = style_value(t, cls, style, state, prop);
	atom_color c = 0;
	if (v != NULL && color_value(t, v, &c, 0))
		return c;
	return 0;
}

int atom_theme_metric(const struct atom_theme *t, const char *cls,
	const char *style, const char *state, const char *prop)
{
	const char *v = style_value(t, cls, style, state, prop);
	int n = 0;
	if (v != NULL && metric_value(t, v, &n, 0))
		return n;
	return 0;
}

bool atom_theme_has_state(const struct atom_theme *t, const char *cls,
	const char *style, const char *state)
{
	char plain[ATOM_THEME_KEY], styled[ATOM_THEME_KEY] = "";
	snprintf(plain, sizeof(plain), "%s:%s.", cls, state);
	if (style != NULL && style[0] != '\0')
		snprintf(styled, sizeof(styled), "%s.%s:%s.", cls, style, state);
	size_t np = strlen(plain), ns = strlen(styled);
	for (size_t i = 0; i < t->n; i++)
		if (t->e[i].section == 's' &&
		    (strncmp(t->e[i].key, plain, np) == 0 ||
		     (ns > 0 && strncmp(t->e[i].key, styled, ns) == 0)))
			return true;
	return false;
}

atom_color atom_theme_palette(const struct atom_theme *t, const char *name)
{
	atom_color c = 0;
	return color_value(t, name, &c, 0) ? c : 0;
}

int atom_theme_core_metric(const struct atom_theme *t, const char *name)
{
	int n = 0;
	return metric_value(t, name, &n, 0) ? n : 0;
}
