/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The document view on an offscreen window: rows up, down and across, the
 * mouse, keys, selection, marks, and drawing after scrolling. */
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "check.h"
#include "atom/atom.h"
#include "atom/proto.h"
#include "win.h"

void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_pointer_leave(atom_widget *root);
void atom__test_button(atom_widget *root, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);
void atom__test_axis(atom_widget *root, uint32_t axis, double value, int32_t v120);

static const char guide[] =
	"# A guide\n\n"
	"This paragraph has *leaning*, **heavy** and `fixed` words, a "
	"[link to a page](https://example.org/page) and enough other words after "
	"it that it must wrap over several rows at any width a window has.\n\n"
	"## Lists\n\n"
	"- The first item is short.\n"
	"- The second item has so many words that it needs more than one row, and "
	"each row after the first starts under the first word, not the marker.\n"
	"  - An item inside an item.\n\n"
	"1. One\n2. Two\n\n"
	"> A quotation, which also wraps when there are more words in it than fit "
	"beside the bar at its left edge.\n\n"
	"```c\nint main(void)\n{\n\treturn;\n}\n```\n\n"
	"| Key | What it does |\n|---|---|\n| q | Quit |\n| / | Find |\n\n"
	"---\n\n"
	"### The end\n\nLast words, with [another link](other.md).\n";

struct doc {
	const char *text;
	size_t len;
	off_t clicked;
	ssize_t link, hover;
	int clicks, keys, columns, resized;
	uint32_t last_type;
	bool take_keys;
	const char *mark; /* marked wherever it is on a line */
};

static size_t doc_read(void *data, off_t at, char *buf, size_t cap)
{
	const struct doc *d = data;
	if (at < 0 || (size_t)at >= d->len)
		return 0;
	size_t n = d->len - (size_t)at;
	n = n < cap ? n : cap;
	memcpy(buf, d->text + at, n);
	return n;
}

static off_t doc_size(void *data) { return (off_t)((struct doc *)data)->len; }

static void doc_click(void *data, off_t row, ssize_t link)
{
	struct doc *d = data;
	d->clicked = row;
	d->link = link;
	d->clicks++;
}

static void doc_hover(void *data, ssize_t link)
{
	((struct doc *)data)->hover = link;
}

static bool doc_key(void *data, const tam_key_event_t *key)
{
	struct doc *d = data;
	d->keys++;
	d->last_type = (uint32_t)key->type;
	return d->take_keys;
}

static void doc_marks(void *data, off_t line, struct tam_render_styles *out)
{
	const struct doc *d = data;
	if (d->mark == NULL)
		return;
	const char *s = d->text + line, *end = memchr(s, '\n', d->len - (size_t)line);
	const char *hit = strstr(s, d->mark);
	if (hit != NULL && (end == NULL || hit < end))
		tam_render_styles_push(out, hit - d->text,
			hit - d->text + (off_t)strlen(d->mark), TAM_RENDER_STYLE_SEARCH_CUR);
}

static void doc_columns(void *data, int columns)
{
	struct doc *d = data;
	d->columns = columns;
	d->resized++;
}

static struct atom_reader_model model_for(struct doc *d)
{
	return (struct atom_reader_model){ .read = doc_read, .size = doc_size,
		.marks = doc_marks, .click = doc_click, .hover = doc_hover,
		.key = doc_key, .columns = doc_columns, .data = d };
}

static bool render(struct tam_render_buf *b, const char *text, size_t len, int width)
{
	tam_render_buf_init(b);
	tam_render_markdown_reader(b, text, len, width);
	return !b->oom && b->len > 0 && b->blocks.count > 0;
}

static void tap(atom_widget *win, uint32_t code)
{
	atom__test_key(win, code, true);
	atom__test_key(win, code, false);
}

static void chord(atom_widget *win, uint32_t mod, uint32_t code)
{
	atom__test_key(win, mod, true);
	tap(win, code);
	atom__test_key(win, mod, false);
}

static size_t count_color(const struct atom_surface *s, atom_color c)
{
	size_t n = 0;
	for (int y = 0; y < s->h; y++)
		for (int x = 0; x < s->w; x++)
			n += (s->px[(size_t)y * (size_t)s->stride + (size_t)x] & 0xffffff) ==
				(c & 0xffffff);
	return n;
}

/* Every row leads to the next and back, and holds its own bytes. */
static size_t check_rows(atom_widget *r, const struct doc *d)
{
	size_t rows = 0;
	off_t at = 0, next;
	bool down = true, up = true, inside = true, words = true;
	while (atom_reader_next(r, at, &next)) {
		down = down && next > at && next <= (off_t)d->len;
		if (!down)
			break;
		up = up && atom_reader_back(r, next, 1) == at;
		inside = inside && atom_reader_align(r, at) == at &&
			atom_reader_align(r, next - 1) == at &&
			atom_reader_align(r, at + (next - at) / 2) == at;
		words = words && (at == 0 || d->text[at - 1] == '\n' || d->text[at] != ' ');
		at = next;
		rows++;
	}
	CHECK(down);
	CHECK(up);
	CHECK(inside);
	CHECK(words);
	CHECK(at == (off_t)d->len);
	CHECK(atom_reader_back(r, at, (int)rows) == 0);
	CHECK(atom_reader_back(r, at, (int)rows + 5) == 0);
	CHECK(atom_reader_back(r, 0, 1) == 0);
	return rows;
}

static void test_document(int width, unsigned scale)
{
	struct tam_render_buf b;
	CHECK(render(&b, guide, sizeof(guide) - 1, 60));
	struct doc d = { .text = b.data, .len = b.len, .hover = -1 };
	struct atom_reader_model m = model_for(&d);
	atom_widget *win = atom_win_offscreen(width, 300, scale);
	atom_widget *r = atom_reader_add(win, &m);
	CHECK(r != NULL);
	atom_reader_tables_set(r, &b.styles, &b.links, &b.blocks);
	const struct atom_surface *s = atom_win_render(win);
	size_t rows = check_rows(r, &d);
	CHECK(rows > b.blocks.count);

	/* The colours of a heading and a link are on the page. */
	CHECK(count_color(s, atom__color(r, "heading")) > 0);
	CHECK(count_color(s, atom__color(r, "link")) > 0);

	/* A click on the link's own row and on the link. */
	off_t starts[64];
	bool end;
	size_t shown = atom_reader_rows(r, starts, 64, &end);
	CHECK(shown > 2 && !end && starts[0] == 0);
	struct atom_rect g = atom_geometry(r);
	bool found = false;
	for (int y = g.y; y < g.y + g.h && !found; y += 4)
		for (int x = g.x; x < g.x + g.w - 20 && !found; x += 4) {
			atom__test_pointer(win, x * 120.0 / scale, y * 120.0 / scale);
			found = d.hover >= 0;
		}
	CHECK(found);
	CHECK(d.hover == 0);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(d.clicks == 1 && d.link == 0);
	CHECK(atom_reader_align(r, d.clicked) == d.clicked);
	CHECK(b.links.items[0].first_byte >= d.clicked);

	/* The end, and no further. */
	off_t page = atom_reader_page_back(r, doc_size(&d));
	CHECK(page > 0 && page < doc_size(&d));
	CHECK(d.columns == atom_reader_columns(r) && d.resized == 1);
	atom_reader_top_set(r, doc_size(&d) - 1);
	atom_win_render(win);
	size_t last = atom_reader_rows(r, starts, 64, &end);
	CHECK(end && last > 2);
	CHECK(atom_reader_top_get(r) <= page);
	atom_reader_top_set(r, 0);
	CHECK(atom_reader_top_get(r) == 0);

	/* Marks, the current row and the current link show. */
	size_t before = count_color(atom_win_render(win), atom__color(r, "mark-current"));
	d.mark = "paragraph";
	atom_reader_refresh(r);
	CHECK(before == 0 &&
		count_color(atom_win_render(win), atom__color(r, "mark-current")) > 0);
	atom_reader_current_set(r, 0, -1);
	CHECK(count_color(atom_win_render(win), atom__color(r, "current")) > 0);
	atom_reader_current_set(r, -1, 0);
	CHECK(count_color(atom_win_render(win), atom__color(r, "current-link")) > 0);
	atom_reader_current_set(r, -1, -1);
	CHECK(count_color(atom_win_render(win), atom__color(r, "current")) == 0);

	/* Another size keeps the place. */
	off_t place = starts[0];
	atom_reader_top_set(r, atom_reader_align(r, place));
	for (int zoom = 50; zoom <= 300; zoom += 50) {
		atom_reader_zoom_set(r, zoom);
		atom_win_render(win);
		check_rows(r, &d);
	}
	atom_reader_zoom_set(r, 1000);
	CHECK(atom_reader_zoom_get(r) == 300);
	atom_del(win);
	tam_render_buf_free(&b);
}

static void test_pointer_and_keys(void)
{
	char text[4000];
	size_t n = 0;
	for (int i = 0; i < 100; i++)
		n += (size_t)snprintf(text + n, sizeof(text) - n, "line number %d\n", i);
	struct doc d = { .text = text, .len = n, .hover = -1 };
	struct atom_reader_model m = model_for(&d);
	atom_widget *win = atom_win_offscreen(400, 200, 120);
	atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
	atom_expand(box, 1, 1);
	atom_widget *r = atom_reader_add(box, &m);
	atom_widget *other = atom_button_add(box, "Other");
	atom_win_render(win);
	CHECK(check_rows(r, &d) == 100);
	atom_focus(r);

	/* Keys go to the model first, Tab too. */
	d.take_keys = true;
	tap(win, ATOM_KEY_TAB);
	CHECK(d.keys == 1 && d.last_type == (uint32_t)TAM_KEY_TAB && atom_focused(r));
	tap(win, ATOM_KEY_DOWN);
	CHECK(d.keys == 2 && atom_reader_top_get(r) == 0);
	d.take_keys = false;
	tap(win, ATOM_KEY_END);
	atom_win_render(win);
	bool end;
	atom_reader_rows(r, NULL, 0, &end);
	CHECK(end);
	tap(win, ATOM_KEY_PAGEUP);
	atom_reader_rows(r, NULL, 0, &end);
	CHECK(!end);
	tap(win, ATOM_KEY_HOME);
	CHECK(atom_reader_top_get(r) == 0);
	tap(win, ATOM_KEY_TAB);
	CHECK(atom_focused(other));
	atom_focus(r);

	/* Drag from the start of the first row to the start of the third. */
	atom_win_render(win);
	off_t lo, hi;
	struct atom_rect g = atom_geometry(r);
	CHECK(!atom_reader_selection_get(r, &lo, &hi));
	CHECK(atom_reader_selection_text(r, &(size_t){0}) == NULL);
	CHECK(atom_reader_copy(r) == -1);
	off_t rows[4];
	atom_reader_rows(r, rows, 4, NULL);
	atom__test_pointer(win, g.x, g.y + 3);
	atom__test_button(win, true);
	int y = g.y + 3;
	while (y < g.y + g.h && (!atom_reader_selection_get(r, &lo, &hi) || hi < rows[2]))
		atom__test_pointer(win, g.x, ++y);
	atom__test_button(win, false);
	CHECK(lo == 0 && hi == rows[2]);
	CHECK(d.clicks == 0);
	size_t len;
	char *got = atom_reader_selection_text(r, &len);
	CHECK(got != NULL && strcmp(got, "line number 0\nline number 1\n") == 0 && len == 28);
	free(got);
	CHECK(count_color(atom_win_render(win), atom__color(r, "selected")) > 0);
	/* A click ends it. */
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(!atom_reader_selection_get(r, &lo, &hi) && d.clicks == 1);
	CHECK(d.clicked == rows[2] && d.link == -1);
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_A);
	CHECK(atom_reader_selection_get(r, &lo, &hi) && lo == 0 && hi == (off_t)n);

	/* The scroll bar goes to the end and back. */
	g = atom_geometry(r);
	atom__test_pointer(win, g.x + g.w - 5, g.y + 3);
	atom__test_button(win, true);
	atom__test_pointer(win, g.x + g.w - 5, g.y + g.h * 3);
	atom_reader_rows(r, NULL, 0, &end);
	CHECK(end);
	atom__test_pointer(win, g.x + g.w - 5, g.y - 500);
	CHECK(atom_reader_top_get(r) == 0);
	atom__test_button(win, false);
	/* Clicking the thumb locked focus; click once to unlock before testing hover-sticky. */
	CHECK(atom__win(win)->sticky_scroll == r && atom__win(win)->sticky_locked);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(atom__win(win)->sticky_scroll == NULL);
	atom__test_pointer(win, g.x + 20, g.y + 20);

	/* Sticky hover drag, cursor shape, keys, horizontal exit, and pointer leave. */
	atom__test_pointer(win, g.x + g.w - 5, g.y + 3);
	CHECK(r->cls->cursor(r) == ATOM_CURSOR_SHAPE_DEFAULT);
	CHECK(atom__win(win)->sticky_scroll == r);
	atom__test_pointer(win, g.x + g.w - 5, g.y + g.h - 1);
	atom_reader_rows(r, NULL, 0, &end);
	CHECK(end);
	atom__test_key(win, ATOM_KEY_HOME, true);
	atom__test_key(win, ATOM_KEY_HOME, false);
	CHECK(atom_reader_top_get(r) == 0);
	atom__test_key(win, ATOM_KEY_DOWN, true);
	atom__test_key(win, ATOM_KEY_DOWN, false);
	CHECK(atom_reader_top_get(r) > 0 || atom_reader_rows(r, NULL, 0, &end) > 0);
	atom__test_key(win, ATOM_KEY_END, true);
	atom__test_key(win, ATOM_KEY_END, false);
	atom_reader_rows(r, NULL, 0, &end);
	CHECK(end);
	atom__test_pointer(win, g.x + g.w - 25, g.y + 50);
	CHECK(atom__win(win)->sticky_scroll == NULL);
	CHECK(r->cls->cursor(r) == ATOM_CURSOR_SHAPE_TEXT);
	off_t after_exit = atom_reader_top_get(r);
	atom__test_pointer(win, g.x + g.w - 25, g.y + 3);
	CHECK(atom_reader_top_get(r) == after_exit);
	atom_reader_top_set(r, 0);
	atom_win_render(win);
	atom__test_pointer(win, g.x + g.w - 5, g.y + 3);
	CHECK(atom__win(win)->sticky_scroll == r);
	atom__test_pointer_leave(win);
	CHECK(atom__win(win)->sticky_scroll == NULL);
	/* Click thumb to lock across horizontal exit; click anywhere to unstick without click callback. */
	atom_reader_top_set(r, 0);
	atom_win_render(win);
	int clicks_before = d.clicks;
	atom__test_pointer(win, g.x + g.w - 5, g.y + 3);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(atom__win(win)->sticky_scroll == r && atom__win(win)->sticky_locked);
	atom__test_pointer(win, g.x + 20, g.y + 3);
	atom__test_pointer(win, g.x + 20, g.y + g.h - 1);
	atom_reader_rows(r, NULL, 0, &end);
	CHECK(end);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(atom__win(win)->sticky_scroll == NULL && !atom__win(win)->sticky_locked);
	CHECK(d.clicks == clicks_before);

	/* Text selection drag across thumb does not auto-grab. */
	atom__test_pointer(win, g.x + 20, g.y + 20);
	atom__test_button(win, true);
	atom__test_pointer(win, g.x + g.w - 5, g.y + 3);
	CHECK(atom__win(win)->sticky_scroll == NULL);
	atom__test_button(win, false);
	chord(win, ATOM_KEY_LEFTCTRL, ATOM_KEY_A);

	/* The text shrinks, to nothing in the end. */
	atom_reader_top_set(r, atom_reader_page_back(r, (off_t)n));
	d.len = 14;
	atom_reader_refresh(r);
	atom_win_render(win);
	CHECK(atom_reader_top_get(r) == 0 && atom_reader_rows(r, NULL, 0, &end) == 1 && end);
	CHECK(atom_reader_selection_get(r, &lo, &hi) && hi == 14);
	d.len = 0;
	atom_reader_refresh(r);
	atom_win_render(win);
	CHECK(atom_reader_rows(r, NULL, 0, &end) == 0 && end);
	CHECK(!atom_reader_selection_get(r, &lo, &hi));
	atom__test_button(win, true);
	atom__test_button(win, false);
	atom_del(win);
}

/* Scrolling moves pixels where it can. The picture must be the one that
 * drawing it all gives. */
static void test_scrolling(bool plain, unsigned scale)
{
	struct tam_render_buf b;
	char *big = malloc(20 * sizeof(guide));
	size_t n = 0;
	for (int i = 0; i < 20; i++) {
		memcpy(big + n, guide, sizeof(guide) - 1);
		n += sizeof(guide) - 1;
	}
	CHECK(render(&b, big, n, 60));
	struct doc d = { .text = plain ? big : b.data, .len = plain ? n : b.len };
	struct atom_reader_model m = model_for(&d);
	d.mark = "words";
	atom_widget *win = atom_win_offscreen(500, 330, scale);
	atom_widget *r = atom_reader_add(win, &m);
	if (!plain)
		atom_reader_tables_set(r, &b.styles, &b.links, &b.blocks);
	const struct atom_surface *s = atom_win_render(win);
	struct atom_rect g = atom_geometry(r);
	atom__test_pointer(win, (g.x + g.w / 2) * 120.0 / scale,
		(g.y + g.h / 2) * 120.0 / scale);
	size_t bytes = (size_t)s->stride * (size_t)s->h * sizeof(*s->px);
	uint32_t *kept = malloc(bytes);
	unsigned seed = 7;
	int wrong = 0, moved = 0;
	for (int i = 0; i < 300; i++) {
		seed = seed * 1103515245u + 12345u;
		int by = (int)(seed >> 16) % 160 - (i % 100 < 70 ? 40 : 120);
		off_t top = atom_reader_top_get(r);
		atom__test_axis(win, 0, by, 0);
		if (seed % 5 == 0)
			atom__test_axis(win, 0, by / 2, 0);
		s = atom_win_render(win);
		moved += atom_reader_top_get(r) != top;
		memcpy(kept, s->px, bytes);
		atom__damage(win);
		s = atom_win_render(win);
		wrong += memcmp(kept, s->px, bytes) != 0;
	}
	CHECK(wrong == 0);
	CHECK(moved > 50);
	free(kept);
	free(big);
	atom_del(win);
	tam_render_buf_free(&b);
}

static void test_plain(void)
{
	static const char odd[] = "bad \xff\xfe bytes\0and a zero\r\n\ta tab\x1b[31m\n\n\nno newline";
	struct doc d = { .text = odd, .len = sizeof(odd) - 1 };
	struct atom_reader_model m = model_for(&d);
	atom_widget *win = atom_win_offscreen(300, 200, 120);
	atom_widget *r = atom_reader_add(win, &m);
	atom_win_render(win);
	CHECK(check_rows(r, &d) >= 5);
	atom_reader_selection_set(r, 0, (off_t)d.len);
	size_t len;
	char *got = atom_reader_selection_text(r, &len);
	CHECK(got != NULL && len == d.len && strlen(got) == len &&
		strncmp(got, "bad ?? bytes?and", 16) == 0);
	free(got);

	/* Cut lines: one row each, moved sideways by a column. */
	char text[1200];
	memset(text, 'x', sizeof(text));
	text[500] = text[1199] = '\n';
	d = (struct doc){ .text = text, .len = sizeof(text) };
	atom_reader_refresh(r);
	atom_win_render(win);
	CHECK(check_rows(r, &d) > 10);
	int columns = atom_reader_columns(r);
	off_t next;
	CHECK(columns > 10 && atom_reader_next(r, 0, &next) && next >= columns);
	/* A program renders tables before the reader has their blocks. */
	const struct tam_render_block block = { .end = 1200 };
	const struct tam_render_blocks blocks = { .items = (struct tam_render_block *)&block,
		.count = 1 };
	atom_reader_tables_set(r, NULL, NULL, &blocks);
	atom_win_render(win);
	CHECK(atom_reader_columns(r) == columns);
	atom_reader_tables_set(r, NULL, NULL, NULL);
	atom_win_render(win);
	atom_reader_wrap_set(r, false);
	atom_win_render(win);
	CHECK(check_rows(r, &d) == 2);
	atom_reader_column_set(r, 600);
	const struct atom_surface *s = atom_win_render(win);
	CHECK(check_rows(r, &d) == 2);
	CHECK(s != NULL);
	atom_del(win);

	CHECK(atom_reader_add(NULL, NULL) == NULL);
	CHECK(atom_reader_top_get(NULL) == 0);
	CHECK(!atom_reader_next(NULL, 0, &next));
}

/* A file that is one line of many megabytes opens and pages at once. */
static void test_long_line(void)
{
	size_t n = 8 * 1024 * 1024;
	char *text = malloc(n);
	for (size_t i = 0; i < n; i++)
		text[i] = "0123456789abcdef"[i % 16];
	struct doc d = { .text = text, .len = n };
	struct atom_reader_model m = model_for(&d);
	atom_widget *win = atom_win_offscreen(800, 600, 120);
	atom_widget *r = atom_reader_add(win, &m);
	atom_win_render(win);
	off_t row = atom_reader_page_back(r, (off_t)n);
	CHECK(row > 0 && atom_reader_align(r, row) == row);
	struct timespec a, b;
	clock_gettime(CLOCK_MONOTONIC, &a);
	off_t top = row;
	for (int i = 0; i < 100; i++) {
		off_t up = atom_reader_page_back(r, top);
		CHECK(up < top);
		top = up;
		atom_reader_top_set(r, top);
		atom_win_render(win);
	}
	clock_gettime(CLOCK_MONOTONIC, &b);
	double ms = (double)(b.tv_sec - a.tv_sec) * 1e3 + (double)(b.tv_nsec - a.tv_nsec) / 1e6;
	printf("reader: 100 pages up in one line of 8 MiB: %.0f ms\n", ms);
	CHECK(ms < 20000);
	free(text);
	atom_del(win);
}

static void test_spreads(void)
{
	char text[4096] = "";
	for (int i = 0; i < 90; i++)
		strcat(text, "One row in the test document.\n");
	struct doc doc = { .text = text, .len = strlen(text) };
	atom_widget *win = atom_win_offscreen(1600, 240, 120);
	CHECK(win);
	struct atom_reader_model model = model_for(&doc);
	atom_widget *reader = atom_reader_add(win, &model);
	atom_expand(reader, 1, 1);
	atom_reader_flow_set(reader, 2);
	atom_focus(reader);
	atom_win_render(win);
	off_t rows[256];
	size_t count = atom_reader_rows(reader, rows, 256, NULL);
	CHECK(count > 15 && count < 90);
	for (size_t i = 1; i < count; i++)
		CHECK(rows[i] > rows[i - 1]);

	/* A click on the right hits a later byte at the same height. */
	struct atom_rect box = atom_geometry(reader);
	atom__test_pointer(win, box.x + box.w * 5 / 8, box.y + 5);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(doc.clicked > 0 && doc.clicked < rows[count - 1]);
	atom_reader_selection_set(reader, rows[0], rows[count - 1]);
	size_t copied = 0;
	char *selection = atom_reader_selection_text(reader, &copied);
	CHECK(selection && copied == (size_t)rows[count - 1]);
	free(selection);

	tap(win, ATOM_KEY_PAGEDOWN);
	atom_win_render(win);
	CHECK(atom_reader_top_get(reader) == rows[count - 1] + (off_t)strlen("One row in the test document.\n"));
	tap(win, ATOM_KEY_PAGEUP);
	atom_win_render(win);
	CHECK(atom_reader_top_get(reader) == 0);
	atom_reader_top_set(reader, (off_t)doc.len - 1);
	atom_win_render(win);
	bool end = false;
	atom_reader_rows(reader, NULL, 0, &end);
	CHECK(end);
	atom_del(win);

	/* Leading H1 spans both columns in two-column mode, with body below. */
	char spanned[4096] = "# A wide guide title extending across both columns on the spread\n\n";
	for (int i = 0; i < 60; i++)
		strcat(spanned, "Column body row for the two-column spread test.\n\n");
	struct tam_render_buf buf;
	CHECK(render(&buf, spanned, strlen(spanned), 72));
	struct doc sdoc = { .text = buf.data, .len = buf.len };
	win = atom_win_offscreen(1600, 320, 120);
	CHECK(win);
	model = model_for(&sdoc);
	reader = atom_reader_add(win, &model);
	atom_expand(reader, 1, 1);
	atom_reader_tables_set(reader, &buf.styles, &buf.links, &buf.blocks);
	atom_reader_flow_set(reader, 2);
	atom_win_render(win);
	count = atom_reader_rows(reader, rows, 256, NULL);
	CHECK(count > 10 && rows[0] == 0);
	/* Clicking the right half of the top title row stays inside block 0. */
	box = atom_geometry(reader);
	sdoc.clicked = -1;
	atom__test_pointer(win, box.x + box.w * 3 / 4, box.y + 8);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(sdoc.clicked == 0);
	/* Clicking below the title on the right hits column 1, after column 0. */
	sdoc.clicked = -1;
	atom__test_pointer(win, box.x + box.w * 3 / 4, box.y + 80);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(sdoc.clicked > rows[1]);
	atom_del(win);
	tam_render_buf_free(&buf);
}

static void test_alignment(void)
{
	const char html[] =
		"<p align=\"center\"><a href=\"https://example.org/\">CenterLink</a></p>"
		"<p align=\"right\"><a href=\"https://example.org/r\">RightLink</a></p>"
		"<p><a href=\"https://example.org/l\">LeftLink</a></p>";
	struct tam_render_buf buf = {0};
	tam_render_html_reader(&buf, html, sizeof(html) - 1, 72);
	CHECK(!buf.oom && buf.blocks.count == 3 && buf.links.count == 3);
	struct doc doc = { .text = buf.data, .len = buf.len };
	atom_widget *win = atom_win_offscreen(900, 400, 120);
	CHECK(win);
	struct atom_reader_model model = model_for(&doc);
	atom_widget *reader = atom_reader_add(win, &model);
	atom_expand(reader, 1, 1);
	atom_reader_tables_set(reader, &buf.styles, &buf.links, &buf.blocks);
	atom_win_render(win);
	off_t rows[16];
	size_t count = atom_reader_rows(reader, rows, 16, NULL);
	CHECK(count >= 5);
	struct atom_rect box = atom_geometry(reader);
	/* Clicking near the left margin on the centered row misses CenterLink. */
	doc.link = -99;
	atom__test_pointer(win, box.x + 28, box.y + 8);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(doc.clicked == rows[0] && doc.link == -1);
	/* Clicking the middle of the centered row hits CenterLink (link 0). */
	doc.link = -99;
	atom__test_pointer(win, box.x + box.w / 2, box.y + 8);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(doc.clicked == rows[0] && doc.link == 0);
	/* Clicking near the right edge of the column hits RightLink (link 1). */
	doc.link = -99;
	atom__test_pointer(win, box.x + box.w - 85, box.y + 38);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(doc.clicked == rows[2] && doc.link == 1);
	/* Clicking the middle of the right-aligned row misses RightLink. */
	doc.link = -99;
	atom__test_pointer(win, box.x + box.w / 2, box.y + 38);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(doc.clicked == rows[2] && doc.link == -1);
	/* Clicking near the left edge of the third paragraph hits LeftLink (link 2). */
	doc.link = -99;
	atom__test_pointer(win, box.x + 80, box.y + 68);
	atom__test_button(win, true);
	atom__test_button(win, false);
	CHECK(doc.clicked == rows[4] && doc.link == 2);
	atom_del(win);
	tam_render_buf_free(&buf);
}

int main(void)
{
	CHECK(atom_init() == 0);
	static const unsigned scales[] = { 120, 150, 180, 240 };
	for (size_t i = 0; i < 4; i++)
		for (int width = 320; width <= 1100; width += 390)
			test_document(width, scales[i]);
	test_pointer_and_keys();
	test_scrolling(false, 120);
	test_scrolling(false, 150);
	test_scrolling(true, 180);
	test_plain();
	test_long_line();
	test_spreads();
	test_alignment();
	atom_shutdown();
	CHECK_DONE("reader");
}
