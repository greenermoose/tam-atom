/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The application: one main loop, one theme, one Wayland connection that
 * every window shares, and the trash of deleted widgets. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tam.h>

#include "win.h"

#define ATOM_APP_WINS 16

struct atom_app_state {
	bool inited;
	bool keep_running;
	tam_loop_t *loop;
	struct atom_theme theme;
	struct atom_wl_display dpy;
	bool dpy_open;
	bool dpy_closed;
	atom_widget *wins[ATOM_APP_WINS];
	int nwins;
	atom_widget *trash;
	char err[256];
};

static struct atom_app_state app;

struct atom_app_state *atom__app(void)
{
	return &app;
}

const struct atom_theme *atom__theme(void)
{
	return &app.theme;
}

const struct atom_theme *atom_theme_get(void)
{
	return &app.theme;
}

/* The main loop exists from first use, before atom_init, as the static loop
 * did before libtam's tam_loop (callers arm timers and watches early). NULL
 * only when it cannot be allocated; the loop calls then fail cleanly. */
struct atom_loop *atom_main_loop(void)
{
	if (!app.loop)
		app.loop = tam_loop_new();
	return app.loop;
}

const char *atom_error(void)
{
	return app.err;
}

int atom_init(void)
{
	if (app.inited)
		return 0;
	tam_loop_t *loop = app.loop;
	memset(&app, 0, sizeof(app));
	app.loop = loop ? loop : tam_loop_new();
	if (!app.loop) {
		snprintf(app.err, sizeof(app.err), "out of memory");
		return -1;
	}
	atom_theme_load_user(&app.theme);
	app.inited = true;
	return 0;
}

void atom_theme_set(const struct atom_theme *t)
{
	if (t != &app.theme)
		memcpy(&app.theme, t, sizeof(app.theme));
	for (int i = 0; i < app.nwins; i++)
		atom__relayout(app.wins[i]);
}

static void watch_display(void);

static void on_display_fd(int fd, unsigned events, void *data)
{
	(void)fd;
	(void)data;
	if (events & (ATOM_FD_READ | ATOM_FD_ERROR)) {
		if (atom_wl_display_dispatch(&app.dpy) != 0) {
			app.dpy_closed = app.dpy.closed;
			snprintf(app.err, sizeof(app.err), "display: %s",
				app.dpy.err[0] ? app.dpy.err : "connection lost");
			tam_log_error("atom: %s", app.err);
			atom_loop_quit(app.loop, 1);
			return;
		}
	}
	watch_display();
}

/* Write what is queued, and watch for writability only while the socket
 * is full. */
static void watch_display(void)
{
	if (!app.dpy_open)
		return;
	int r = atom_wl_display_flush(&app.dpy);
	unsigned want = ATOM_FD_READ | (r == 1 ? ATOM_FD_WRITE : 0);
	atom_loop_watch(app.loop, atom_wl_display_fd(&app.dpy), want,
		on_display_fd, NULL);
}

struct atom_wl_display *atom__display(void);
struct atom_wl_display *atom__display(void)
{
	if (atom_init() != 0)
		return NULL;
	if (app.dpy_open)
		return &app.dpy;
	if (atom_wl_display_open(&app.dpy) != 0) {
		snprintf(app.err, sizeof(app.err), "%s", app.dpy.err);
		return NULL;
	}
	app.dpy_open = true;
	watch_display();
	return &app.dpy;
}

int atom__app_add_win(atom_widget *win);
int atom__app_add_win(atom_widget *win)
{
	if (app.nwins >= ATOM_APP_WINS)
		return -1;
	app.wins[app.nwins++] = win;
	return 0;
}

/* A window is going: forget it, and quit when it was the last one on
 * the display. */
void atom__app_remove_win(atom_widget *win)
{
	for (int i = 0; i < app.nwins; i++) {
		if (app.wins[i] == win) {
			app.wins[i] = app.wins[--app.nwins];
			break;
		}
	}
	bool any = false;
	for (int i = 0; i < app.nwins; i++)
		if (!((struct atom_win *)app.wins[i]->priv)->offscreen)
			any = true;
	if (!any && !app.keep_running && !((struct atom_win *)win->priv)->offscreen)
		atom_loop_quit(app.loop, 0);
}

void atom_keep_running_set(bool keep_running)
{
	if (atom_init() == 0)
		app.keep_running = keep_running;
}

static void empty_trash(void *data)
{
	(void)data;
	while (app.trash != NULL) {
		atom_widget *w = app.trash;
		app.trash = w->next;
		w->next = NULL;
		atom__free_tree(w);
	}
}

void atom__trash(atom_widget *w)
{
	w->next = app.trash;
	app.trash = w;
	atom_loop_defer(app.loop, empty_trash, NULL);
}

struct display_wait {
	void (*fn)(void *data);
	void *data;
};

/* The trash first: deleted windows are closed when they are freed. */
static void ask_display(void *data)
{
	struct display_wait *wait = data;
	empty_trash(NULL);
	if (app.dpy_open)
		(void)atom_wl_display_after(&app.dpy, wait->fn, wait->data);
	free(wait);
}

int atom_display_sync(void (*fn)(void *data), void *data)
{
	if (!app.dpy_open)
		return -1;
	struct display_wait *wait = malloc(sizeof(*wait));
	if (!wait)
		return -1;
	*wait = (struct display_wait){fn, data};
	if (atom_loop_defer(app.loop, ask_display, wait) != 0) {
		free(wait);
		return -1;
	}
	return 0;
}

int atom_run(void)
{
	if (atom_init() != 0)
		return 1;
	tam_loop_reset_quit(app.loop);
	/* Flush before every sleep: requests queued by callbacks and
	 * deferred jobs must reach the compositor. */
	while (!tam_loop_quitting(app.loop)) {
		watch_display();
		atom_loop_iterate(app.loop, -1);
	}
	return tam_loop_exit_code(app.loop);
}

void atom_quit(int code)
{
	atom_loop_quit(app.loop, code);
}

bool atom_display_closed(void)
{
	return app.dpy_closed;
}

void atom_shutdown(void)
{
	if (!app.inited)
		return;
	while (app.nwins > 0)
		atom_del(app.wins[0]);
	empty_trash(NULL);
	if (app.dpy_open) {
		atom_loop_unwatch(app.loop, atom_wl_display_fd(&app.dpy));
		atom_wl_display_close(&app.dpy);
		app.dpy_open = false;
	}
	tam_loop_free(app.loop);
	app.loop = NULL;
	app.inited = false;
}
