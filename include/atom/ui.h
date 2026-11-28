/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Widgets. A widget is created inside its parent and is visible at once;
 * the parent owns it, so deleting a window deletes everything in it.
 *
 *     atom_init();
 *     atom_widget *win = atom_win_add("Hello", "org.tamlinux.hello", 0, 0);
 *     atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
 *     atom_label_add(box, "Hello, world");
 *     atom_widget *ok = atom_button_add(box, "Close");
 *     atom_on(ok, ATOM_CLICKED, on_close, NULL);
 *     return atom_run();
 *
 * Sizes given by the app are logical pixels; tam-atom scales them to the
 * output. Layout follows GTK's measure-then-allocate with minimum and
 * natural sizes, and EFL's expand weights and alignment
 * (ideas/synthesis.md). */
#ifndef ATOM_UI_H
#define ATOM_UI_H

#include <stdbool.h>
#include <stdint.h>

#include "atom/draw.h"
#include "atom/loop.h"
#include "atom/theme.h"

typedef struct atom_widget atom_widget;

enum atom_orient {
	ATOM_HORIZONTAL = 0,
	ATOM_VERTICAL = 1
};

enum atom_align {
	ATOM_FILL = 0,
	ATOM_START,
	ATOM_CENTER,
	ATOM_END
};

enum atom_signal {
	ATOM_CLICKED = 0, /* a button was activated by pointer or key */
	ATOM_CLOSE,       /* a window was asked to close; with no handler
	                     it is deleted, and the last one quits */
	ATOM_DESTROY,     /* the widget is being deleted */
	ATOM_SIGNALS
};

typedef void (*atom_cb)(atom_widget *w, void *data);

/* The application: theme, main loop and (on the first window) the
 * Wayland connection. Returns 0, or -1. */
int atom_init(void);
/* Run the main loop until atom_quit. Returns quit's code. */
int atom_run(void);
void atom_quit(int code);
/* Delete every window and close the connection. */
void atom_shutdown(void);
struct atom_loop *atom_main_loop(void);
const struct atom_theme *atom_theme_get(void);
/* Replace the theme for every window (copied). */
void atom_theme_set(const struct atom_theme *t);
/* The last error, for messages. */
const char *atom_error(void);

/* Windows. w and h are the size to open at in logical pixels, 0 for the
 * content's natural size. NULL when the display cannot be reached. */
atom_widget *atom_win_add(const char *title, const char *app_id, int w, int h);
/* A window that draws into memory and never touches the display, at
 * scale120 / 120 (120 is 1). For tests, and for screenshots. */
atom_widget *atom_win_offscreen(int w, int h, unsigned scale120);
/* Lay out and draw an offscreen window now; its pixels. */
const struct atom_surface *atom_win_render(atom_widget *win);
void atom_win_title_set(atom_widget *win, const char *title);
/* Call cb when the key (an evdev code, ATOM_KEY_*) is pressed with exactly
 * mods (ATOM_MOD_*) held, wherever focus is in the window. Window keys run
 * before the focused widget sees the key. Returns 0, or -1 when full. */
int atom_win_key(atom_widget *win, unsigned mods, uint32_t key, atom_cb cb,
	void *data);
/* A binding for scope and its descendants. The nearest matching scope
 * handles the key before window bindings; deletion removes the binding.
 * The callback receives scope. Escape can use the same mechanism. */
int atom_scope_key(atom_widget *scope, unsigned mods, uint32_t key, atom_cb cb,
	void *data);


/* Boxes lay their children out in a row or a column. */
atom_widget *atom_box_add(atom_widget *parent, enum atom_orient o);
/* Space between children and around them, logical pixels; -1 for the
 * theme's value. */
void atom_box_spacing_set(atom_widget *box, int spacing);
void atom_box_padding_set(atom_widget *box, int padding);

/* Labels show text, on one line (cut with an ellipsis when narrow) or
 * wrapped. Style classes: muted, small, title, heading, accent, danger,
 * info. */
atom_widget *atom_label_add(atom_widget *parent, const char *text);
void atom_label_text_set(atom_widget *label, const char *text);
const char *atom_label_text_get(const atom_widget *label);
void atom_label_wrap_set(atom_widget *label, bool wrap);

/* Buttons emit ATOM_CLICKED. Style classes: accent, danger, flat. */
atom_widget *atom_button_add(atom_widget *parent, const char *text);
void atom_button_text_set(atom_widget *button, const char *text);

/* A thin line across a box (it runs across the box's direction). */
atom_widget *atom_separator_add(atom_widget *parent);

/* Every widget. */
void atom_del(atom_widget *w);
/* Share of spare space across and down (0 takes none). */
void atom_expand(atom_widget *w, int x, int y);
void atom_align(atom_widget *w, enum atom_align x, enum atom_align y);
/* A minimum size in logical pixels (0 for none). */
void atom_min_size(atom_widget *w, int width, int height);
/* A theme style class, such as "accent"; NULL or "" for none. */
void atom_style(atom_widget *w, const char *style);
void atom_visible_set(atom_widget *w, bool visible);
void atom_disabled_set(atom_widget *w, bool disabled);
bool atom_disabled_get(const atom_widget *w);
/* Give w the keyboard focus (when it can take it). */
void atom_focus(atom_widget *w);
bool atom_focused(const atom_widget *w);
/* Run cb on a signal. Several callbacks may watch one signal. Returns 0,
 * or -1 when out of memory. */
int atom_on(atom_widget *w, enum atom_signal sig, atom_cb cb, void *data);
/* Send a signal as if it happened (ATOM_CLICKED to a button, ...). */
void atom_emit(atom_widget *w, enum atom_signal sig);
atom_widget *atom_parent(const atom_widget *w);
atom_widget *atom_window(const atom_widget *w);
void atom_data_set(atom_widget *w, void *data);
void *atom_data_get(const atom_widget *w);
/* The widget's place in its window, in device pixels (for tests). */
struct atom_rect atom_geometry(const atom_widget *w);

#endif
