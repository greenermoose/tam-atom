/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A window's private state: the Wayland window (or offscreen pixels),
 * its size and scale, damage, fonts, input state and window keys. */
#ifndef ATOM_UI_WIN_H
#define ATOM_UI_WIN_H

#include "atom/keys.h"
#include "atom/wl.h"
#include "frame.h"
#include "internal.h"

#define ATOM_WIN_FONTS 12
#define ATOM_WIN_KEYS 32

struct atom_popup_state {
	struct atom_wl_window wl;
	atom_widget *anchor, *tip_target;
	struct atom_rect anchor_device, rect;
	char *tip_text;
	int timer, width, height;
	size_t row, first;
	double pointer_x, pointer_y;
	bool menu, dirty, mapped, local, inside, pressed, explicit_tip;
};

struct atom_win {
	bool offscreen;
	struct atom_wl_window wl;
	bool wl_open, configured;
	uint32_t *offpx;          /* offscreen pixels */
	int req_w, req_h;         /* asked for at creation, logical */
	int lw, lh;               /* logical size */
	int w, h;                 /* device size */
	unsigned scale120;
	bool need_layout;
	bool scheduled, configure_pending;
	bool measuring_fit;
	bool fit_height_only;
	bool auto_fit;
	int fit_min_w;
	struct atom_layer_panel panel; /* edge 0: not a panel */
	bool panel_measured;
	atom_prepare_layout_cb prepare_layout;
	void *prepare_layout_data;
	struct atom_damage damage;    /* to draw in the next frame */
	struct atom_frames frames;    /* keeps both buffers current */
	atom_widget *shift_widget;    /* its rows move in the next frame */
	struct atom_shift shift;
	char *title;
	atom_widget *focus, *hover, *grab, *modal;
	uint32_t grab_button;      /* the button whose press took grab */
	struct atom_popup_state popup;
	atom_widget *local_layout;
	int pointer_x, pointer_y;
	bool pointer_inside, reveal_focus;
	bool waiting_resize, preserve_hover;
	struct atom_rect hover_before;
	atom_surface_hover_cb surface_hover;
	void *surface_hover_data;
	atom_widget_hover_cb widget_hover;
	void *widget_hover_data;
	atom_surface_button_cb button_press;
	void *button_press_data;
	atom_surface_press_cb press;
	void *press_data;
	atom_surface_click_cb click;
	void *click_data;
	uint32_t click_button;
	int click_x, click_y;
	int pointer_logical_x, pointer_logical_y;
	bool keyboard_inside;
	struct tam_kbd kbd;
	atom_key_filter_cb key_filter;
	void *key_filter_data;
	int32_t repeat_rate, repeat_delay;
	int repeat_timer;
	uint32_t repeat_code;
	struct {
		enum atom_font_role role;
		int px; /* device pixels */
		struct atom_font font;
		bool ok;
	} fonts[ATOM_WIN_FONTS];
	int nfonts;
	struct {
		atom_widget *scope;
		unsigned mods;
		uint32_t key;
		atom_cb cb;
		void *data;
	} keys[ATOM_WIN_KEYS];
	int nkeys;
};

static inline struct atom_win *atom__win(const atom_widget *w)
{
	return w->root != NULL ? (struct atom_win *)w->root->priv : NULL;
}

/* Lay out and draw what changed (the deferred job). */
void atom__win_update(void *root);
/* Draw the damaged parts of the tree into s. */
void atom__win_paint(atom_widget *root, struct atom_surface *s,
	const struct atom_damage *d);
/* The deepest visible widget at (x, y), device pixels. */
atom_widget *atom__hit(atom_widget *w, int x, int y);
/* The next (or previous) focusable widget after from, wrapping. */
atom_widget *atom__focus_next(atom_widget *root, atom_widget *from,
	bool backward);

atom_widget *atom__focus_direction(atom_widget *root, atom_widget *from,
	uint32_t code);

void atom__dialog_finish(atom_widget *root, bool accepted, bool notify);
void atom__dialog_unref(atom_widget *root, atom_widget *gone);
void atom__layer_popup_unref(atom_widget *gone);
void atom__popup_close(atom_widget *root);
void atom__popup_hover(atom_widget *root, atom_widget *hover);
void atom__tooltip_cancel(atom_widget *root);
void atom__popup_unref(atom_widget *root, atom_widget *gone);
void atom__popup_layout(atom_widget *root);
bool atom__popup_key(atom_widget *root, uint32_t code, bool repeat);
bool atom__popup_parent_button(atom_widget *root, uint32_t button, bool pressed);
bool atom__popup_parent_axis(atom_widget *root, uint32_t axis, double value);
void atom__popup_paint(atom_widget *root, struct atom_surface *surface);
bool atom__test_dropdown_open(atom_widget *dropdown);

#endif
