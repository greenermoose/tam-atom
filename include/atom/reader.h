/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A reader shows a document of any length: wrapped prose with headings,
 * lists, quotes, code, tables and links, or plain text in a fixed-width
 * font. It lays out only the rows on the screen, starting from a byte, so a
 * large log opens as fast as a note.
 *
 * The text stays with the app, which gives out pieces of it by offset. The
 * styles, links and blocks are the tables that libtam-render's reader forms
 * make (tam_render_markdown_reader, tam_render_html_reader); only their
 * types are used here. A place in the document is the byte a row starts at. */
#ifndef ATOM_READER_H
#define ATOM_READER_H

#include <tam_key.h>
#include <tam_render.h>

#include "atom/ui.h"

struct atom_reader_model {
	/* Copy up to cap bytes at offset at. Returns the number copied, 0 at
	 * the end. */
	size_t (*read)(void *data, off_t at, char *buf, size_t cap);
	/* Bytes there are now. */
	off_t (*size)(void *data);
	/* The rest may be NULL. Add marks in the line that starts at line, in
	 * order: TAM_RENDER_STYLE_SEARCH, or SEARCH_CUR for the current one. */
	void (*marks)(void *data, off_t line, struct tam_render_styles *out);
	/* A click on the row that starts at row, and on a link or -1. */
	void (*click)(void *data, off_t row, ssize_t link);
	/* The pointer is over a link, or no longer (-1). */
	void (*hover)(void *data, ssize_t link);
	/* A key press while the reader has the focus, repeats included. Return
	 * true when used; otherwise arrows, paging, Home, End, Ctrl+A and
	 * Ctrl+C do the usual. */
	bool (*key)(void *data, const tam_key_event_t *key);
	/* Another number of fixed-width characters fits across, also when the
	 * reader gets its first size: time to render tables again and call
	 * atom_reader_tables_set. It runs during layout, so change no other
	 * widget's size. */
	void (*columns)(void *data, int columns);
	void *data;
	/* Return true to draw this preformatted row without its code panel,
	 * using the supplied ink. The offset identifies the logical line. */
	bool (*illustration)(void *data, off_t line, atom_color *ink);
};

/* The model is copied. Scrolling by the user emits ATOM_CHANGED. */
atom_widget *atom_reader_add(atom_widget *parent,
	const struct atom_reader_model *model);
/* The tables of the document, which must stay until the next call. With
 * NULL blocks it is plain text in the fixed-width font. */
void atom_reader_tables_set(atom_widget *reader,
	const struct tam_render_styles *styles,
	const struct tam_render_links *links,
	const struct tam_render_blocks *blocks);
/* The text, the tables' content or the marks changed. */
void atom_reader_refresh(atom_widget *reader);

/* The first row shown. Setting it puts the row at the top edge, or as near
 * as the end of the document allows. */
off_t atom_reader_top_get(const atom_widget *reader);
void atom_reader_top_set(atom_widget *reader, off_t row);
/* Mark one row and one link as the current ones; -1 for none. */
void atom_reader_current_set(atom_widget *reader, off_t row, ssize_t link);
/* Plain text only: wrap long lines (the default), or cut them and show them
 * from a column on. */
void atom_reader_wrap_set(atom_widget *reader, bool wrap);
void atom_reader_column_set(atom_widget *reader, int column);
/* Show one continuous column (default) or a two-column spread.
 * A heading block with level zero is rendered as a small section label. */
void atom_reader_flow_set(atom_widget *reader, int columns);
/* Text size in percent, from 50 to 300. */
void atom_reader_zoom_set(atom_widget *reader, int percent);
int atom_reader_zoom_get(const atom_widget *reader);

/* Rows, for programs that move by them. Offsets given are row starts or
 * the end, except for align, which finds the row that shows a byte. next
 * returns false at the end. back goes up a number of rows, page_back as far
 * as fills the view above end. */
bool atom_reader_next(atom_widget *reader, off_t row, off_t *next);
off_t atom_reader_back(atom_widget *reader, off_t end, int rows);
off_t atom_reader_page_back(atom_widget *reader, off_t end);
off_t atom_reader_align(atom_widget *reader, off_t byte);
/* The rows wholly in view, from the top; returns how many there are. at_end
 * says whether the last row of the document is among them. */
size_t atom_reader_rows(atom_widget *reader, off_t *rows, size_t cap,
	bool *at_end);
/* Fixed-width characters that fit across a document, for rendering its
 * tables. The same with and without blocks; plain text has more room. */
int atom_reader_columns(atom_widget *reader);

/* The selected text, as UTF-8 to free, or NULL when nothing is. */
bool atom_reader_selection_get(const atom_widget *reader, off_t *start,
	off_t *end);
void atom_reader_selection_set(atom_widget *reader, off_t start, off_t end);
char *atom_reader_selection_text(atom_widget *reader, size_t *len);
/* Put the selection on the clipboard. Returns -1 when there is none. */
int atom_reader_copy(atom_widget *reader);

#endif
