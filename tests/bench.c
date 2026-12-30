/* SPDX-License-Identifier: GPL-3.0-or-later */
/* How long drawing takes (make bench). An offscreen window shaped like
 * tam-keys is redrawn in whole and in parts at three scales, then the
 * drawing calls are timed alone. Nothing touches the display. The pixel
 * sums tell whether two builds drew the same picture on one machine; they
 * depend on the installed fonts. See perf/README-perf. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "atom/atom.h"
#include "internal.h"

/* Test hooks in src/ui/win.c. */
void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_axis(atom_widget *root, uint32_t axis, double value, int32_t v120);

#define ROWS 500
#define CARDS 40
#define MAX_SAMPLES 2000
#define MIN_SAMPLES 50

struct scene {
	atom_widget *win, *search, *list, *scroller, *text;
	double list_x, list_y, scroller_x, scroller_y; /* logical centres */
	int step;
};

static double samples[MAX_SAMPLES];
static double budget_ms = 200.0;

static double now_ms(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

static int by_value(const void *a, const void *b)
{
	double x = *(const double *)a, y = *(const double *)b;
	return (x > y) - (x < y);
}

/* Time fn until the budget is spent, and print one row. */
static void bench(const char *name, void (*fn)(void *), void *arg)
{
	for (int i = 0; i < 5; i++)
		fn(arg);
	int n = 0;
	double begin = now_ms();
	while (n < MAX_SAMPLES &&
	    (n < MIN_SAMPLES || now_ms() - begin < budget_ms)) {
		double t = now_ms();
		fn(arg);
		samples[n++] = now_ms() - t;
	}
	qsort(samples, (size_t)n, sizeof(*samples), by_value);
	printf("  %-18s %9.4f %9.4f %9.4f %6d\n", name, samples[0],
		samples[n / 2], samples[n * 95 / 100], n);
}

static uint64_t pixel_sum(const struct atom_surface *s)
{
	uint64_t h = 1469598103934665603u;
	for (int y = 0; y < s->h; y++)
		for (int x = 0; x < s->w; x++)
			h = (h ^ s->px[(size_t)y * (size_t)s->stride + (size_t)x]) *
				1099511628211u;
	return h;
}

/* The window. */

static void build_row(atom_widget *row, void *data)
{
	(void)data;
	atom_widget *name = atom_label_add(row, "");
	atom_expand(name, 1, 0);
	atom_widget *keys = atom_label_add(row, "");
	atom_style(keys, "keycap");
	atom_data_set(name, keys);
	atom_data_set(row, name);
}

static void fill_row(atom_widget *row, size_t index, void *data)
{
	(void)data;
	char text[64];
	atom_widget *name = atom_data_get(row);
	snprintf(text, sizeof(text), "Move the window to workspace %zu", index);
	atom_label_text_set(name, text);
	snprintf(text, sizeof(text), "Meta+Shift+%zu", index % 10);
	atom_label_text_set(atom_data_get(name), text);
}

static void centre(const atom_widget *w, unsigned scale120, double *x, double *y)
{
	struct atom_rect r = atom_geometry(w);
	*x = (r.x + r.w / 2) * 120.0 / scale120;
	*y = (r.y + r.h / 2) * 120.0 / scale120;
}

static bool build(struct scene *s, unsigned scale120)
{
	memset(s, 0, sizeof(*s));
	s->win = atom_win_offscreen(1040, 720, scale120);
	if (s->win == NULL)
		return false;
	atom_widget *head = atom_box_add(s->win, ATOM_HORIZONTAL);
	atom_style(atom_label_add(head, "Keyboard shortcuts"), "title");
	atom_style(atom_button_add(head, "Shortcuts"), "accent");
	atom_button_add(head, "Macros");
	s->search = atom_entry_add(s->win);
	atom_style(s->search, "search");
	atom_entry_placeholder_set(s->search, "Search shortcuts");

	atom_widget *panes = atom_panes_add(s->win, ATOM_HORIZONTAL);
	atom_expand(panes, 1, 1);
	s->list = atom_list_add(atom_panes_first(panes), 36, build_row, fill_row,
		NULL);
	if (s->list == NULL || atom_list_count_set(s->list, ROWS) != 0)
		return false;
	atom_expand(s->list, 1, 1);

	s->scroller = atom_scroller_add(atom_panes_second(panes));
	if (s->scroller == NULL)
		return false;
	atom_expand(s->scroller, 1, 1);
	atom_widget *column = atom_box_add(s->scroller, ATOM_VERTICAL);
	for (int i = 0; i < CARDS; i++) {
		atom_widget *card = atom_box_add(column, ATOM_VERTICAL);
		atom_style(card, "card");
		atom_style(atom_label_add(card, "Move window"), "heading");
		atom_widget *text = atom_label_add(card,
			"Moves the focused window to another workspace and keeps "
			"the keyboard focus where it was, so the next key goes to "
			"the window that is left behind.");
		atom_label_wrap_set(text, true);
		if (i == 0)
			s->text = text;
	}
	if (s->text == NULL || atom_win_render(s->win) == NULL)
		return false;
	centre(s->list, scale120, &s->list_x, &s->list_y);
	centre(s->scroller, scale120, &s->scroller_x, &s->scroller_y);
	return true;
}

static void redraw(void *w)
{
	atom__damage(w);
	atom_win_render(atom_window(w));
}

/* One wheel-like step of 15 logical pixels: 40 down, then 40 up, so the
 * content never reaches either end. */
static void scroll(struct scene *s)
{
	double by = (s->step++ / 40) % 2 == 0 ? 15.0 : -15.0;
	atom__test_axis(s->win, 0, by, 0);
	atom_win_render(s->win);
}

static void scroll_step(void *arg)
{
	scroll(arg);
}

/* A scroller moving sideways, and one inside another. */
static bool build_more(struct scene *s, unsigned scale120, bool nested)
{
	*s = (struct scene){ .win = atom_win_offscreen(nested ? 900 : 500, 600,
		scale120) };
	if (s->win == NULL)
		return false;
	atom_widget *outer = atom_scroller_add(s->win);
	atom_expand(outer, 1, 1);
	atom_widget *column = atom_box_add(outer, ATOM_VERTICAL);
	atom_widget *inner = outer;
	if (nested) {
		inner = atom_scroller_add(column);
		atom_min_size(inner, 0, 400);
		for (int i = 0; i < CARDS; i++)
			atom_label_add(column, "Below the inner scroller");
		column = atom_box_add(inner, ATOM_VERTICAL);
	} else {
		atom_scroller_policy_set(outer, ATOM_SCROLL_AUTO,
			ATOM_SCROLL_AUTO);
	}
	for (int i = 0; i < CARDS; i++) {
		atom_widget *card = atom_box_add(column, ATOM_VERTICAL);
		atom_style(card, "card");
		atom_style(atom_label_add(card, "Move window"), "heading");
		atom_label_add(card, "Moves the focused window to another "
			"workspace and keeps the keyboard focus where it was, so "
			"the next key goes to the window that is left behind.");
	}
	if (atom_win_render(s->win) == NULL)
		return false;
	centre(inner, scale120, &s->scroller_x, &s->scroller_y);
	atom__test_pointer(s->win, s->scroller_x, s->scroller_y);
	return true;
}

static void side_step(void *arg)
{
	struct scene *s = arg;
	/* Turn round before the end, so that every step scrolls. */
	double by = (s->step++ / 20) % 2 == 0 ? 15.0 : -15.0;
	atom__test_axis(s->win, 1, by, 0);
	atom_win_render(s->win);
}

/* A document of wrapped paragraphs, as large as the whole window. */

static const char paragraph[] =
	"Moves the focused window to another workspace and keeps the keyboard "
	"focus where it was, so the next key goes to the window that is left "
	"behind. The other windows close the gap, and the bar shows the new "
	"count of windows for both workspaces.\n\n";
#define PARAGRAPHS 200
#define DOCUMENT ((off_t)(sizeof(paragraph) - 1) * PARAGRAPHS)

static size_t document_read(void *data, off_t at, char *buf, size_t cap)
{
	(void)data;
	size_t n = 0;
	for (; n < cap && at < DOCUMENT; n++, at++)
		buf[n] = paragraph[(size_t)at % (sizeof(paragraph) - 1)];
	return n;
}

static off_t document_size(void *data)
{
	(void)data;
	return DOCUMENT;
}

static bool build_document(struct scene *s, unsigned scale120)
{
	static struct tam_render_block items[PARAGRAPHS];
	static const struct tam_render_blocks blocks = { items, PARAGRAPHS, 0 };
	const off_t n = sizeof(paragraph) - 1;
	for (int i = 0; i < PARAGRAPHS; i++)
		items[i] = (struct tam_render_block){ .start = i * n, .end = i * n + n - 1,
			.kind = TAM_RENDER_BLOCK_PARAGRAPH };
	*s = (struct scene){ .win = atom_win_offscreen(1040, 720, scale120) };
	if (s->win == NULL)
		return false;
	atom_widget *r = atom_reader_add(s->win, &(struct atom_reader_model){
		.read = document_read, .size = document_size });
	atom_reader_tables_set(r, NULL, NULL, &blocks);
	if (r == NULL || atom_win_render(s->win) == NULL)
		return false;
	centre(r, scale120, &s->scroller_x, &s->scroller_y);
	atom__test_pointer(s->win, s->scroller_x, s->scroller_y);
	return true;
}

/* The drawing calls alone, on a card-sized area. */

struct raw {
	struct atom_surface s;
	struct atom_rect r;
	int radius, width;
	uint8_t *mask;
};

static void raw_fill(void *arg)
{
	struct raw *d = arg;
	atom_draw_fill(&d->s, d->r, 0xff20242cu);
}

static void raw_blend(void *arg)
{
	struct raw *d = arg;
	atom_draw_fill(&d->s, d->r, 0x40e2b44au);
}

static void raw_rrect(void *arg)
{
	struct raw *d = arg;
	atom_draw_rrect(&d->s, d->r, d->radius, 0xff20242cu);
}

static void raw_border(void *arg)
{
	struct raw *d = arg;
	atom_draw_rrect_border(&d->s, d->r, d->radius, d->width, 0xffe2b44au);
}

static void raw_mask(void *arg)
{
	struct raw *d = arg;
	atom_draw_mask(&d->s, d->r.x, d->r.y, d->mask, d->r.w, d->r.h, d->r.w,
		0xffe8e6e3u);
}

static bool bench_raw(unsigned scale120)
{
	struct raw d = {
		.r = { 8, 8, (int)(480 * scale120 / 120), (int)(120 * scale120 / 120) },
		.radius = (int)(8 * scale120 / 120),
		.width = (int)((scale120 + 60) / 120),
	};
	int w = d.r.w + 16, h = d.r.h + 16;
	size_t area = (size_t)d.r.w * (size_t)d.r.h;
	uint32_t *px = calloc((size_t)w * (size_t)h, sizeof(*px));
	d.mask = malloc(area);
	if (px == NULL || d.mask == NULL) {
		free(px);
		free(d.mask);
		return false;
	}
	/* Like text: mostly empty, some solid, some edges. */
	for (size_t i = 0; i < area; i++) {
		unsigned k = (unsigned)(i * 2654435761u >> 24) & 0xff;
		d.mask[i] = (uint8_t)(k < 180 ? 0 : k < 220 ? 255 : k);
	}
	atom_surface_init(&d.s, px, w, h, w);
	bench("call: fill", raw_fill, &d);
	bench("call: blend", raw_blend, &d);
	bench("call: rounded", raw_rrect, &d);
	bench("call: border", raw_border, &d);
	bench("call: mask", raw_mask, &d);
	printf("  pixels, calls  %016llx\n", (unsigned long long)pixel_sum(&d.s));
	free(px);
	free(d.mask);
	return true;
}

int main(int argc, char **argv)
{
	static const unsigned scales[] = { 120, 150, 240 };
	if (argc == 3 && strcmp(argv[1], "--ms") == 0) {
		budget_ms = atof(argv[2]);
	} else if (argc != 1) {
		fprintf(stderr, "usage: bench [--ms MILLISECONDS]\n");
		return 2;
	}
	if (atom_init() != 0) {
		fprintf(stderr, "bench: %s\n", atom_error());
		return 1;
	}
	printf("tam-atom %s\n", atom_version());
	for (size_t i = 0; i < sizeof(scales) / sizeof(scales[0]); i++) {
		struct scene s;
		if (!build(&s, scales[i])) {
			fprintf(stderr, "bench: cannot build the window\n");
			return 1;
		}
		const struct atom_surface *px = atom_win_render(s.win);
		printf("\nscale %.2f, %dx%d pixels; times in ms\n",
			scales[i] / 120.0, px->w, px->h);
		printf("  %-18s %9s %9s %9s %6s\n", "", "least", "median", "p95", "n");
		uint64_t still = pixel_sum(px);
		bench("whole window", redraw, s.win);
		bench("list", redraw, s.list);
		bench("text", redraw, s.text);
		bench("search field", redraw, s.search);
		atom__test_pointer(s.win, s.list_x, s.list_y);
		s.step = 0;
		bench("list scroll", scroll_step, &s);
		atom__test_pointer(s.win, s.scroller_x, s.scroller_y);
		s.step = 0;
		bench("scroller scroll", scroll_step, &s);
		struct scene more;
		if (!build_more(&more, scales[i], false)) {
			fprintf(stderr, "bench: cannot build the window\n");
			return 1;
		}
		bench("sideways scroll", side_step, &more);
		atom_del(more.win);
		if (!build_document(&more, scales[i])) {
			fprintf(stderr, "bench: cannot build the window\n");
			return 1;
		}
		bench("document", redraw, more.win);
		bench("document scroll", scroll_step, &more);
		atom_del(more.win);
		if (!build_more(&more, scales[i], true)) {
			fprintf(stderr, "bench: cannot build the window\n");
			return 1;
		}
		bench("nested scroll", scroll_step, &more);
		atom_del(more.win);
		printf("  pixels, window %016llx\n", (unsigned long long)still);
		if (!bench_raw(scales[i])) {
			fprintf(stderr, "bench: out of memory\n");
			return 1;
		}
		atom_del(s.win);
	}
	atom_shutdown();
	return 0;
}
