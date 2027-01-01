/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What a document window has around the document: a status line, a find bar
 * that also asks for a line number or a name, and the Commands menu. */
#ifndef ATOM_BARS_H
#define ATOM_BARS_H

#include "atom/ui.h"
#include <tam_guide.h>

/* atom_guide_bind names the function that opens the window's Guide. It runs
 * on a Meta+G request, and on g or Ctrl+G when nothing in the window used the
 * key. The Guide borrows the spec strings and action table until closed;
 * opening it again closes it. */
void atom_guide_bind(atom_widget *owner, void (*show)(void *), void *data);
int atom_guide_open(atom_widget *owner, const tam_guide_t *spec);
void atom_guide_refresh(atom_widget *owner);

/* One line of small text. The right part always shows whole; the left part
 * is cut with an ellipsis. Style class: alert. */
atom_widget *atom_status_add(atom_widget *parent);
void atom_status_set(atom_widget *status, const char *left, const char *right);
const char *atom_status_left_get(const atom_widget *status);
const char *atom_status_right_get(const atom_widget *status);

/* What a key makes of the text in a field: Tab completes, Up and Down go
 * through earlier lines. key is an ATOM_KEY_* value. Write the new text to
 * out and return true, or return false to leave it. */
typedef bool (*atom_line_edit_cb)(atom_widget *from, uint32_t key, bool shift,
	const char *text, char *out, size_t cap, void *data);
#define ATOM_LINE_MAX 4096

struct atom_find_bar_model {
	/* The text changed by typing. May be NULL. */
	void (*changed)(atom_widget *bar, const char *text, void *data);
	/* Enter, with the text; or NULL for Escape and the close button. The bar
	 * stays open after Enter, and is already closed after NULL. */
	void (*done)(atom_widget *bar, const char *text, void *data);
	/* The arrow buttons, Shift+Enter (back) and Down or Up. May be NULL, and
	 * then there are no buttons. */
	void (*step)(atom_widget *bar, bool back, void *data);
	void *data;
	/* Tab and Shift+Tab, and Up and Down when no arrow buttons show or the
	 * line is empty. May be NULL. */
	atom_line_edit_cb edit;
};

/* A row with a label, a field and a note, hidden until it is opened. The
 * model is copied. */
atom_widget *atom_find_bar_add(atom_widget *parent,
	const struct atom_find_bar_model *model);
/* Show it with the field selected for typing. steps shows the arrow buttons.
 * Opening an open bar changes its label and text. */
void atom_find_bar_open(atom_widget *bar, const char *label, const char *text,
	bool steps);
/* Hide it, and give the focus to the first widget beside it that takes the
 * keyboard: put the bar in the same box as the document. Does not call
 * done. */
void atom_find_bar_close(atom_widget *bar);
bool atom_find_bar_is_open(const atom_widget *bar);
const char *atom_find_bar_text_get(const atom_widget *bar);
/* A few words after the field, such as "3 of 12". */
void atom_find_bar_note_set(atom_widget *bar, const char *note);

/* The Commands menu lists what the program can do, with the key for each,
 * and runs the one chosen. Typing narrows the list. */
struct atom_command {
	const char *id;
	const char *label;
	const char *keys; /* as shown to people, or NULL */
};
typedef void (*atom_command_cb)(atom_widget *owner, const char *id, void *data);
/* Takes over the owner's window until a command is chosen or Escape. The
 * commands are copied. chosen runs after closing, and not at all when
 * nothing was chosen. Returns -1 if it cannot be opened, including when a
 * dialog is already open. */
int atom_commands_open(atom_widget *owner, const struct atom_command *commands,
	size_t count, atom_command_cb chosen, void *data);
/* The same under another heading, such as the name the commands are for. */
int atom_commands_open_for(atom_widget *owner, const char *heading,
	const struct atom_command *commands, size_t count, atom_command_cb chosen,
	void *data);

/* A Commands menu that also takes a whole line, such as "open notes.txt". */
struct atom_command_line {
	/* Whether to run the text as it is, although commands match it. It is
	 * also run when none does. May be NULL. */
	bool (*takes)(const char *text, void *data);
	atom_line_edit_cb edit; /* Tab and Shift+Tab, or NULL */
	/* After closing, as chosen. */
	void (*run)(atom_widget *owner, const char *text, void *data);
};
int atom_commands_open_line(atom_widget *owner, const char *heading,
	const struct atom_command *commands, size_t count,
	const struct atom_command_line *line, atom_command_cb chosen, void *data);

#endif
