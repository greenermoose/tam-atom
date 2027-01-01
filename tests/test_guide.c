/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "check.h"
#include "atom/atom.h"
#include "win.h"
#include <string.h>
#include <stdlib.h>

void atom__test_key(atom_widget *, uint32_t, bool);

static void tap(atom_widget *win, uint32_t key)
{
	atom__test_key(win, key, true);
	atom__test_key(win, key, false);
}

static void show(void *owner)
{
	static const tam_tui_action_t rows[] = {
		{"mark", "Mark a file", {"v"}, 0},
		{"find", "Find a word", {"Ctrl+F", "/"}, 0},
	};
	CHECK(!atom_guide_open(owner, &(tam_guide_t){
		.program = "demo", .version = "1", .context = "Files",
		.extra = rows, .count = 2 }));
}

int main(void)
{
	setenv("TAM_GUIDE_BIN", "/nonexistent", 1);
	CHECK(!atom_init());
	atom_widget *win = atom_win_offscreen(720, 520, 120);
	atom_widget *owner = atom_button_add(win, "Open");
	atom_guide_bind(owner, show, owner);
	atom_widget *body = atom_dialog_add(owner, 300, NULL, NULL);
	atom_widget *entry = atom_entry_add(body);
	atom_entry_text_set(entry, "Unfinished");
	atom_dialog_open(body, entry);
	atom_widget *under = atom__win(win)->modal;
	atom__win(win)->wl.guide(owner);
	CHECK(atom__win(win)->modal != under);
	CHECK(atom_win_render(win));
	tap(win, ATOM_KEY_SLASH);
	tap(win, ATOM_KEY_G);
	CHECK(atom__win(win)->modal != under);
	tap(win, ATOM_KEY_ESC);
	tap(win, ATOM_KEY_ENTER);
	CHECK(atom_win_render(win));
	tap(win, ATOM_KEY_ESC);
	CHECK(atom__win(win)->modal != under);
	tap(win, ATOM_KEY_Q);
	CHECK(atom__win(win)->modal == under);
	CHECK(atom_focused(entry));
	CHECK(!strcmp(atom_entry_text_get(entry), "Unfinished"));
	atom_dialog_close(body, false);
	CHECK(!atom__win(win)->modal);
	atom_del(win);
	atom_shutdown();
	CHECK_DONE("Guide");
}
