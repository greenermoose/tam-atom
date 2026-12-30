/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A grid of fixed-width characters, for programs whose document is made of
 * cells: an editor, a hex view. The program says what is in each cell and
 * what every key and click does. The grid has the font, the colours, the
 * cursor, a scrollbar, accents and Compose, and the clipboard. */
#ifndef ATOM_GRID_H
#define ATOM_GRID_H

#include <tam_key.h>

#include "atom/ui.h"

/* The same numbers as tam_tui_style_t in libtam's tam_tui.h, so that a
 * program can use one table for both of its faces. */
#define ATOM_GRID_RGB(rgb) (0x1000000 | (int)(rgb))
enum atom_grid_attr {
	ATOM_GRID_BOLD = 1u << 0,
	ATOM_GRID_DIM = 1u << 1,
	ATOM_GRID_UNDERLINE = 1u << 2,
	ATOM_GRID_REVERSE = 1u << 3,
	ATOM_GRID_ITALIC = 1u << 4
};
struct atom_grid_style {
	int fg, bg; /* palette number, ATOM_GRID_RGB, or -1 for the theme's */
	unsigned attrs;
};

enum atom_grid_cursor { ATOM_GRID_CURSOR_BAR, ATOM_GRID_CURSOR_BLOCK };

struct atom_grid_model {
	/* Fill the cells, which are all blank before it, and place the cursor.
	 * Runs within atom_grid_refresh, and during layout when another number
	 * of cells fits, so change no other widget's size here. */
	void (*paint)(atom_widget *grid, int rows, int cols, void *data);
	/* The rest may be NULL. A key press while the grid has the focus,
	 * repeats included. False when it is not used. */
	bool (*key)(atom_widget *grid, const tam_key_event_t *key, void *data);
	/* A button or a drag, as a TAM_KEY_MOUSE event with the cell counted
	 * from 1. During a drag the cell can lie outside the grid. */
	void (*mouse)(atom_widget *grid, const tam_key_event_t *mouse, void *data);
	/* The wheel over a cell, counted from 1: lines to go down, or up when
	 * negative. */
	void (*wheel)(atom_widget *grid, int row, int col, int lines, void *data);
	/* The scrollbar: the line to show first. */
	void (*scroll)(atom_widget *grid, size_t first, void *data);
	/* What atom_grid_paste asked for: valid UTF-8, or NULL when there is
	 * nothing to paste. */
	void (*paste)(atom_widget *grid, const char *text, size_t len, void *data);
	void *data;
};

/* The model is copied. */
atom_widget *atom_grid_add(atom_widget *parent,
	const struct atom_grid_model *model);
/* Paint again. Only the cells that differ are drawn. */
void atom_grid_refresh(atom_widget *grid);
/* The whole cells that fit; 0 before the first layout. */
void atom_grid_size_get(const atom_widget *grid, int *rows, int *cols);

/* Only within paint. put writes one character with its combining marks, one
 * or two cells wide; fill writes a blank rectangle. What lies outside the
 * grid is left out. */
void atom_grid_put(atom_widget *grid, int row, int col, int width,
	const char *text, size_t len, struct atom_grid_style style);
void atom_grid_fill(atom_widget *grid, int row, int col, int rows, int cols,
	struct atom_grid_style style);
void atom_grid_cursor_set(atom_widget *grid, int row, int col,
	enum atom_grid_cursor shape);

/* The scrollbar: the line shown first, and the last one that can be. */
void atom_grid_bar_set(atom_widget *grid, size_t first, size_t last);
/* Text size in percent, from 50 to 300. */
void atom_grid_zoom_set(atom_widget *grid, int percent);
int atom_grid_zoom_get(const atom_widget *grid);

/* Put text of any length on the clipboard. False when there is no display to
 * give it to. */
bool atom_grid_copy(atom_widget *grid, const char *text, size_t len);
/* Ask for the clipboard's text. The program that has it may take a moment;
 * then the model's paste is called, once for each call, with NULL when there
 * is no text, it is not UTF-8, or it does not come. */
void atom_grid_paste(atom_widget *grid);

/* What a cell shows, "" past the edge and for the second half of a wide
 * character. False past the edge. For tests, and for reading the grid out. */
bool atom_grid_cell_get(const atom_widget *grid, int row, int col,
	const char **text, struct atom_grid_style *style);
/* False when there is no cursor in view. */
bool atom_grid_cursor_get(const atom_widget *grid, int *row, int *col);

#endif
