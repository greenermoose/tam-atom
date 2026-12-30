/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A list of any length with columns, for programs whose own code decides
 * what a key or a click does: a file manager, a process list. The rows stay
 * with the app, which gives out the ones on the screen as text. Nothing
 * moves by itself but the scrolling; the app says which row is current.
 * For a short list of widgets that picks by itself, see atom_list_add. */
#ifndef ATOM_ROWS_H
#define ATOM_ROWS_H

#include <tam_key.h>

#include "atom/ui.h"

#define ATOM_ROWS_NONE SIZE_MAX
#define ATOM_ROWS_COLUMNS 8

enum atom_rows_ink {
	ATOM_ROWS_NORMAL = 0,
	ATOM_ROWS_MUTED,
	ATOM_ROWS_ACCENT,
	ATOM_ROWS_STRONG,
	ATOM_ROWS_ALERT
};

struct atom_rows_row {
	const char *cells[ATOM_ROWS_COLUMNS]; /* valid until the next call */
	enum atom_rows_ink ink;
	bool marked; /* a bar at the left edge */
};

struct atom_rows_column {
	const char *title;  /* NULL for none; without any there is no heading */
	const char *sample; /* as wide as its text gets; "" for the title only */
	int weight;         /* share of spare width */
	int drop;           /* too narrow: the highest goes first; 0 stays */
	bool right;         /* text at the right edge */
	int sorted;         /* 1 ascending, -1 descending: an arrow */
};

struct atom_rows_model {
	size_t (*count)(void *data);
	/* out is zeroed. */
	void (*row)(void *data, size_t index, struct atom_rows_row *out);
	/* The rest may be NULL. The pointer moved to another row, or the rows
	 * moved under it. */
	void (*hover)(void *data, size_t index);
	/* A left press on a row, or ATOM_ROWS_NONE beside them. again: it is
	 * the second press of a double click, wherever the rows are by now. */
	void (*press)(void *data, size_t index, bool again);
	/* A press on a column's title. */
	void (*title)(void *data, int column);
	/* A key press while the list has the focus, repeats included. Return
	 * true when used. The list itself uses no keys. */
	bool (*key)(void *data, const tam_key_event_t *key);
	void *data;
};

/* The model is copied. */
atom_widget *atom_rows_add(atom_widget *parent,
	const struct atom_rows_model *model);
/* Copied. Without columns, the first cell has the whole width. */
void atom_rows_columns_set(atom_widget *rows,
	const struct atom_rows_column *columns, int count);
/* The rows, or how many there are, changed. */
void atom_rows_refresh(atom_widget *rows);
/* The current row, or ATOM_ROWS_NONE. reveal scrolls it into view; leave it
 * out when the pointer chose the row, which would move it away. */
void atom_rows_current_set(atom_widget *rows, size_t index, bool reveal);
/* Whether this is the list that keys go to: its current row stands out. */
void atom_rows_active_set(atom_widget *rows, bool active);
/* The first rows, if any, that stay while the others scroll. */
void atom_rows_fixed_set(atom_widget *rows, size_t count);
/* A line to show below the rows there are, such as "Empty folder"; NULL for
 * none. */
void atom_rows_note_set(atom_widget *rows, const char *note, bool alert);
/* Rows wholly in view, without the fixed ones; at least 1. */
int atom_rows_page_get(atom_widget *rows);
/* The row at a place as a window's press callbacks give it. */
size_t atom_rows_at(const atom_widget *rows, int x, int y);

#endif
