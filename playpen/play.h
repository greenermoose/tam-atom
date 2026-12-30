/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ATOM_SANDBOX_PLAY_H
#define ATOM_SANDBOX_PLAY_H

#include <stdio.h>
#include <string.h>

#include <atom/atom.h>

static inline int play_args(int argc, char **argv, const char *description, bool *smoke)
{
	if (argc == 1)
		return 0;
	if (argc == 2 && strcmp(argv[1], "--smoke") == 0) {
		*smoke = true;
		return 0;
	}
	printf("%s\nUsage: %s [--help | --smoke]\n", description, argv[0]);
	return argc == 2 && strcmp(argv[1], "--help") == 0 ? 1 : -1;
}

static void play_close(atom_widget *w, void *data)
{
	(void)data;
	atom_del(w);
}

static atom_widget *play_window(const char *title, const char *id, int width, int height)
{
	atom_widget *win = atom_win_add(title, id, width, height);
	if (win == NULL)
		fprintf(stderr, "%s: %s\n", title, atom_error());
	else
		atom_win_key(win, 0, ATOM_KEY_ESC, play_close, NULL);
	return win;
}

static bool play_stop(void *data)
{
	(void)data;
	atom_quit(0);
	return false;
}

static inline int play_run(bool smoke)
{
	if (smoke)
		atom_loop_timer(atom_main_loop(), 350, play_stop, NULL);
	int code = atom_run();
	atom_shutdown();
	return code;
}

#endif
