/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <ctype.h>

#include "play.h"

static const struct message {
	const char *callsign, *intercept, *answer, *hint;
	int shift;
} messages[] = {
	{"CAFÉ", "PHHW DW GDZQ\nRelay log: Café de la gare", "meet at dawn", "MEET", 3},
	{"ZÜRICH", "XYVR XLI PEQT\nRelay log: Zürich HB", "turn the lamp", "TURN", 4},
	{"ÉCHO", "XJJP YMJ RFU\nRelay log: Déjà vu", "seek the map", "SEEK", 5},
};

#define MESSAGE_COUNT (sizeof(messages) / sizeof(messages[0]))

struct game {
	atom_widget *search, *mode, *list, *intercept, *shift, *answer, *scratch, *score, *status;
	size_t visible[MESSAGE_COUNT], count;
	bool solved[MESSAGE_COUNT];
};

static bool equal_prefix(const char *a, const char *b)
{
	for (; *b; a++, b++)
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
			return false;
	return true;
}

static bool matches(const char *callsign, const char *query)
{
	if (*query == '\0')
		return true;
	for (; *callsign; callsign++)
		if (equal_prefix(callsign, query))
			return true;
	return false;
}

static void set_score(struct game *g)
{
	unsigned total = 0;
	for (size_t i = 0; i < MESSAGE_COUNT; i++)
		total += g->solved[i];
	char text[64];
	snprintf(text, sizeof(text), "%u of %zu signals decoded", total, MESSAGE_COUNT);
	atom_label_text_set(g->score, text);
}

static size_t selected(const struct game *g)
{
	size_t row = atom_list_selected_get(g->list);
	return row < g->count ? g->visible[row] : MESSAGE_COUNT;
}

static void show_message(struct game *g)
{
	size_t n = selected(g);
	char hint[128] = "Search for an intercepted callsign.";
	if (n < MESSAGE_COUNT)
		snprintf(hint, sizeof(hint), "Shift each letter back %d. Keep the spaces.",
			messages[n].shift);
	atom_label_text_set(g->shift, hint);
	atom_entry_text_set(g->intercept, n < MESSAGE_COUNT ? messages[n].intercept : "");
	atom_entry_text_set(g->answer, "");
	atom_label_text_set(g->status, n >= MESSAGE_COUNT ? "No matching signals." :
		g->solved[n] ? "Already decoded." : "Awaiting your reply.");
}

static void choose(atom_widget *w, void *data)
{
	(void)w;
	show_message(data);
}

static void build_row(atom_widget *row, void *data)
{
	(void)data;
	atom_data_set(row, atom_label_add(row, ""));
}

static void fill_row(atom_widget *row, size_t index, void *data)
{
	const struct game *g = data;
	atom_label_text_set(atom_data_get(row), messages[g->visible[index]].callsign);
}

enum signal_filter { ALL_SIGNALS, UNDECODED, DECODED };

static void filter(atom_widget *w, void *data)
{
	(void)w;
	struct game *g = data;
	const char *query = atom_entry_text_get(g->search);
	size_t mode = atom_dropdown_selected_get(g->mode);
	size_t current = selected(g);
	size_t row = 0;
	g->count = 0;
	for (size_t i = 0; i < MESSAGE_COUNT; i++)
		if ((mode == ALL_SIGNALS || g->solved[i] == (mode == DECODED)) &&
		    matches(messages[i].callsign, query)) {
			if (i == current)
				row = g->count;
			g->visible[g->count++] = i;
		}
	atom_list_count_set(g->list, g->count);
	if (g->count != 0)
		atom_list_selected_set(g->list, row);
	show_message(g);
}

static void check(atom_widget *w, void *data)
{
	(void)w;
	struct game *g = data;
	size_t n = selected(g);
	if (n == MESSAGE_COUNT)
		return;
	const char *answer = atom_entry_text_get(g->answer);
	while (*answer == ' ')
		answer++;
	size_t len = strlen(messages[n].answer);
	if (equal_prefix(answer, messages[n].answer) &&
	    answer[len + strspn(answer + len, " ")] == '\0') {
		g->solved[n] = true;
		set_score(g);
		if (atom_dropdown_selected_get(g->mode) == UNDECODED)
			filter(NULL, g);
		atom_label_text_set(g->status, "Signal decoded.");
	} else {
		atom_label_text_set(g->status, "That reply doesn't match. Try again.");
	}
}

static void hint(atom_widget *w, void *data)
{
	(void)w;
	struct game *g = data;
	size_t n = selected(g);
	if (n < MESSAGE_COUNT) {
		char text[64];
		snprintf(text, sizeof(text), "First decoded word: %s", messages[n].hint);
		atom_label_text_set(g->status, text);
	}
}

static void reset(atom_widget *w, void *data)
{
	(void)w;
	struct game *g = data;
	memset(g->solved, 0, sizeof(g->solved));
	atom_dropdown_selected_set(g->mode, ALL_SIGNALS);
	atom_entry_text_set(g->search, "");
	atom_entry_text_set(g->scratch, "");
	set_score(g);
	atom_list_selected_set(g->list, ATOM_LIST_NONE);
	filter(g->search, g);
	atom_focus(g->search);
}

static void reset_result(atom_widget *w, bool accepted, void *data)
{
	if (accepted)
		reset(w, data);
}

static void ask_reset(atom_widget *w, void *data)
{
	atom_confirm(w, "Reset Signal Decoder?",
		"This clears your decoded signals and scratchpad.", "Reset",
		reset_result, data);
}

static void build(atom_widget *win, struct game *g)
{
	atom_style(atom_label_add(win, "Signal Decoder"), "title");
	g->score = atom_label_add(win, "");
	atom_style(g->score, "muted");

	atom_widget *panes = atom_panes_add(win, ATOM_HORIZONTAL);
	atom_expand(panes, 1, 1);
	atom_panes_ratio_set(panes, 0.34);
	atom_widget *signals = atom_panes_first(panes);
	atom_min_size(signals, 165, 0);
	atom_box_padding_set(signals, 0);
	g->search = atom_entry_add(signals);
	atom_style(g->search, "search");
	atom_entry_placeholder_set(g->search, "Find callsign");
	static const char *const modes[] = { "All signals", "Undecoded", "Decoded" };
	g->mode = atom_dropdown_add(signals, modes, sizeof(modes) / sizeof(modes[0]));
	atom_tooltip_set(g->mode, "Filter signals by decoding progress");
	g->list = atom_list_add(signals, 32, build_row, fill_row, g);
	atom_expand(g->list, 1, 1);

	atom_widget *workbench = atom_panes_second(panes);
	atom_expand(workbench, 1, 1);
	atom_box_padding_set(workbench, 0);
	g->shift = atom_label_add(workbench, "");
	atom_style(g->shift, "heading");
	atom_label_wrap_set(g->shift, true);
	g->intercept = atom_text_view_add(workbench);
	atom_entry_editable_set(g->intercept, false);
	atom_min_size(g->intercept, 0, 78);
	g->answer = atom_entry_add(workbench);
	atom_entry_placeholder_set(g->answer, "Type your decoded reply");
	atom_on(g->answer, ATOM_ACTIVATED, check, g);
	g->scratch = atom_text_view_add(workbench);
	atom_expand(g->scratch, 1, 1);
	atom_entry_placeholder_set(g->scratch, "Scratchpad");

	atom_widget *actions = atom_box_add(win, ATOM_HORIZONTAL);
	atom_box_padding_set(actions, 0);
	atom_widget *send = atom_button_add(actions, "Check");
	atom_style(send, "accent");
	atom_on(send, ATOM_CLICKED, check, g);
	atom_widget *reveal = atom_button_add(actions, "Hint");
	atom_widget *restart = atom_button_add(actions, "Reset");
	atom_on(reveal, ATOM_CLICKED, hint, g);
	atom_on(restart, ATOM_CLICKED, ask_reset, g);
	atom_tooltip_set(send, "Check this reply (Enter)");
	atom_tooltip_set(reveal, "Reveal the first decoded word");
	atom_tooltip_set(restart, "Clear progress and start again");
	g->status = atom_label_add(win, "");
	atom_style(g->status, "info");

	atom_on(g->search, ATOM_CHANGED, filter, g);
	atom_on(g->list, ATOM_SELECTED, choose, g);
	atom_on(g->mode, ATOM_SELECTED, filter, g);
	reset(NULL, g);
}

static bool smoke_check(void *data)
{
	struct game *g = data;
	atom_entry_text_set(g->answer, " MEET AT DAWN ");
	atom_emit(g->answer, ATOM_ACTIVATED);
	bool passed = g->solved[0];
	atom_entry_text_set(g->search, "cho");
	passed = passed && g->count == 1 && selected(g) == 2;
	atom_dropdown_selected_set(g->mode, DECODED);
	atom_emit(g->mode, ATOM_SELECTED);
	passed = passed && g->count == 0;
	atom_entry_text_set(g->search, "");
	passed = passed && g->count == 1 && selected(g) == 0;
	atom_entry_text_set(g->scratch, "keep this note");
	reset_result(NULL, false, g);
	passed = passed && g->solved[0] &&
		strcmp(atom_entry_text_get(g->scratch), "keep this note") == 0;
	reset_result(NULL, true, g);
	passed = passed && !g->solved[0] && g->count == MESSAGE_COUNT &&
		*atom_entry_text_get(g->scratch) == '\0';
	atom_quit(passed ? 0 : 1);
	return false;
}

int main(int argc, char **argv)
{
	bool smoke = false;
	int parsed = play_args(argc, argv, "Decode three intercepted signals.", &smoke);
	if (parsed != 0)
		return parsed < 0;
	atom_widget *win = play_window("Signal Decoder", "org.tamlinux.signal-decoder", 700, 480);
	if (win == NULL)
		return 1;
	struct game g = {0};
	build(win, &g);
	if (smoke)
		atom_loop_timer(atom_main_loop(), 350, smoke_check, &g);
	return play_run(false);
}
