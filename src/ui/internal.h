/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What widget classes share: the widget struct, the class table, input
 * events, and the helpers for scaling, fonts, damage and layout. Not
 * installed; apps use atom/ui.h. */
#ifndef ATOM_UI_INTERNAL_H
#define ATOM_UI_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "atom/font.h"
#include "atom/ui.h"

#define ATOM_BTN_LEFT 0x110u
#define ATOM_BTN_RIGHT 0x111u
#define ATOM_BTN_MIDDLE 0x112u

enum atom_ev_type {
	ATOM_EV_ENTER,
	ATOM_EV_LEAVE,
	ATOM_EV_MOTION,
	ATOM_EV_PRESS,
	ATOM_EV_RELEASE, /* inside says whether the pointer is still over it */
	ATOM_EV_SCROLL,
	ATOM_EV_KEY,     /* a key press for the focused widget */
	ATOM_EV_FOCUS_IN,
	ATOM_EV_FOCUS_OUT
};

struct atom_event {
	enum atom_ev_type type;
	int x, y;        /* device pixels, window coordinates */
	uint32_t button; /* evdev BTN_* */
	enum atom_orient axis;
	double delta;    /* device pixels */
	bool inside;
	bool repeat;    /* a synthetic key repeat */
	uint32_t key;    /* evdev KEY_* */
	uint32_t cp;     /* the character the key types, or 0 */
	unsigned mods;   /* ATOM_MOD_* */
};

struct atom_class {
	const char *name; /* the theme class: "button" */
	/* Minimum and natural size along o, in device pixels, for a size
	 * of for_size across it (-1 when not known). */
	void (*measure)(atom_widget *w, enum atom_orient o, int for_size,
		int *min, int *nat);
	/* w->geom is set; place the children. */
	void (*allocate)(atom_widget *w);
	/* Shift cached absolute coordinates when an ancestor scrolls. */
	void (*translate)(atom_widget *w, int dx, int dy);
	/* Draw w (not its children) into s, already clipped to damage. */
	void (*draw)(atom_widget *w, struct atom_surface *s);
	/* Draw above the children, after restoring the parent clip. */
	void (*draw_overlay)(atom_widget *w, struct atom_surface *s);
	/* Handle an event; true when used. */
	bool (*event)(atom_widget *w, const struct atom_event *ev);
	/* Handle a scroll key while holding a sticky hover-grab. */
	bool (*sticky_key)(atom_widget *w, const struct atom_event *ev);
	/* Release a sticky/locked scrollbar grab initiated by clicking or hovering. */
	void (*sticky_release)(atom_widget *w, bool by_click);
	/* Free priv's contents (priv itself is freed by the caller). */
	void (*destroy)(atom_widget *w);
	/* Clip descendants to the viewport. The widget itself can draw and
	 * accept input in the scrollbar gutters. */
	struct atom_rect (*child_clip)(const atom_widget *w);
	const struct atom_class *child_class;
	uint32_t (*cursor)(const atom_widget *w);
	bool single_child;
	bool input_self;
	bool internal_children, internal_slot;
	bool focusable;
	bool container;
	/* Hover shows only where the theme styles it, so entering and
	 * leaving need no redraw otherwise. */
	bool hover_themed;
	/* Tab goes to the widget first, and moves the focus when unused. */
	bool takes_tab;
	/* Every pointer button, and every key again while it is held. */
	bool all_buttons, all_repeat;
};

struct atom_handler {
	enum atom_signal sig;
	atom_cb cb;
	void *data;
	struct atom_handler *next;
};

struct atom_widget {
	const struct atom_class *cls;
	atom_widget *parent, *first, *last, *next, *prev;
	atom_widget *root;
	struct atom_rect geom;
	int expand_x, expand_y;
	unsigned box_center_role;
	enum atom_align align_x, align_y;
	int min_w, min_h; /* logical */
	char style[32];
	bool focusable;
	bool visible, disabled, hover, pressed, focused, dead, overlay;
	char *tooltip;
	struct atom_handler *handlers;
	void *user;
	void *priv;
};

/* Make a widget of cls under parent (NULL for a window), with a zeroed
 * priv of priv_size bytes. NULL when out of memory or when parent cannot
 * hold children. */
atom_widget *atom__new(const struct atom_class *cls, atom_widget *parent,
	size_t priv_size);

/* Logical to device pixels for w's window (rounded), and the theme's
 * metric for w scaled. */
int atom__px(const atom_widget *w, int logical);
int atom__metric(const atom_widget *w, const char *prop);
/* The theme colour for w in its current state. */
atom_color atom__color(const atom_widget *w, const char *prop);
/* The state name the theme sees: disabled, pressed, hover, focus or NULL. */
const char *atom__state(const atom_widget *w);
/* The font for a role at a logical size, scaled for w's window. */
struct atom_font *atom__font(const atom_widget *w, enum atom_font_role role,
	int logical_px);

/* w needs drawing again / its size may have changed. */
void atom__damage(atom_widget *w);
/* Damage only area, clipped as w is. */
void atom__damage_area(atom_widget *w, struct atom_rect area);
/* Ask the next frame to move w's view by dx or dy pixels instead of
 * painting it (src/ui/win.c). False when it cannot, which also drops a move
 * already asked for; then damage the whole of w. */
bool atom__win_shift(atom_widget *w, struct atom_rect view, int64_t dx,
	int64_t dy);
void atom__relayout(atom_widget *w);

/* Measure w with its size hints (minimum size, visibility) applied. */
void atom__measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat);
/* Give w the rectangle r: it fills it, or takes its natural size inside
 * it by its alignment. */
void atom__place(atom_widget *w, struct atom_rect r);
void atom__translate(atom_widget *w, int dx, int dy);

/* Signals. */
void atom__emit(atom_widget *w, enum atom_signal sig);

/* Window internals that widgets reach. */
void atom__win_focus_set(atom_widget *root, atom_widget *w);
void atom__win_unref(atom_widget *root, atom_widget *gone);

/* Shared text input glue. */
void atom__entry_blur(atom_widget *w);
void atom__entry_ime_sync(atom_widget *w);
void atom__entry_ime_batch(atom_widget *w, unsigned before, unsigned after,
	const char *commit, const char *preedit, int32_t cursor);
bool atom__entry_is(const atom_widget *w);
/* Select it all, so that typing replaces it. */
void atom__entry_select_all(atom_widget *w);

/* Widget classes. */
extern const struct atom_class atom__win_class;
extern const struct atom_class atom__box_class;
extern const struct atom_class atom__label_class;
extern const struct atom_class atom__button_class;
extern const struct atom_class atom__separator_class;
extern const struct atom_class atom__scroller_class;
extern const struct atom_class atom__list_class;
extern const struct atom_class atom__canvas_class;
extern const struct atom_class atom__reader_class;
extern const struct atom_class atom__rows_class;
extern const struct atom_class atom__grid_class;
/* A canvas with an input callback takes every pointer button, and so do
 * classes that say it. */
bool atom__takes_buttons(const atom_widget *w);
/* Show w's cursor now if the pointer is over it or w holds it. */
void atom__cursor_refresh(atom_widget *w);
void atom__scroll_reveal_focus(atom_widget *w);

/* The application, shared by every window. */
struct atom_app_state;
struct atom_app_state *atom__app(void);
const struct atom_theme *atom__theme(void);
void atom__trash(atom_widget *w);
/* A window is being deleted (the last one quits). */
void atom__app_remove_win(atom_widget *win);
/* Free a detached subtree now (the trash job). */
void atom__free_tree(atom_widget *w);
/* Whether focus should be drawn: after keyboard use, not after a click
 * (GTK's focus-visible). */
bool atom__focus_visible(const atom_widget *w);
/* Box layout, shared by boxes and windows. */
void atom__box_measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat, enum atom_orient dir, int spacing, int padding);
void atom__box_allocate(atom_widget *w, enum atom_orient dir, int spacing,
	int padding);
/* The direction a box (or a window, a column) lays children out in. */
enum atom_orient atom__box_dir(const atom_widget *w);

#endif
