/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ATOM_UI_SCROLL_H
#define ATOM_UI_SCROLL_H

#include "internal.h"

/* Shared viewport and scrollbar state. Axis arrays use atom_orient. */
struct atom_scroll {
	struct atom_rect view;
	struct atom_rect track[2];
	enum atom_scroll_policy policy[2];
	int64_t extent[2], offset[2];
	double fraction[2];
	unsigned scale;
	int drag; /* zero, or the dragged axis plus one */
	bool sticky; /* true when hover or click-lock auto-grabbed without button held */
	bool locked; /* true when clicked on the thumb: stays grabbed off-track until click */
	bool skip_hover_latch; /* suppress immediate hover re-latch after clicking thumb off */
	int anchor;
	int64_t drag_offset;
	/* Move the content to the new offset and damage what changed. */
	void (*scrolled)(atom_widget *w);
};

int atom__scroll_bar(const atom_widget *w);
void atom__scroll_configure(atom_widget *w, struct atom_scroll *s,
	bool horizontal, bool vertical, int64_t width, int64_t height);
struct atom_rect atom__scroll_clip(const atom_widget *w);
void atom__scroll_translate(atom_widget *w, int dx, int dy);
void atom__scroll_draw(atom_widget *w, struct atom_surface *surface);
bool atom__scroll_event(atom_widget *w, const struct atom_event *ev);
bool atom__scroll_sticky_key(atom_widget *w, const struct atom_event *ev);
void atom__scroll_sticky_release(atom_widget *w, bool by_click);
void atom__scroll_reveal(atom_widget *w, int64_t x, int64_t y,
	int64_t width, int64_t height);

#endif
