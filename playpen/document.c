/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A small Markdown reader from the document view, the status line, the find
 * bar and the Commands menu. */
#include <stdlib.h>

#include "play.h"

static const char sample[] =
	"# A document window\n\n"
	"This is `atom_reader` with the parts around it. Drag to **select**, "
	"press *Ctrl+C* to copy, and click [this link](#the-end).\n\n"
	"- `/` finds, and `n` finds the next one\n"
	"- `+` and `-` change the size of the text, and the lines wrap again when "
	"the window gets another width\n"
	"  - `Ctrl+E` lists the commands\n\n"
	"> Prose wraps here, in the window. libtam-render only says what is what.\n\n"
	"```c\nint main(void)\n{\n\treturn 0;\n}\n```\n\n"
	"| Part | Made by |\n|---|---|\n| Document | `atom_reader_add` |\n"
	"| Status line | `atom_status_add` |\n| Find bar | `atom_find_bar_add` |\n"
	"| Menu | `atom_commands_open` |\n\n---\n\n"
	"## The end\n\nLast words.\n";

static struct {
	const char *source;
	size_t source_len;
	struct tam_render_buf b;
	atom_widget *win, *reader, *status, *bar;
	char find[128];
	off_t hit; /* the current match, or -1 */
} app = { .hit = -1 };

static size_t text_read(void *data, off_t at, char *buf, size_t cap)
{
	(void)data;
	size_t n = (size_t)at < app.b.len ? app.b.len - (size_t)at : 0;
	n = n < cap ? n : cap;
	if (n > 0)
		memcpy(buf, app.b.data + at, n);
	return n;
}

static off_t text_size(void *data)
{
	(void)data;
	return (off_t)app.b.len;
}

static bool match_at(size_t i)
{
	size_t n = strlen(app.find);
	return n > 0 && i + n <= app.b.len && memcmp(app.b.data + i, app.find, n) == 0;
}

static void text_marks(void *data, off_t line, struct tam_render_styles *out)
{
	(void)data;
	off_t n = (off_t)strlen(app.find);
	for (size_t i = (size_t)line; i < app.b.len && app.b.data[i] != '\n'; i++)
		if (match_at(i)) {
			tam_render_styles_push(out, (off_t)i, (off_t)i + n,
				(off_t)i == app.hit ? TAM_RENDER_STYLE_SEARCH_CUR :
				TAM_RENDER_STYLE_SEARCH);
			i += (size_t)n - 1;
		}
}

static void show_place(void)
{
	bool end;
	char right[32];
	atom_reader_rows(app.reader, NULL, 0, &end);
	off_t top = atom_reader_top_get(app.reader);
	if (end)
		snprintf(right, sizeof(right), top == 0 ? "All" : "End");
	else
		snprintf(right, sizeof(right), "%d%%", (int)(top * 100 / (off_t)app.b.len));
	atom_status_set(app.status, "Ctrl+E Commands   / Find   q Quit", right);
}

static void find(bool back)
{
	size_t len = app.b.len;
	size_t from = app.hit >= 0 ? (size_t)app.hit : back ? 0 : len - 1;
	app.hit = -1;
	for (size_t k = 1; k <= len; k++) {
		size_t i = back ? (from + len - k % len) % len : (from + k) % len;
		if (!match_at(i))
			continue;
		app.hit = (off_t)i;
		off_t row = atom_reader_align(app.reader, app.hit);
		atom_reader_top_set(app.reader, atom_reader_back(app.reader, row, 3));
		break;
	}
	atom_find_bar_note_set(app.bar, app.hit >= 0 || app.find[0] == '\0' ? "" : "Not found");
	atom_reader_refresh(app.reader);
	show_place();
}

static void typed(atom_widget *bar, const char *text, void *data)
{
	(void)bar;
	(void)data;
	snprintf(app.find, sizeof(app.find), "%s", text);
	app.hit = -1;
	find(false);
}

static void answered(atom_widget *bar, const char *text, void *data)
{
	(void)data;
	if (text != NULL)
		atom_find_bar_close(bar);
}

static void stepped(atom_widget *bar, bool back, void *data)
{
	(void)bar;
	(void)data;
	find(back);
}

static void run(atom_widget *owner, const char *id, void *data)
{
	(void)owner;
	(void)data;
	int zoom = atom_reader_zoom_get(app.reader);
	if (strcmp(id, "find") == 0)
		atom_find_bar_open(app.bar, "Find:", app.find, true);
	else if (strcmp(id, "next") == 0)
		find(false);
	else if (strcmp(id, "larger") == 0)
		atom_reader_zoom_set(app.reader, zoom + 10);
	else if (strcmp(id, "smaller") == 0)
		atom_reader_zoom_set(app.reader, zoom - 10);
	else if (strcmp(id, "copy") == 0)
		atom_reader_copy(app.reader);
	else
		atom_del(app.win);
}

static const struct atom_command commands[] = {
	{ "find", "Find", "/" }, { "next", "Find next", "n" },
	{ "copy", "Copy the selection", "Ctrl+C" },
	{ "larger", "Larger text", "+" }, { "smaller", "Smaller text", "-" },
	{ "quit", "Quit", "q" },
};

static bool key(void *data, const tam_key_event_t *k)
{
	if (k->type != TAM_KEY_CHAR)
		return false;
	if (k->mods == TAM_MOD_CTRL && k->codepoint == 'e') {
		atom_commands_open(app.reader, commands,
			sizeof(commands) / sizeof(commands[0]), run, data);
		return true;
	}
	for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
		if (k->mods == 0 && commands[i].keys[1] == '\0' &&
		    k->codepoint == (uint32_t)commands[i].keys[0]) {
			run(app.reader, commands[i].id, data);
			return true;
		}
	return false;
}

static void render(void *data, int columns)
{
	(void)data;
	atom_reader_tables_set(app.reader, NULL, NULL, NULL);
	tam_render_buf_free(&app.b);
	tam_render_buf_init(&app.b);
	tam_render_markdown_reader(&app.b, app.source, app.source_len, columns);
	atom_reader_tables_set(app.reader, &app.b.styles, &app.b.links, &app.b.blocks);
}

static void click(void *data, off_t row, ssize_t link)
{
	(void)data;
	atom_reader_current_set(app.reader, row, link);
}

static void hover(void *data, ssize_t link)
{
	(void)data;
	if (link >= 0)
		atom_status_set(app.status, app.b.links.items[link].url, "");
	else
		show_place();
}

static void scrolled(atom_widget *w, void *data)
{
	(void)w;
	(void)data;
	show_place();
}

/* Draw without a display, and write a PPM picture. */
static int picture(const char *path)
{
	const struct atom_surface *s = atom_win_render(app.win);
	show_place();
	s = atom_win_render(app.win);
	FILE *f = fopen(path, "wb");
	if (f == NULL || s == NULL)
		return 1;
	fprintf(f, "P6\n%d %d\n255\n", s->w, s->h);
	for (int y = 0; y < s->h; y++)
		for (int x = 0; x < s->w; x++) {
			uint32_t c = s->px[(size_t)y * (size_t)s->stride + (size_t)x];
			unsigned char rgb[3] = { (unsigned char)(c >> 16),
				(unsigned char)(c >> 8), (unsigned char)c };
			fwrite(rgb, 1, 3, f);
		}
	return fclose(f) == 0 ? 0 : 1;
}

static char *load(const char *path, size_t *len)
{
	FILE *f = fopen(path, "rb");
	char *text = f != NULL ? malloc(TAM_RENDER_MAX_INPUT) : NULL;
	*len = text != NULL ? fread(text, 1, TAM_RENDER_MAX_INPUT, f) : 0;
	if (f != NULL)
		fclose(f);
	return text;
}

int main(int argc, char **argv)
{
	bool smoke = argc == 2 && strcmp(argv[1], "--smoke") == 0;
	const char *shot = argc >= 3 && strcmp(argv[1], "--picture") == 0 ? argv[2] : NULL;
	int named = shot != NULL ? 3 : smoke ? argc : 1;
	if (argc > named + 1 || (argc > named && argv[named][0] == '-')) {
		printf("A Markdown reader made of tam-atom's document parts.\n"
			"Usage: %s [--smoke | --picture OUT.ppm] [FILE.md]\n", argv[0]);
		return argc == 2 && strcmp(argv[1], "--help") == 0 ? 0 : 2;
	}
	size_t len = sizeof(sample) - 1;
	char *file = NULL;
	if (argc > named && (file = load(argv[named], &len)) == NULL) {
		fprintf(stderr, "cannot read %s\n", argv[named]);
		return 1;
	}
	if (atom_init() != 0)
		return 1;
	app.win = shot != NULL ? atom_win_offscreen(820, 900, 120) :
		play_window("Document", "org.tamlinux.playpen.Document", 820, 900);
	if (app.win == NULL)
		return 1;
	atom_style(app.win, "flush");
	app.source = file != NULL ? file : sample;
	app.source_len = len;
	tam_render_buf_init(&app.b);
	atom_widget *box = atom_box_add(app.win, ATOM_VERTICAL);
	atom_expand(box, 1, 1);
	atom_box_padding_set(box, 0);
	atom_box_spacing_set(box, 0);
	const struct atom_reader_model model = { .read = text_read, .size = text_size,
		.marks = text_marks, .click = click, .hover = hover, .key = key,
		.columns = render };
	const struct atom_find_bar_model finder = { typed, answered, stepped, NULL, NULL };
	app.reader = atom_reader_add(box, &model);
	app.bar = atom_find_bar_add(box, &finder);
	app.status = atom_status_add(box);
	if (app.reader == NULL || app.bar == NULL || app.status == NULL)
		return 1;
	atom_on(app.reader, ATOM_CHANGED, scrolled, NULL);
	atom_focus(app.reader);
	int code;
	if (shot != NULL) {
		code = picture(shot);
	} else {
		show_place();
		if (smoke)
			atom_loop_timer(atom_main_loop(), 350, play_stop, NULL);
		code = atom_run();
	}
	atom_shutdown();
	tam_render_buf_free(&app.b);
	free(file);
	return code;
}
