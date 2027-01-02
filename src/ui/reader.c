/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The reader: see atom/reader.h. A row is laid out from the byte it starts
 * at. Going up starts again from the beginning of the line above. */
#include "atom/reader.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <tam_kbd.h>
#include <tam_uni.h>

#include "../font/pen.h"
#include "atom/proto.h"
#include "win.h"

#define CHUNK 8192         /* text read at once; longer than any row */
#define RING 4096          /* rows remembered on the way up one long line */
#define ROWS_MAX 1024      /* rows on one screen */
#define COPY_MAX (16 * 1024 * 1024)
#define MEASURE 760        /* widest prose, logical pixels */

enum kind { PLAIN, GAP, PROSE, HEADING, ITEM, QUOTE, CODE, TABLE, RULE, SECTION_LABEL };

struct row {
	off_t at, end, next; /* its text is at..end; the next row starts at next */
	off_t text;          /* past a list item's marker */
	enum kind kind;
	int level;
	int x;               /* from the left edge of the view */
	int column;          /* column of the spread */
	bool span;           /* spans both columns in two-column mode */
	int y;               /* once placed: from the top of the view */
	int above, height;   /* height includes the space above the text */
	int ascent;
	bool first;          /* of its block */
};

struct reader {
	struct atom_reader_model model;
	const struct tam_render_styles *styles;
	const struct tam_render_links *links;
	const struct tam_render_blocks *blocks;
	struct atom_rect view, track;
	off_t top;
	int skip;            /* pixels of the top row above the view */
	double fraction;
	off_t current;
	ssize_t current_link, hover_link, pressed_link;
	bool wrap;
	int column, zoom, flow;
	off_t *spreads;
	size_t nspreads, spread_cap, spread;
	off_t anchor, caret; /* the selection */
	bool selecting, moved;
	bool dragging, sticky_drag, sticky_locked, skip_hover_latch, on_track;
	int drag_from;
	off_t drag_top;
	struct row *rows;    /* on the screen */
	size_t nrows, cap;
	bool stale;
	char *buf;           /* CHUNK bytes at buf_at */
	off_t buf_at;
	size_t buf_len;
	struct tam_render_styles marks;
	off_t marks_line;
	unsigned scale;
	int columns;
	int font, mono, heading[3]; /* the theme's sizes */
	/* Optional page typography, zero unless the style asks for it. */
	int leading, heading_space, title_space, divider;
	off_t line, line_to; /* no newline in between; line is a line's start */
	off_t spots_line;    /* rows known in a very long line */
	off_t *spots;
	size_t nspots, spots_cap;
};

static struct reader *get(const atom_widget *w)
{
	return w != NULL && w->cls == &atom__reader_class && !w->dead ? w->priv : NULL;
}

static int max_int(int a, int b) { return a > b ? a : b; }
static int min_int(int a, int b) { return a < b ? a : b; }

/* ---- Text ----------------------------------------------------------------- */

static off_t text_size(const struct reader *p)
{
	off_t size = p->model.size(p->model.data);
	return size > 0 ? size : 0;
}

/* Text from at on: a pointer and how much of it there is. */
static const char *text_at(struct reader *p, off_t at, size_t want, size_t *len)
{
	if (p->buf_len == 0 || at < p->buf_at ||
	    at + (off_t)want > p->buf_at + (off_t)p->buf_len) {
		p->buf_at = at;
		p->buf_len = p->model.read(p->model.data, at, p->buf, CHUNK);
	}
	*len = p->buf_len - (size_t)(at - p->buf_at);
	return p->buf + (at - p->buf_at);
}

/* The start of the line that holds at. */
static off_t line_start(struct reader *p, off_t at)
{
	char buf[1024];
	off_t from = at;
	while (at > 0) {
		if (at >= p->line && at <= p->line_to) {
			at = p->line;
			break;
		}
		size_t n = at < (off_t)sizeof(buf) ? (size_t)at : sizeof(buf);
		size_t got = p->model.read(p->model.data, at - (off_t)n, buf, n);
		if (got < n)
			return at; /* the text shrank */
		while (n > 0 && buf[n - 1] != '\n') {
			n--;
			at--;
		}
		if (n > 0)
			break;
	}
	if (at != p->line || from > p->line_to)
		p->line_to = from;
	p->line = at;
	return at;
}

/* Past the newline that ends the line from at on. */
static off_t line_end(struct reader *p, off_t at)
{
	for (;;) {
		size_t n;
		const char *s = text_at(p, at, 1, &n);
		if (n == 0)
			return at;
		const char *nl = memchr(s, '\n', n);
		if (nl != NULL)
			return at + (nl - s) + 1;
		at += (off_t)n;
	}
}

/* ---- Styles and fonts ----------------------------------------------------- */

static const struct tam_render_block *block_at(const struct reader *p, off_t at)
{
	size_t lo = 0, hi = p->blocks->count;
	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;
		if (p->blocks->items[mid].end <= at)
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo < p->blocks->count && p->blocks->items[lo].start <= at ?
		&p->blocks->items[lo] : NULL;
}

/* The first span that ends after at. */
static size_t span_from(const struct tam_render_styles *st, off_t at)
{
	size_t lo = 0, hi = st != NULL ? st->count : 0;
	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;
		if (st->spans[mid].end <= at)
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo;
}

static ssize_t link_at(const struct reader *p, off_t at)
{
	if (p->links == NULL)
		return -1;
	size_t lo = 0, hi = p->links->span_count;
	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;
		if (p->links->spans[mid].end <= at)
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo < p->links->span_count && p->links->spans[lo].start <= at ?
		(ssize_t)p->links->spans[lo].link_index : -1;
}

static struct atom_font *sized(const atom_widget *w, enum atom_font_role role,
	int logical)
{
	const struct reader *p = w->priv;
	struct atom_font *f = atom__font(w, role, max_int(6, logical * p->zoom / 100));
	return f != NULL || role == ATOM_FONT_SANS ? f :
		atom__font(w, ATOM_FONT_SANS, max_int(6, logical * p->zoom / 100));
}

static int metric(atom_widget *w, const char *prop)
{
	return atom_theme_metric(atom__theme(), "reader", w->style, NULL, prop);
}

static void read_theme(atom_widget *w, struct reader *p)
{
	p->font = metric(w, "font");
	p->mono = metric(w, "mono");
	p->heading[0] = metric(w, "h1");
	p->heading[1] = metric(w, "h2");
	p->heading[2] = metric(w, "h3");
	p->leading = metric(w, "leading");
	p->heading_space = metric(w, "heading-space");
	p->title_space = metric(w, "title-space");
	p->divider = metric(w, "divider");
}

static struct atom_font *font_for(const atom_widget *w, const struct row *r,
	unsigned char style)
{
	const struct reader *p = w->priv;
	switch (r->kind) {
	case PLAIN:
	case CODE:
	case TABLE:
	case RULE:
		return sized(w, ATOM_FONT_MONO, p->mono);
	case SECTION_LABEL:
		return sized(w, ATOM_FONT_SANS_BOLD, max_int(11, p->font - 3));
	case HEADING:
		return sized(w, style == TAM_RENDER_STYLE_CODE ? ATOM_FONT_MONO :
			ATOM_FONT_SANS_BOLD, r->level >= 1 && r->level <= 3 ?
			p->heading[r->level - 1] : p->font);
	default:
		break;
	}
	switch (style) {
	case TAM_RENDER_STYLE_CODE:
		return sized(w, ATOM_FONT_MONO, p->mono);
	case TAM_RENDER_STYLE_BOLD:
	case TAM_RENDER_STYLE_H1:
	case TAM_RENDER_STYLE_H2:
	case TAM_RENDER_STYLE_H3:
		return sized(w, ATOM_FONT_SANS_BOLD, p->font);
	case TAM_RENDER_STYLE_ITALIC:
		return sized(w, ATOM_FONT_SANS_ITALIC, p->font);
	default:
		return sized(w, ATOM_FONT_SANS, p->font);
	}
}

/* ---- One row -------------------------------------------------------------- */

static int zoomed(const atom_widget *w, int logical)
{
	const struct reader *p = w->priv;
	return atom__px(w, logical * p->zoom / 100);
}

static int flow_width(const atom_widget *w)
{
	const struct reader *p = w->priv;
	return p->flow == 2 ? max_int(1, (p->view.w - atom__px(w, 24)) / 2) : p->view.w;
}

/* Prose is centred and not too wide; plain text uses the whole view. */
static void column_of(const atom_widget *w, bool prose, int *left, int *width)
{
	int margin = atom__px(w, prose ? 20 : 8);
	int room = max_int(1, flow_width(w) - 2 * margin);
	*width = prose ? min_int(room, zoomed(w, MEASURE)) : room;
	*left = margin + (room - *width) / 2;
}

/* Spanning title width across both columns in two-column mode. */
static void span_of(const atom_widget *w, int *left, int *width)
{
	const struct reader *p = w->priv;
	int col_left, col_width;
	column_of(w, true, &col_left, &col_width);
	int right = (p->view.w - flow_width(w)) + col_left + col_width;
	*left = col_left;
	*width = max_int(1, right - col_left);
}

/* Characters one by one, with the font and place of each. */
struct walk {
	const atom_widget *w;
	const struct row *r;
	struct atom__pen pen;
	struct atom_font *font;
	off_t at;           /* the next character */
	size_t span;
	unsigned char style;
	/* The character just read. */
	uint32_t cp;
	off_t from;
	int64_t x0, x1;     /* 1/64 pixels from the row's x */
	unsigned char font_style;
};

static void walk_begin(struct walk *k, const atom_widget *w, const struct row *r,
	off_t at)
{
	const struct reader *p = w->priv;
	*k = (struct walk){ .w = w, .r = r, .at = at,
		.span = span_from(p->styles, at) };
}

/* Read a character before end; false at the end of the text. */
static bool walk_next(struct walk *k, off_t end, struct atom_surface *dst,
	int x, int y, atom_color color)
{
	struct reader *p = k->w->priv;
	if (k->at >= end)
		return false;
	size_t n;
	const char *s = text_at(p, k->at, end - k->at < 4 ? (size_t)(end - k->at) : 4, &n);
	if (n == 0)
		return false;
	uint32_t cp;
	size_t took = tam_utf8_decode(s, n, &cp);
	if (p->styles != NULL)
		while (k->span < p->styles->count && p->styles->spans[k->span].end <= k->at)
			k->span++;
	k->style = p->styles != NULL && k->span < p->styles->count &&
		p->styles->spans[k->span].start <= k->at ?
		p->styles->spans[k->span].style : TAM_RENDER_STYLE_NONE;
	if (k->font == NULL || k->style != k->font_style) {
		struct atom_font *f = font_for(k->w, k->r, k->style);
		if (f != k->font)
			k->pen.gid = 0;
		k->font = f;
		k->font_style = k->style;
	}
	struct atom_font *f = k->font;
	k->from = k->at;
	k->cp = cp;
	k->x0 = k->pen.x;
	k->at += (off_t)took;
	if (f == NULL) {
		/* No font at all: nothing to place. */
	} else if (cp == '\t') {
		struct atom__pen space = {0};
		atom__pen_step(f, &space, ' ', NULL, 0, 0);
		int64_t stop = max_int(64, (int)space.x) * INT64_C(8);
		k->pen.x = (k->pen.x / stop + 1) * stop;
		k->pen.gid = 0;
	} else if (cp != '\n' && cp != '\r') {
		if (cp < 32 || cp == 127)
			cp = 0xfffd;
		struct atom__pen at = k->pen;
		if (dst != NULL)
			at.x += (int64_t)x * 64;
		int64_t before = at.x;
		atom__pen_step(f, &at, cp, dst, y, color);
		k->pen.x += at.x - before;
		k->pen.gid = at.gid;
		k->pen.face = at.face;
	}
	k->x1 = k->pen.x;
	return true;
}

/* Lay out the row that starts at at. False at the end of the document. */
static bool row_layout(atom_widget *w, off_t at, struct row *r)
{
	struct reader *p = w->priv;
	off_t size = text_size(p);
	if (at < 0 || at >= size)
		return false;
	*r = (struct row){ .at = at, .text = at };
	const struct tam_render_block *b = NULL;
	size_t n;
	const char *s = text_at(p, at, 1, &n);
	if (n == 0)
		return false;
	if (p->blocks != NULL) {
		static const enum kind kinds[] = { PROSE, HEADING, ITEM, QUOTE, CODE,
			TABLE, RULE };
		b = block_at(p, at);
		r->kind = b == NULL ? (*s == '\n' ? GAP : PROSE) :
			b->kind < sizeof(kinds) / sizeof(kinds[0]) ? kinds[b->kind] : PROSE;
		r->level = b != NULL ? b->level : 0;
		r->first = b != NULL && b->start == at;
		if (r->kind == HEADING && r->level == 0)
			r->kind = SECTION_LABEL;
		r->span = p->flow == 2 && b != NULL && b->start == 0 &&
			r->kind == HEADING && r->level == 1;
	}

	int left, width;
	if (r->span)
		span_of(w, &left, &width);
	else
		column_of(w, p->blocks != NULL, &left, &width);
	r->x = left;
	struct atom_font *base = font_for(w, r, TAM_RENDER_STYLE_NONE);
	if (base == NULL)
		return false;
	r->ascent = base->ascent;
	int leading = r->kind == PLAIN || r->kind == TABLE ? 0 :
		zoomed(w, 3 + p->leading);
	int text_h = base->line_h + leading;
	r->ascent += leading / 2;
	int below = 0;
	if (r->kind == GAP) {
		*r = (struct row){ .at = at, .text = at, .end = at, .next = at + 1,
			.kind = GAP, .x = left, .height = zoomed(w, 10) };
		return true;
	}
	if (r->kind == RULE) {
		r->end = r->next = line_end(p, at);
		r->height = zoomed(w, 9);
		return true;
	}
	if (r->kind == HEADING && r->first && at > 0)
		r->above = zoomed(w, r->level <= 2 ? 10 + p->heading_space : 4);
	/* Air over a page title, which otherwise touches the top edge. */
	if (r->kind == HEADING && r->level == 1 && at == 0)
		r->above = zoomed(w, p->title_space);
	if (r->kind == SECTION_LABEL) {
		r->above = zoomed(w, 9);
		r->x += zoomed(w, 8);
	}
	if (r->kind == QUOTE)
		r->x += zoomed(w, 16);
	if (r->kind == CODE) {
		r->x += zoomed(w, 12);
		width -= zoomed(w, 12);
		if (r->first)
			r->above = zoomed(w, 6);
	}
	if (r->kind == ITEM) {
		/* The marker is the first span; the text hangs beside it. */
		size_t span = span_from(p->styles, b->start);
		off_t marker = p->styles != NULL && span < p->styles->count &&
			p->styles->spans[span].start == b->start &&
			p->styles->spans[span].style == TAM_RENDER_STYLE_HANGING_PREFIX ?
			p->styles->spans[span].end : b->start;
		struct row prefix = { .kind = PROSE };
		struct walk k;
		walk_begin(&k, w, &prefix, b->start);
		int64_t spaces = 0;
		bool lead = true;
		while (walk_next(&k, marker, NULL, 0, 0, 0)) {
			lead = lead && k.cp == ' ';
			if (lead)
				spaces = k.x1;
		}
		r->x += zoomed(w, 22) * b->level +
			max_int(zoomed(w, 20), (int)((k.pen.x - spaces + 63) / 64));
		if (r->first)
			r->text = marker;
	}
	width = max_int(1, width - (r->x - left));

	bool fixed = r->kind == PLAIN || r->kind == CODE || r->kind == TABLE;
	bool cut = r->kind == TABLE || (r->kind == PLAIN && !p->wrap);
	int64_t limit = (int64_t)width * 64;
	struct walk k;
	walk_begin(&k, w, r, r->text);
	off_t space = -1, after = -1; /* the last place to break */
	r->end = r->next = size;
	while (walk_next(&k, size, NULL, 0, 0, 0)) {
		if (k.cp == '\n') {
			r->end = k.from;
			r->next = k.at;
			break;
		}
		if (cut) {
			if (k.x1 <= limit + (int64_t)p->column * 64)
				continue;
			r->end = k.at;
			r->next = line_end(p, k.at);
			break;
		}
		if (!fixed && k.cp == ' ') {
			if (after != k.from)
				space = k.from;
			after = k.at;
			continue; /* spaces may hang over the edge */
		}
		if (k.x1 > limit && k.from > r->text) {
			bool word = !fixed && after > r->text;
			r->end = word ? space : k.from;
			r->next = word ? after : k.from;
			break;
		}
	}
	if (r->kind == CODE && b != NULL && r->next >= b->end)
		below = zoomed(w, 6);
	/* Room under a page title for its rule. */
	if (r->kind == HEADING && r->level == 1 && b != NULL && r->next >= b->end)
		below = zoomed(w, p->title_space);
	if (b != NULL && b->align != TAM_RENDER_ALIGN_LEFT &&
	    (r->kind == PROSE || r->kind == HEADING || r->kind == QUOTE)) {
		struct walk aligned;
		walk_begin(&aligned, w, r, r->text);
		while (walk_next(&aligned, r->end, NULL, 0, 0, 0))
			continue;
		int row_w = (int)((aligned.pen.x + 63) / 64);
		if (row_w < width)
			r->x += b->align == TAM_RENDER_ALIGN_CENTER
				? (width - row_w) / 2
				: width - row_w;
	}
	r->height = r->above + text_h + below;
	r->ascent += r->above;
	return true;
}

/* ---- Rows up and down ----------------------------------------------------- */

/* A line can be a whole file. Remember a row in it now and then, so that
 * going up need not start from its beginning each time. */
#define SPOT (64 * 1024)

static off_t spot_before(const struct reader *p, off_t line, off_t at)
{
	if (p->spots_line != line)
		return line;
	size_t lo = 0, hi = p->nspots;
	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;
		if (p->spots[mid] <= at)
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo > 0 ? p->spots[lo - 1] : line;
}

static void spot_add(struct reader *p, off_t line, off_t at)
{
	if (p->spots_line != line) {
		if (at - line < SPOT)
			return;
		p->spots_line = line;
		p->nspots = 0;
	}
	if (at - (p->nspots > 0 ? p->spots[p->nspots - 1] : line) < SPOT)
		return;
	if (p->nspots == p->spots_cap) {
		size_t cap = p->spots_cap != 0 ? p->spots_cap * 2 : 64;
		off_t *spots = realloc(p->spots, cap * sizeof(*spots));
		if (spots == NULL)
			return;
		p->spots = spots;
		p->spots_cap = cap;
	}
	p->spots[p->nspots++] = at;
}

struct up {
	off_t at;
	int height;
};

/* Go up from end while it costs no more than budget: one for each row, or
 * its height. At least one row when there is one. */
static off_t go_up(atom_widget *w, off_t end, int64_t budget, bool pixels,
	int64_t *used)
{
	struct reader *p = w->priv;
	int64_t spent = 0;
	struct up *ring = malloc(RING * sizeof(*ring));
	while (ring != NULL && end > 0 && spent < budget) {
		off_t line = line_start(p, end - 1);
		size_t slot = 0, held = 0;
		struct row r;
		for (off_t at = spot_before(p, line, end - 1);
		     at < end && row_layout(w, at, &r); at = r.next) {
			spot_add(p, line, at);
			ring[slot] = (struct up){ at, r.height };
			slot = (slot + 1) % RING;
			held += held < RING;
		}
		if (held == 0) {
			end = line; /* nothing to lay out with */
			continue;
		}
		bool full = false;
		while (held > 0) {
			slot = (slot + RING - 1) % RING;
			held--;
			int cost = pixels ? ring[slot].height : 1;
			if (spent > 0 && spent + cost > budget) {
				full = true;
				break;
			}
			spent += cost;
			end = ring[slot].at;
			if (spent >= budget)
				break;
		}
		if (full)
			break;
	}
	free(ring);
	if (used != NULL)
		*used = spent;
	return end;
}

static off_t align(atom_widget *w, off_t byte)
{
	struct reader *p = w->priv;
	off_t size = text_size(p);
	if (byte >= size)
		byte = size > 0 ? size - 1 : 0;
	off_t line = line_start(p, byte < 0 ? 0 : byte);
	off_t at = spot_before(p, line, byte);
	struct row r;
	while (row_layout(w, at, &r) && r.next <= byte) {
		at = r.next;
		spot_add(p, line, at);
	}
	return at;
}

/* A spread starts on a row boundary. Keep a heading or label with the
 * first content row when there is room to move them together. */
static off_t column_end_at(atom_widget *w, off_t at, int y_start)
{
	struct reader *p = w->priv;
	int y = y_start;
	struct row r;
	while (row_layout(w, at, &r)) {
		if (y > y_start && y + r.height > p->view.h)
			break;
		if (y > y_start && r.first && (r.kind == HEADING || r.kind == SECTION_LABEL)) {
			const struct tam_render_block *block = block_at(p, at);
			int avail = p->view.h - y_start;
			int group = r.height;
			struct row next;
			int first_content = 0;
			int table_rows = 0;
			for (off_t i = r.next; row_layout(w, i, &next); i = next.next) {
				group += next.height;
				if (i >= block->end && next.kind != GAP && !first_content) {
					first_content = group;
					if (next.kind == TABLE)
						table_rows = 3;
				}
				if (group > avail || (first_content && (next.kind != TABLE || table_rows-- <= 0)))
					break;
			}
			if (group > avail && first_content)
				group = first_content;
			if (group <= avail && y + group > p->view.h)
				break;
		}
		y += r.height;
		at = r.next;
		if (y >= p->view.h)
			break;
	}
	return at;
}

static off_t spread_end(atom_widget *w, off_t at)
{
	struct reader *p = w->priv;
	int y = 0;
	struct row r;
	while (y < p->view.h && row_layout(w, at, &r) && r.span) {
		y += r.height;
		at = r.next;
	}
	if (y >= p->view.h || at >= text_size(p))
		return at;
	return column_end_at(w, column_end_at(w, at, y), y);
}

/* Remember boundaries as they are visited so reversing a page turn restores
 * the same spread, including any space left below a heading break. */
static bool spread_push(struct reader *p, off_t at)
{
	if (p->nspreads == p->spread_cap) {
		size_t cap = p->spread_cap ? p->spread_cap * 2 : 32;
		off_t *items = realloc(p->spreads, cap * sizeof(*items));
		if (!items) return false;
		p->spreads = items;
		p->spread_cap = cap;
	}
	p->spreads[p->nspreads++] = at;
	return true;
}

static void locate_spread(atom_widget *w)
{
	struct reader *p = w->priv;
	if (!p->nspreads && !spread_push(p, 0)) return;
	while (p->spreads[p->nspreads - 1] <= p->top) {
		off_t start = p->spreads[p->nspreads - 1];
		off_t next = spread_end(w, start);
		if (next <= start || next >= text_size(p) || !spread_push(p, next))
			break;
	}
	size_t lo = 0, hi = p->nspreads;
	while (lo + 1 < hi) {
		size_t mid = lo + (hi - lo) / 2;
		if (p->spreads[mid] <= p->top) lo = mid;
		else hi = mid;
	}
	p->spread = lo;
	p->top = p->spreads[lo];
}

static bool push_row(struct reader *p, struct row r)
{
	if (p->nrows == p->cap) {
		size_t cap = p->cap != 0 ? p->cap * 2 : 64;
		struct row *rows = realloc(p->rows, cap * sizeof(*rows));
		if (rows == NULL)
			return false;
		p->rows = rows;
		p->cap = cap;
	}
	p->rows[p->nrows++] = r;
	return true;
}

/* Lay out the screen. Returns the height of the text on it. */
static int place(atom_widget *w)
{
	struct reader *p = w->priv;
	int y = -p->skip;
	p->nrows = 0;
	off_t at = p->top;
	int column = 0;
	int col_top = 0;
	off_t limit = text_size(p);
	if (p->flow == 2) {
		struct row r;
		while (y < p->view.h && p->nrows < ROWS_MAX &&
		       row_layout(w, at, &r) && r.span) {
			r.y = y;
			r.column = 0;
			if (!push_row(p, r))
				break;
			y += r.height;
			at = r.next;
		}
		col_top = y;
		limit = column_end_at(w, at, col_top);
	}
	while (y < p->view.h && p->nrows < ROWS_MAX) {
		struct row r;
		if (!row_layout(w, at, &r))
			break;
		r.y = y;
		r.column = column;
		if (!push_row(p, r))
			break;
		y += r.height;
		at = r.next;
		if (at >= limit) {
			if (p->flow != 2 || column || at >= text_size(p)) break;
			column = 1;
			y = col_top;
			limit = column_end_at(w, at, col_top);
		}
	}
	p->stale = false;
	return y;
}

static bool shows_end(const struct reader *p)
{
	return p->nrows == 0 || p->rows[p->nrows - 1].next >= text_size(p);
}

/* Lay out again, and fill the view when the end has come up into it. */
static void settle(atom_widget *w)
{
	struct reader *p = w->priv;
	if (atom_rect_empty(p->view))
		return;
	if (p->flow == 2) {
		p->skip = 0;
		locate_spread(w);
		place(w);
		return;
	}
	int bottom = place(w);
	int slack = p->view.h - bottom;
	if (slack <= 0 || !shows_end(p) || (p->top == 0 && p->skip == 0))
		return;
	/* Up by the empty space: first the hidden part of the top row. */
	p->skip -= slack;
	while (p->skip < 0 && p->top > 0) {
		int64_t used = 0;
		off_t up = go_up(w, p->top, 1, true, &used);
		if (up >= p->top)
			break;
		p->top = up;
		p->skip += (int)used;
	}
	if (p->skip < 0)
		p->skip = 0;
	place(w);
}

static void fresh(atom_widget *w)
{
	struct reader *p = w->priv;
	if (p->stale)
		settle(w);
}

/* Another top or column. */
static void stale(atom_widget *w)
{
	struct reader *p = w->priv;
	p->stale = true;
	atom__damage(w);
}

/* Rows start elsewhere: another width, size or wrapping. */
static void rewrap(atom_widget *w)
{
	struct reader *p = w->priv;
	p->nspreads = 0;
	int columns = atom_reader_columns(w);
	p->nspots = 0;
	p->spots_line = -1;
	p->top = align(w, p->top);
	p->skip = 0;
	stale(w);
	if (p->view.w > 0 && columns != p->columns) {
		p->columns = columns;
		if (p->model.columns != NULL)
			p->model.columns(p->model.data, columns);
	}
}

/* The text itself may be different. */
static void forget(struct reader *p)
{
	p->nspreads = 0;
	p->buf_len = 0;
	p->line = p->line_to = 0;
	p->nspots = 0;
	p->spots_line = -1;
	p->marks_line = -1;
}

static bool scroll_by(atom_widget *w, double delta)
{
	struct reader *p = w->priv;
	fresh(w);
	if (p->flow == 2) {
		/* Accumulate fine touchpad motion. A wheel notch or a page key
		 * moves one spread. */
		p->fraction += delta;
		if (p->fraction > -atom__px(w, 24) && p->fraction < atom__px(w, 24))
			return false;
		bool forward = p->fraction > 0;
		p->fraction = 0;
		if ((forward && shows_end(p)) || (!forward && !p->spread))
			return false;
		off_t next = forward ? p->rows[p->nrows - 1].next : p->spreads[p->spread - 1];
		atom_reader_top_set(w, next);
		fresh(w);
		atom__emit(w, ATOM_CHANGED);
		return true;
	}
	off_t mark[2] = { -1, -1 };
	int mark_y[2] = { 0, 0 };
	if (p->nrows > 0) {
		const struct row *last = &p->rows[p->nrows - 1];
		mark[0] = p->rows[0].at;
		mark_y[0] = p->rows[0].y;
		mark[1] = last->at;
		mark_y[1] = last->y;
	}
	delta += p->fraction;
	int64_t step = (int64_t)delta;
	p->fraction = delta - (double)step;
	off_t top = p->top;
	int skip = p->skip;
	int64_t to = p->skip + step;
	struct row r;
	while (to > 0 && row_layout(w, p->top, &r) && to >= r.height &&
	       r.next < text_size(p)) {
		to -= r.height;
		p->top = r.next;
	}
	while (to < 0 && p->top > 0) {
		int64_t used = 0;
		off_t up = go_up(w, p->top, 1, true, &used);
		if (up >= p->top)
			break;
		p->top = up;
		to += used;
	}
	p->skip = to > 0 ? (int)to : 0;
	settle(w);
	if (p->top == top && p->skip == skip) {
		p->fraction = 0;
		return false;
	}
	/* Move the pixels when a row of before is still in view. */
	int dy = p->view.h;
	for (size_t i = 0; i < p->nrows; i++)
		for (int k = 0; k < 2; k++)
			if (p->rows[i].at == mark[k])
				dy = p->rows[i].y - mark_y[k];
	if (atom__win_shift(w, p->view, 0, dy)) {
		atom__damage_area(w, atom__shift_strip(&atom__win(w)->shift));
		atom__damage_area(w, p->track);
	} else {
		atom__damage(w);
	}
	atom__emit(w, ATOM_CHANGED);
	return true;
}

/* ---- Pointer -------------------------------------------------------------- */

static const struct row *row_at(atom_widget *w, int x, int y)
{
	struct reader *p = w->priv;
	y -= p->view.y;
	int column = p->flow == 2 && x >= p->view.x + p->view.w / 2;
	const struct row *last = NULL;
	for (size_t i = 0; i < p->nrows; i++) {
		if (p->rows[i].span) {
			if (y < p->rows[i].y + p->rows[i].height)
				return &p->rows[i];
			continue;
		}
		if (p->rows[i].column != column) continue;
		last = &p->rows[i];
		if (y < last->y + last->height) break;
	}
	return last;
}

/* The byte nearest to a point, and the link right under it. */
static off_t byte_at(atom_widget *w, int x, int y, ssize_t *link)
{
	struct reader *p = w->priv;
	const struct row *r = row_at(w, x, y);
	*link = -1;
	if (r == NULL)
		return 0;
	int col_x = r->span ? 0 : r->column * (p->view.w - flow_width(w));
	int64_t want = (int64_t)(x - p->view.x - col_x - r->x) * 64;
	if (r->kind == PLAIN && !p->wrap)
		want += (int64_t)p->column * 64;
	struct walk k;
	walk_begin(&k, w, r, r->text);
	bool on_row = y - p->view.y >= r->y + r->above &&
		y - p->view.y < r->y + r->height;
	while (walk_next(&k, r->end, NULL, 0, 0, 0)) {
		if (want < k.x1) {
			if (on_row && want >= k.x0)
				*link = link_at(p, k.from);
			return want < (k.x0 + k.x1) / 2 ? k.from : k.at;
		}
	}
	return r->end;
}

static struct atom_rect thumb(const struct reader *p)
{
	off_t size = text_size(p);
	struct atom_rect t = p->track;
	off_t shown = p->nrows > 0 ? p->rows[p->nrows - 1].next - p->top : 0;
	if (size <= 0 || shown >= size)
		return t;
	int h = min_int(t.h, max_int(2 * t.w, (int)((double)t.h * (double)shown / (double)size)));
	double place_at = shows_end(p) ? 1.0 : (double)p->top / (double)(size - shown);
	t.y += (int)((t.h - h) * (place_at > 1.0 ? 1.0 : place_at));
	t.h = h;
	return t;
}

static void drag_to(atom_widget *w, int y)
{
	struct reader *p = w->priv;
	int travel = p->track.h - thumb(p).h;
	if (travel <= 0)
		return;
	off_t size = text_size(p);
	double at = (double)p->drag_top + (double)(y - p->drag_from) / travel * (double)size;
	off_t top = align(w, at <= 0 ? 0 : at >= (double)size ? size : (off_t)at);
	if (top == p->top)
		return;
	p->top = top;
	p->skip = 0;
	settle(w);
	atom__damage(w);
	atom__emit(w, ATOM_CHANGED);
}

static bool selected(const struct reader *p, off_t *lo, off_t *hi)
{
	*lo = p->anchor < p->caret ? p->anchor : p->caret;
	*hi = p->anchor < p->caret ? p->caret : p->anchor;
	return *lo < *hi;
}

static void hover_link(atom_widget *w, ssize_t link)
{
	struct reader *p = w->priv;
	if (link == p->hover_link)
		return;
	p->hover_link = link;
	atom__cursor_refresh(w);
	if (p->model.hover != NULL)
		p->model.hover(p->model.data, link);
}

static void release_sticky(atom_widget *w)
{
	struct reader *p = w->priv;
	if (!p->sticky_drag && !p->sticky_locked)
		return;
	p->dragging = p->sticky_drag = p->sticky_locked = false;
	atom__win_sticky_scroll_set(w, false, false);
	atom__cursor_refresh(w);
	atom__damage_area(w, p->track);
}

static void sticky_release(atom_widget *w, bool by_click)
{
	struct reader *p = w->priv;
	struct atom_win *win = atom__win(w);
	if (by_click && win != NULL &&
	    atom_rect_contains(thumb(p), win->pointer_x, win->pointer_y))
		p->skip_hover_latch = true;
	release_sticky(w);
}

static void set_on_track(atom_widget *w, bool on)
{
	struct reader *p = w->priv;
	if (p->on_track == on)
		return;
	p->on_track = on;
	atom__cursor_refresh(w);
}

static bool on_press(atom_widget *w, const struct atom_event *ev)
{
	struct reader *p = w->priv;
	fresh(w);
	if (p->sticky_drag || p->sticky_locked) {
		p->sticky_drag = p->sticky_locked = false;
		atom__win_sticky_scroll_set(w, false, false);
		atom__damage_area(w, p->track);
	}
	p->skip_hover_latch = false;
	p->selecting = p->dragging = false;
	if (atom_rect_contains(p->track, ev->x, ev->y)) {
		struct atom_rect t = thumb(p);
		if (atom_rect_contains(t, ev->x, ev->y) &&
		    !(shows_end(p) && p->top == 0 && p->skip == 0)) {
			p->dragging = p->sticky_drag = p->sticky_locked = true;
			p->drag_from = ev->y;
			p->drag_top = p->top;
			hover_link(w, -1);
			atom__win_sticky_scroll_set(w, true, true);
			atom__cursor_refresh(w);
			atom__damage_area(w, p->track);
		} else if (!atom_rect_contains(t, ev->x, ev->y)) {
			scroll_by(w, ev->y < t.y ? -p->view.h : p->view.h);
		}
		return true;
	}
	off_t at = byte_at(w, ev->x, ev->y, &p->pressed_link);
	if ((ev->mods & ATOM_MOD_SHIFT) == 0)
		p->anchor = at;
	p->caret = at;
	p->selecting = true;
	p->moved = (ev->mods & ATOM_MOD_SHIFT) != 0;
	atom__damage(w);
	return true;
}

static bool on_motion(atom_widget *w, const struct atom_event *ev)
{
	struct reader *p = w->priv;
	set_on_track(w, ev->inside && atom_rect_contains(p->track, ev->x, ev->y));
	if (p->dragging && p->sticky_drag && !w->pressed) {
		fresh(w);
		if ((shows_end(p) && p->top == 0 && p->skip == 0) ||
		    (!p->sticky_locked && (ev->x < p->track.x || ev->x >= p->track.x + p->track.w))) {
			release_sticky(w);
		} else {
			drag_to(w, ev->y);
			return true;
		}
	}
	if (p->dragging && w->pressed) {
		drag_to(w, ev->y);
		return true;
	}
	fresh(w);
	if (p->skip_hover_latch &&
	    (shows_end(p) && p->top == 0 && p->skip == 0 ? true :
	    !atom_rect_contains(thumb(p), ev->x, ev->y)))
		p->skip_hover_latch = false;
	if (!p->selecting && !w->pressed && !p->dragging && ev->inside &&
	    !p->skip_hover_latch &&
	    !(shows_end(p) && p->top == 0 && p->skip == 0) &&
	    atom_rect_contains(thumb(p), ev->x, ev->y)) {
		p->dragging = p->sticky_drag = true;
		p->drag_from = ev->y;
		p->drag_top = p->top;
		hover_link(w, -1);
		atom__win_sticky_scroll_set(w, true, false);
		atom__cursor_refresh(w);
		atom__damage_area(w, p->track);
		return true;
	}
	ssize_t link;
	off_t at = byte_at(w, ev->x, ev->y, &link);
	if (!p->selecting || !w->pressed) {
		hover_link(w, atom_rect_contains(p->view, ev->x, ev->y) ? link : -1);
		return false;
	}
	/* Past the edge, take the text there with it. */
	if (ev->y < p->view.y || ev->y >= p->view.y + p->view.h) {
		scroll_by(w, ev->y < p->view.y ? -atom__px(w, 24) : atom__px(w, 24));
		at = byte_at(w, ev->x, ev->y, &link);
	}
	if (at != p->caret) {
		p->caret = at;
		p->moved = true;
		atom__damage(w);
	}
	return true;
}

static void on_release(atom_widget *w, const struct atom_event *ev)
{
	struct reader *p = w->priv;
	bool was = p->selecting;
	if (p->sticky_locked) {
		p->drag_from = atom__win(w)->pointer_y;
		p->drag_top = p->top;
		p->selecting = false;
		return;
	}
	bool was_drag = p->dragging;
	if (p->sticky_drag) {
		p->sticky_drag = false;
		atom__win_sticky_scroll_set(w, false, false);
	}
	p->dragging = p->selecting = false;
	if (was_drag) {
		atom__cursor_refresh(w);
		atom__damage_area(w, p->track);
	}
	if (!was)
		return;
	off_t lo, hi;
	if (p->moved && selected(p, &lo, &hi)) {
		size_t len;
		char *text = atom_reader_selection_text(w, &len);
		if (text != NULL)
			atom_wl_window_set_primary(&atom__win(w)->wl, text, len);
		free(text);
		return;
	}
	const struct row *r = row_at(w, ev->x, ev->y);
	if (r == NULL || !ev->inside || p->model.click == NULL)
		return;
	ssize_t link;
	byte_at(w, ev->x, ev->y, &link);
	p->model.click(p->model.data, r->at, link == p->pressed_link ? link : -1);
}

/* ---- Keys ----------------------------------------------------------------- */

static bool on_key(atom_widget *w, const struct atom_event *ev)
{
	struct reader *p = w->priv;
	tam_key_event_t key;
	if (p->model.key != NULL &&
	    tam_kbd_event(&atom__win(w)->kbd, ev->key, &key) &&
	    p->model.key(p->model.data, &key))
		return true;
	if (w->dead)
		return true;
	unsigned mods = ev->mods & (ATOM_MOD_CTRL | ATOM_MOD_ALT | ATOM_MOD_META |
		ATOM_MOD_SHIFT);
	if (mods == ATOM_MOD_CTRL && ev->key == ATOM_KEY_C)
		return atom_reader_copy(w) == 0;
	if (mods == ATOM_MOD_CTRL && ev->key == ATOM_KEY_A) {
		atom_reader_selection_set(w, 0, text_size(p));
		return true;
	}
	if (mods != 0)
		return false;
	int page = max_int(1, p->view.h - zoomed(w, 40));
	switch (ev->key) {
	case ATOM_KEY_UP: scroll_by(w, -zoomed(w, 24)); return true;
	case ATOM_KEY_DOWN: scroll_by(w, zoomed(w, 24)); return true;
	case ATOM_KEY_PAGEUP: scroll_by(w, -page); return true;
	case ATOM_KEY_PAGEDOWN: scroll_by(w, page); return true;
	case ATOM_KEY_HOME: atom_reader_top_set(w, 0); break;
	case ATOM_KEY_END: atom_reader_top_set(w, atom_reader_page_back(w, text_size(p))); break;
	default: return false;
	}
	atom__emit(w, ATOM_CHANGED);
	return true;
}

static bool sticky_key(atom_widget *w, const struct atom_event *ev)
{
	struct reader *p = w->priv;
	if (!p->sticky_drag || ev->type != ATOM_EV_KEY || ev->mods != 0)
		return false;
	fresh(w);
	if (shows_end(p) && p->top == 0 && p->skip == 0)
		return false;
	int page = max_int(1, p->view.h - zoomed(w, 40));
	switch (ev->key) {
	case ATOM_KEY_UP: scroll_by(w, -zoomed(w, 24)); break;
	case ATOM_KEY_DOWN: scroll_by(w, zoomed(w, 24)); break;
	case ATOM_KEY_PAGEUP: scroll_by(w, -page); break;
	case ATOM_KEY_PAGEDOWN: scroll_by(w, page); break;
	case ATOM_KEY_HOME:
		atom_reader_top_set(w, 0);
		atom__emit(w, ATOM_CHANGED);
		break;
	case ATOM_KEY_END:
		atom_reader_top_set(w, atom_reader_page_back(w, text_size(p)));
		atom__emit(w, ATOM_CHANGED);
		break;
	default:
		return false;
	}
	p->drag_from = atom__win(w)->pointer_y;
	p->drag_top = p->top;
	return true;
}

static bool event(atom_widget *w, const struct atom_event *ev)
{
	struct reader *p = w->priv;
	switch (ev->type) {
	case ATOM_EV_PRESS: return on_press(w, ev);
	case ATOM_EV_MOTION: return on_motion(w, ev);
	case ATOM_EV_RELEASE: on_release(w, ev); return true;
	case ATOM_EV_LEAVE:
		p->skip_hover_latch = false;
		set_on_track(w, false);
		if (p->sticky_drag && !p->sticky_locked && !w->pressed)
			release_sticky(w);
		hover_link(w, -1);
		return false;
	case ATOM_EV_SCROLL:
		if (ev->axis == ATOM_VERTICAL && scroll_by(w, ev->delta)) {
			if (p->sticky_locked) {
				p->drag_from = atom__win(w)->pointer_y;
				p->drag_top = p->top;
			} else if (p->sticky_drag) {
				release_sticky(w);
			}
			return true;
		}
		return false;
	case ATOM_EV_KEY: return on_key(w, ev);
	default: return false;
	}
}

static uint32_t cursor(const atom_widget *w)
{
	const struct reader *p = w->priv;
	if (p->on_track || p->dragging)
		return ATOM_CURSOR_SHAPE_DEFAULT;
	return p->hover_link >= 0 ? ATOM_CURSOR_SHAPE_POINTER : ATOM_CURSOR_SHAPE_TEXT;
}

/* ---- Drawing -------------------------------------------------------------- */

struct paint {
	atom_color fg, muted, heading, link, code, code_bg, selected, mark, mark_cur,
		current, current_link, accent;
};

static atom_color ink(const struct paint *c, const struct row *r,
	unsigned char style)
{
	switch (style) {
	case TAM_RENDER_STYLE_LINK:
		return c->link;
	case TAM_RENDER_STYLE_CODE:
		return c->code;
	case TAM_RENDER_STYLE_LINK_URL:
	case TAM_RENDER_STYLE_EDGE:
	case TAM_RENDER_STYLE_STRIKE:
	case TAM_RENDER_STYLE_RULE:
		return c->muted;
	case TAM_RENDER_STYLE_TABLE_HDR:
		return c->heading;
	default:
		break;
	}
	return r->kind == HEADING ? c->heading : (r->kind == QUOTE || r->kind == SECTION_LABEL) ? c->muted : c->fg;
}

/* A stretch of one row with the same fill or underline. */
struct stretch {
	atom_color color;
	int x0, x1;
};

static void stretch_to(struct atom_surface *s, struct stretch *t,
	atom_color color, int x0, int x1, int y, int h)
{
	if (color == t->color && color != 0 && x0 <= t->x1) {
		t->x1 = x1;
		return;
	}
	if (t->color != 0)
		atom_draw_fill(s, (struct atom_rect){ t->x0, y, t->x1 - t->x0, h }, t->color);
	*t = (struct stretch){ color, x0, x1 };
}

static const struct tam_render_styles *marks_for(atom_widget *w, off_t line)
{
	struct reader *p = w->priv;
	if (p->model.marks == NULL)
		return NULL;
	if (p->marks_line != line) {
		p->marks.count = 0;
		p->marks_line = line;
		p->model.marks(p->model.data, line, &p->marks);
	}
	return p->marks.count > 0 ? &p->marks : NULL;
}

static void draw_row(atom_widget *w, struct atom_surface *s,
	const struct row *r, off_t line, const struct paint *c)
{
	struct reader *p = w->priv;
	int left, width;
	if (r->span)
		span_of(w, &left, &width);
	else
		column_of(w, p->blocks != NULL, &left, &width);
	int origin = p->view.x + (r->span ? 0 : r->column * (p->view.w - flow_width(w)));
	int x = origin + r->x, top = p->view.y + r->y;
	left += origin;
	if (r->kind == SECTION_LABEL) {
		struct walk label;
		walk_begin(&label, w, r, r->text);
		while (walk_next(&label, r->end, NULL, 0, 0, 0)) {}
		int badge = (int)((label.pen.x + 63) / 64) + zoomed(w, 16);
		atom_draw_fill(s, (struct atom_rect){ left, top + r->above,
			badge, r->height - r->above }, c->code_bg);
		atom_draw_fill(s, (struct atom_rect){ left, top + r->above,
			max_int(1, zoomed(w, 2)), r->height - r->above }, c->accent);
	}
	int thin = max_int(1, atom__px(w, 1));
	if (r->kind == RULE) {
		atom_draw_fill(s, (struct atom_rect){ left, top + r->height / 2, width,
			thin }, c->muted);
		return;
	}
	atom_color tint = 0;
	bool art = r->kind == CODE && p->model.illustration &&
		p->model.illustration(p->model.data, line, &tint);
	if (r->kind == CODE && !art)
		atom_draw_fill(s, (struct atom_rect){ left, top, width, r->height }, c->code_bg);
	if (r->kind == QUOTE)
		atom_draw_fill(s, (struct atom_rect){ left + zoomed(w, 2), top,
			max_int(1, zoomed(w, 3)), r->height }, c->accent);
	if (r->kind == GAP)
		return;
	int text_top = top + r->above, text_h = r->height - r->above;
	if (r->kind == HEADING && r->level == 1 && p->title_space) {
		const struct tam_render_block *b = block_at(p, r->at);
		if (b != NULL && r->next >= b->end) {
			text_h -= zoomed(w, p->title_space);
			atom_draw_fill(s, (struct atom_rect){ left,
				text_top + text_h + zoomed(w, p->title_space) / 2,
				width, thin }, atom__color(w, "rule"));
		}
	}
	if (r->at == p->current) {
		atom_draw_fill(s, (struct atom_rect){ left - atom__px(w, 6), text_top,
			width + atom__px(w, 12), text_h }, c->current);
		atom_draw_fill(s, (struct atom_rect){ left - atom__px(w, 6), text_top,
			max_int(1, atom__px(w, 3)), text_h }, c->accent);
	}
	int base = top + r->ascent;
	if (r->text > r->at) {
		/* The list marker, right before the text. */
		struct row marker = { .kind = PROSE };
		struct walk k;
		walk_begin(&k, w, &marker, r->at);
		while (walk_next(&k, r->text, NULL, 0, 0, 0))
			continue;
		int mx = x - (int)((k.pen.x + 63) / 64);
		walk_begin(&k, w, &marker, r->at);
		while (walk_next(&k, r->text, s, mx, base, c->accent))
			continue;
	}
	if (r->kind == PLAIN && !p->wrap)
		x -= p->column;

	const struct tam_render_styles *marks = marks_for(w, line);
	off_t lo, hi;
	bool any = selected(p, &lo, &hi);
	/* Fills first, then the text, so that no fill covers a letter. */
	size_t mark = span_from(marks, r->text);
	struct stretch fill = {0};
	struct walk k;
	walk_begin(&k, w, r, r->text);
	while (walk_next(&k, r->end, NULL, 0, 0, 0)) {
		while (marks != NULL && mark < marks->count && marks->spans[mark].end <= k.from)
			mark++;
		atom_color color = 0;
		if (any && k.from >= lo && k.from < hi)
			color = c->selected;
		else if (marks != NULL && mark < marks->count && marks->spans[mark].start <= k.from)
			color = marks->spans[mark].style == TAM_RENDER_STYLE_SEARCH_CUR ?
				c->mark_cur : c->mark;
		else if (p->current_link >= 0 && link_at(p, k.from) == p->current_link)
			color = c->current_link;
		else if (k.style == TAM_RENDER_STYLE_CODE && r->kind != CODE)
			color = c->code_bg;
		stretch_to(s, &fill, color, x + (int)(k.x0 / 64), x + (int)((k.x1 + 63) / 64),
			text_top, text_h);
	}
	stretch_to(s, &fill, 0, 0, 0, text_top, text_h);
	/* A selected line end shows as a little more. */
	if (any && r->end >= lo && r->next <= hi && r->next > r->end)
		atom_draw_fill(s, (struct atom_rect){ x + (int)(k.pen.x / 64), text_top,
			atom__px(w, 5), text_h }, c->selected);

	struct stretch under = {0}, strike = {0};
	walk_begin(&k, w, r, r->text);
	/* The style of a character is known only once it is read, so look at it
	 * first and then draw it from the same place. */
	for (;;) {
		struct walk look = k;
		if (!walk_next(&look, r->end, NULL, 0, 0, 0))
			break;
		atom_color color = art ? tint : ink(c, r, look.style);
		walk_next(&k, r->end, s, x, base, color);
		int x0 = x + (int)(k.x0 / 64), x1 = x + (int)((k.x1 + 63) / 64);
		bool link = link_at(p, k.from) >= 0;
		stretch_to(s, &under, link ? c->link : 0, x0, x1, base + 2 * thin, thin);
		stretch_to(s, &strike, k.style == TAM_RENDER_STYLE_STRIKE ? c->muted : 0,
			x0, x1, base - r->ascent / 4, thin);
	}
	stretch_to(s, &under, 0, 0, 0, base + 2 * thin, thin);
	stretch_to(s, &strike, 0, 0, 0, base - r->ascent / 4, thin);
}

static void draw(atom_widget *w, struct atom_surface *s)
{
	struct reader *p = w->priv;
	fresh(w);
	atom_draw_fill(s, w->geom, atom__color(w, "bg"));
	const struct paint c = {
		.fg = atom__color(w, "fg"), .muted = atom__color(w, "muted"),
		.heading = atom__color(w, "heading"), .link = atom__color(w, "link"),
		.code = atom__color(w, "code"), .code_bg = atom__color(w, "code-bg"),
		.selected = atom__color(w, "selected"), .mark = atom__color(w, "mark"),
		.mark_cur = atom__color(w, "mark-current"),
		.current = atom__color(w, "current"),
		.current_link = atom__color(w, "current-link"), .accent = atom__color(w, "accent"),
	};
	struct atom_rect old = atom_draw_clip(s, atom_rect_intersect(s->clip, p->view));
	int inset = atom__px(w, 20);
	int divider_top = inset;
	for (size_t i = 0; i < p->nrows; i++) {
		const struct row *r = &p->rows[i];
		int col_x = r->span ? p->view.x :
			p->view.x + r->column * (p->view.w - flow_width(w));
		int col_w = r->span ? p->view.w : flow_width(w);
		if (r->span && r->y + r->height > divider_top)
			divider_top = r->y + r->height;
		/* Some letters are taller than their row. Cut them there, or what
		 * shows would depend on which rows were drawn. */
		struct atom_rect all = atom_draw_clip(s, atom_rect_intersect(s->clip,
			(struct atom_rect){ col_x, p->view.y + r->y, col_w, r->height }));
		if (!atom_rect_empty(s->clip))
			draw_row(w, s, r, line_start(p, r->at), &c);
		atom_draw_clip(s, all);
	}
	if (p->flow == 2 && p->divider) {
		int line = max_int(1, atom__px(w, p->divider));
		int y0 = p->view.y + divider_top;
		int y1 = p->view.y + p->view.h - inset;
		if (y1 > y0)
			atom_draw_fill(s, (struct atom_rect){ p->view.x + (p->view.w - line) / 2,
				y0, line, y1 - y0 }, atom__color(w, "rule"));
	}
	atom_draw_clip(s, old);
	atom_draw_fill(s, p->track, atom__color(w, "track"));
	if (!(shows_end(p) && p->top == 0 && p->skip == 0))
		atom_draw_rrect(s, thumb(p), atom__px(w, 3),
			atom__color(w, p->dragging ? "drag-thumb" : "thumb"));
}

/* ---- The widget ----------------------------------------------------------- */

static void measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	(void)for_size;
	*min = atom__px(w, 80);
	*nat = atom__px(w, axis == ATOM_HORIZONTAL ? MEASURE : 480);
}

static void allocate(atom_widget *w)
{
	struct reader *p = w->priv;
	int bar = min_int(w->geom.w, max_int(1, atom__metric(w, "bar")));
	int font = p->font, mono = p->mono, h1 = p->heading[0];
	read_theme(w, p);
	bool reflow = font != p->font || mono != p->mono || h1 != p->heading[0] ||
		p->view.w != w->geom.w - bar || (p->flow == 2 && p->view.h != w->geom.h) || p->scale != atom__win(w)->scale120;
	p->scale = atom__win(w)->scale120;
	p->view = (struct atom_rect){ w->geom.x, w->geom.y, w->geom.w - bar, w->geom.h };
	p->track = (struct atom_rect){ w->geom.x + p->view.w, w->geom.y, bar, w->geom.h };
	if (reflow)
		rewrap(w);
	else
		stale(w);
}

static void translate(atom_widget *w, int dx, int dy)
{
	struct reader *p = w->priv;
	p->view.x += dx;
	p->view.y += dy;
	p->track.x += dx;
	p->track.y += dy;
}

static void destroy(atom_widget *w)
{
	struct reader *p = w->priv;
	free(p->rows);
	free(p->spreads);
	free(p->buf);
	free(p->spots);
	free(p->marks.spans);
}

const struct atom_class atom__reader_class = {
	.name = "reader",
	.measure = measure,
	.allocate = allocate,
	.translate = translate,
	.draw = draw,
	.event = event,
	.sticky_key = sticky_key,
	.sticky_release = sticky_release,
	.destroy = destroy,
	.cursor = cursor,
	.focusable = true,
	.takes_tab = true,
};

atom_widget *atom_reader_add(atom_widget *parent,
	const struct atom_reader_model *model)
{
	if (model == NULL || model->read == NULL || model->size == NULL)
		return NULL;
	atom_widget *w = atom__new(&atom__reader_class, parent, sizeof(struct reader));
	if (w == NULL)
		return NULL;
	struct reader *p = w->priv;
	p->buf = malloc(CHUNK);
	if (p->buf == NULL) {
		atom_del(w);
		return NULL;
	}
	p->model = *model;
	p->wrap = true;
	p->zoom = 100;
	p->current = -1;
	forget(p);
	read_theme(w, p);
	p->current_link = p->hover_link = p->pressed_link = -1;
	p->stale = true;
	w->expand_x = w->expand_y = 1;
	return w;
}

void atom_reader_tables_set(atom_widget *w,
	const struct tam_render_styles *styles,
	const struct tam_render_links *links,
	const struct tam_render_blocks *blocks)
{
	struct reader *p = get(w);
	if (p == NULL)
		return;
	p->styles = blocks != NULL ? styles : NULL;
	p->links = blocks != NULL ? links : NULL;
	p->blocks = blocks;
	forget(p);
	p->top = 0;
	p->skip = 0;
	p->anchor = p->caret = 0;
	p->current = -1;
	p->current_link = p->pressed_link = -1;
	hover_link(w, -1);
	stale(w);
}

void atom_reader_refresh(atom_widget *w)
{
	struct reader *p = get(w);
	if (p == NULL)
		return;
	forget(p);
	off_t size = text_size(p);
	if (p->anchor > size)
		p->anchor = size;
	if (p->caret > size)
		p->caret = size;
	if (p->top >= size) {
		p->top = size > 0 ? align(w, size) : 0;
		p->skip = 0;
	}
	stale(w);
	if (p->sticky_drag) {
		fresh(w);
		if (shows_end(p) && p->top == 0 && p->skip == 0)
			release_sticky(w);
	}
}

off_t atom_reader_top_get(const atom_widget *w)
{
	const struct reader *p = get(w);
	return p != NULL ? p->top : 0;
}

void atom_reader_top_set(atom_widget *w, off_t row)
{
	struct reader *p = get(w);
	if (p == NULL)
		return;
	if (row == p->top && p->skip == 0)
		return;
	p->top = row < 0 ? 0 : row;
	p->skip = 0;
	p->fraction = 0;
	stale(w);
}

void atom_reader_current_set(atom_widget *w, off_t row, ssize_t link)
{
	struct reader *p = get(w);
	if (p == NULL || (p->current == row && p->current_link == link))
		return;
	p->current = row;
	p->current_link = link;
	atom__damage(w);
}

void atom_reader_wrap_set(atom_widget *w, bool wrap)
{
	struct reader *p = get(w);
	if (p == NULL || p->wrap == wrap)
		return;
	p->wrap = wrap;
	rewrap(w);
}

/* A column is kept in pixels, which the drawing and the pointer need. */
static int cell(const atom_widget *w)
{
	const struct reader *p = w->priv;
	struct atom_font *f = sized(w, ATOM_FONT_MONO, p->mono);
	return f != NULL ? max_int(1, atom_text_width(f, "0000000000", 10) / 10) : 1;
}

void atom_reader_column_set(atom_widget *w, int column)
{
	struct reader *p = get(w);
	if (p == NULL || column < 0 || column > 100000)
		return;
	int pixels = column * cell(w);
	if (pixels == p->column)
		return;
	p->column = pixels;
	stale(w);
}

void atom_reader_flow_set(atom_widget *w, int columns)
{
	struct reader *p = get(w);
	int flow = columns == 2 ? 2 : 1;
	if (!p || p->flow == flow) return;
	p->flow = flow;
	p->fraction = 0;
	rewrap(w);
}

void atom_reader_zoom_set(atom_widget *w, int percent)
{
	struct reader *p = get(w);
	if (p == NULL)
		return;
	percent = percent < 50 ? 50 : percent > 300 ? 300 : percent;
	if (percent == p->zoom)
		return;
	p->zoom = percent;
	rewrap(w);
}

int atom_reader_zoom_get(const atom_widget *w)
{
	const struct reader *p = get(w);
	return p != NULL ? p->zoom : 100;
}

bool atom_reader_next(atom_widget *w, off_t row, off_t *next)
{
	struct reader *p = get(w);
	struct row r;
	if (p == NULL || !row_layout(w, row, &r))
		return false;
	*next = r.next;
	return true;
}

off_t atom_reader_back(atom_widget *w, off_t end, int rows)
{
	return get(w) != NULL && rows > 0 ? go_up(w, end, rows, false, NULL) : end;
}

off_t atom_reader_page_back(atom_widget *w, off_t end)
{
	struct reader *p = get(w);
	if (!p || p->flow == 2) return p ? align(w, end) : end;
	return go_up(w, end, max_int(1, p->view.h), true, NULL);
}

off_t atom_reader_align(atom_widget *w, off_t byte)
{
	return get(w) != NULL ? align(w, byte) : 0;
}

size_t atom_reader_rows(atom_widget *w, off_t *rows, size_t cap, bool *at_end)
{
	struct reader *p = get(w);
	if (at_end != NULL)
		*at_end = true;
	if (p == NULL)
		return 0;
	fresh(w);
	size_t n = 0;
	const struct row *last = NULL;
	for (size_t i = 0; i < p->nrows; i++) {
		const struct row *r = &p->rows[i];
		/* A row taller than the view still counts as shown. */
		if (r->y < 0 || (r->y + r->height > p->view.h && n > 0))
			continue;
		if (rows != NULL && n < cap)
			rows[n] = r->at;
		n++;
		last = r;
	}
	if (at_end != NULL)
		*at_end = last == NULL ? text_size(p) == 0 : last->next >= text_size(p);
	return n;
}

int atom_reader_columns(atom_widget *w)
{
	struct reader *p = get(w);
	if (p == NULL)
		return 80;
	/* Also before the document has its blocks, which come from tables
	 * rendered at this width. */
	int left, width;
	column_of(w, true, &left, &width);
	struct atom_font *f = sized(w, ATOM_FONT_MONO, p->mono);
	struct atom__pen pen = {0};
	if (f != NULL)
		atom__pen_step(f, &pen, '0', NULL, 0, 0);
	return pen.x > 0 ? max_int(1, (int)((int64_t)width * 64 / pen.x)) : 80;
}

bool atom_reader_selection_get(const atom_widget *w, off_t *start, off_t *end)
{
	const struct reader *p = get(w);
	return p != NULL && selected(p, start, end);
}

void atom_reader_selection_set(atom_widget *w, off_t start, off_t end)
{
	struct reader *p = get(w);
	if (p == NULL)
		return;
	off_t size = text_size(p);
	p->anchor = start < 0 ? 0 : start > size ? size : start;
	p->caret = end < 0 ? 0 : end > size ? size : end;
	atom__damage(w);
}

char *atom_reader_selection_text(atom_widget *w, size_t *len)
{
	struct reader *p = get(w);
	off_t lo, hi;
	if (p == NULL || !selected(p, &lo, &hi))
		return NULL;
	size_t want = hi - lo > COPY_MAX ? COPY_MAX : (size_t)(hi - lo);
	char *text = malloc(want + 1);
	if (text == NULL)
		return NULL;
	size_t n = 0;
	while (n < want) {
		size_t got = p->model.read(p->model.data, lo + (off_t)n, text + n, want - n);
		if (got == 0)
			break;
		n += got;
	}
	/* The clipboard takes UTF-8 text only. */
	for (size_t i = 0; i < n;) {
		uint32_t cp;
		size_t took = tam_utf8_decode(text + i, n - i, &cp);
		if (cp == 0 || !tam_utf8_valid(text + i, took))
			text[i] = '?';
		i += took;
	}
	text[n] = '\0';
	*len = n;
	return text;
}

int atom_reader_copy(atom_widget *w)
{
	size_t len;
	char *text = atom_reader_selection_text(w, &len);
	if (text == NULL)
		return -1;
	bool ok = atom_wl_window_set_clipboard(&atom__win(w)->wl, text, len);
	free(text);
	return ok ? 0 : -1;
}
