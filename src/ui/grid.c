/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A grid of fixed-width characters: see atom/grid.h. */
#include "atom/grid.h"

#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <tam_kbd.h>
#include <tam_uni.h>

#include "atom/proto.h"
#include "scroll.h"
#include "win.h"

#define TEXT_MAX 28 /* of one cell, with its combining marks and the NUL */
#define CELLS_MAX 1000 /* across and down */
#define PASTE_MAX (64u * 1024u * 1024u)
#define PASTE_WAIT_MS 10000 /* without a byte */

struct cell {
	char text[TEXT_MAX];
	struct atom_grid_style style;
	unsigned char width; /* 0 for the second half of a wide character */
};

struct place {
	int row, col;
	enum atom_grid_cursor shape;
};

struct grid {
	struct atom_scroll scroll; /* first, as in the scroller */
	struct atom_grid_model model;
	struct cell *cells, *shown;
	int rows, cols;
	int cell_w, cell_h, ascent;
	int zoom;
	struct place cursor, shown_cursor; /* row -1 for none */
	size_t first, last;
	bool painting, moving;
	double wheel;
	unsigned held; /* the button that is down, as TAM_MOUSE_*, plus one */
	struct tam_compose compose;
	uint32_t compose_serial;
	int paste_fd, paste_timer, pastes;
	char *paste;
	size_t paste_len, paste_cap;
};

static const struct atom_grid_style plain = { -1, -1, 0 };

static struct grid *get(const atom_widget *w)
{
	return w != NULL && w->cls == &atom__grid_class && !w->dead ? w->priv : NULL;
}

static int max_int(int a, int b) { return a > b ? a : b; }
static int min_int(int a, int b) { return a < b ? a : b; }

static struct atom_font *font(const atom_widget *w, unsigned attrs)
{
	const struct grid *p = w->priv;
	int px = max_int(6, atom_theme_metric(atom__theme(), "grid", w->style, NULL,
		"font") * p->zoom / 100);
	struct atom_font *f = NULL;
	if ((attrs & ATOM_GRID_BOLD) != 0)
		f = atom__font(w, ATOM_FONT_MONO_BOLD, px);
	else if ((attrs & ATOM_GRID_ITALIC) != 0)
		f = atom__font(w, ATOM_FONT_MONO_ITALIC, px);
	return f != NULL ? f : atom__font(w, ATOM_FONT_MONO, px);
}

static struct cell *at(struct cell *cells, const struct grid *p, int row, int col)
{
	return &cells[(size_t)row * (size_t)p->cols + (size_t)col];
}

static bool same_cell(const struct cell *a, const struct cell *b)
{
	return a->width == b->width && a->style.fg == b->style.fg &&
		a->style.bg == b->style.bg && a->style.attrs == b->style.attrs &&
		strcmp(a->text, b->text) == 0;
}

/* ---- Cells ---------------------------------------------------------------- */

static void blank(struct cell *c, struct atom_grid_style style)
{
	c->text[0] = '\0';
	c->style = style;
	c->width = 1;
}

/* Half of a wide character does not stay behind when the other half goes. */
static void part(struct grid *p, int row, int col)
{
	struct cell *c = at(p->cells, p, row, col);
	if (c->width == 0 && col > 0)
		blank(c - 1, c[-1].style);
	if (c->width == 2 && col + 1 < p->cols)
		blank(c + 1, c[1].style);
}

void atom_grid_put(atom_widget *w, int row, int col, int width,
	const char *text, size_t len, struct atom_grid_style style)
{
	struct grid *p = get(w);
	if (p == NULL || !p->painting || row < 0 || row >= p->rows || col < 0 ||
	    width < 1 || width > 2 || col + width > p->cols || text == NULL)
		return;
	for (int i = 0; i < width; i++)
		part(p, row, col + i);
	struct cell *c = at(p->cells, p, row, col);
	blank(c, style);
	c->width = (unsigned char)width;
	if (len >= TEXT_MAX) /* leave out the marks that are too many */
		for (len = TEXT_MAX - 1; len > 0 && ((unsigned char)text[len] & 0xc0) == 0x80;)
			len--;
	if (!(len == 1 && text[0] == ' ')) {
		memcpy(c->text, text, len);
		c->text[len] = '\0';
	}
	if (width == 2) {
		blank(c + 1, style);
		c[1].width = 0;
	}
}

void atom_grid_fill(atom_widget *w, int row, int col, int rows, int cols,
	struct atom_grid_style style)
{
	struct grid *p = get(w);
	if (p == NULL || !p->painting)
		return;
	int bottom = min_int(p->rows, row + rows), right = min_int(p->cols, col + cols);
	for (int r = max_int(0, row); r < bottom; r++)
		for (int c = max_int(0, col); c < right; c++) {
			part(p, r, c);
			blank(at(p->cells, p, r, c), style);
		}
}

void atom_grid_cursor_set(atom_widget *w, int row, int col,
	enum atom_grid_cursor shape)
{
	struct grid *p = get(w);
	if (p == NULL || !p->painting)
		return;
	bool in = row >= 0 && row < p->rows && col >= 0 && col < p->cols;
	p->cursor = (struct place){ in ? row : -1, in ? col : -1, shape };
}

/* From cell a up to b, with room for letters that lean out of theirs. */
static struct atom_rect cells_rect(const atom_widget *w, int row, int a, int b)
{
	const struct grid *p = w->priv;
	return atom_rect_intersect((struct atom_rect){
		p->scroll.view.x + (a - 1) * p->cell_w, p->scroll.view.y + row * p->cell_h,
		(b - a + 2) * p->cell_w, p->cell_h }, p->scroll.view);
}

static void damage_cursor(atom_widget *w, const struct place *c)
{
	if (c->row >= 0)
		atom__damage_area(w, cells_rect(w, c->row, c->col, c->col + 2));
}

static void paint(atom_widget *w)
{
	struct grid *p = w->priv;
	size_t count = (size_t)p->rows * (size_t)p->cols;
	for (size_t i = 0; i < count; i++)
		blank(&p->cells[i], plain);
	p->cursor = (struct place){ -1, -1, ATOM_GRID_CURSOR_BAR };
	p->painting = true;
	if (count > 0)
		p->model.paint(w, p->rows, p->cols, p->model.data);
	p->painting = false;
}

/* Keep what is on the screen, to compare the next paint with. */
static void turn(struct grid *p)
{
	struct cell *cells = p->shown;
	p->shown = p->cells;
	p->cells = cells;
	p->shown_cursor = p->cursor;
}

void atom_grid_refresh(atom_widget *w)
{
	struct grid *p = get(w);
	if (p == NULL || p->painting || p->rows == 0)
		return;
	paint(w);
	for (int row = 0; row < p->rows; row++) {
		int from = 0, to = p->cols;
		while (from < to && same_cell(at(p->cells, p, row, from),
		    at(p->shown, p, row, from)))
			from++;
		while (to > from && same_cell(at(p->cells, p, row, to - 1),
		    at(p->shown, p, row, to - 1)))
			to--;
		if (from < to)
			atom__damage_area(w, cells_rect(w, row, from, to));
	}
	if (p->cursor.row != p->shown_cursor.row || p->cursor.col != p->shown_cursor.col ||
	    p->cursor.shape != p->shown_cursor.shape) {
		damage_cursor(w, &p->shown_cursor);
		damage_cursor(w, &p->cursor);
	}
	turn(p);
}

/* ---- Layout --------------------------------------------------------------- */

static void measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	(void)for_size;
	*min = atom__px(w, 80);
	*nat = atom__px(w, axis == ATOM_HORIZONTAL ? 640 : 400);
}

static void place_bar(atom_widget *w)
{
	struct grid *p = w->priv;
	atom__scroll_configure(w, &p->scroll, false, p->model.scroll != NULL,
		w->geom.w, (int64_t)p->last * p->cell_h + w->geom.h);
	p->scroll.offset[1] = (int64_t)(p->first < p->last ? p->first : p->last) *
		p->cell_h;
}

static void allocate(atom_widget *w)
{
	struct grid *p = w->priv;
	struct atom_font *f = font(w, 0);
	const struct atom_glyph *g = f != NULL ? atom_font_glyph(f, 'M', 0) : NULL;
	if (g == NULL)
		return;
	p->cell_w = max_int(1, (g->adv64 + 32) / 64);
	p->cell_h = max_int(1, f->line_h);
	p->ascent = f->ascent;
	place_bar(w);
	int rows = min_int(CELLS_MAX, p->scroll.view.h / p->cell_h);
	int cols = min_int(CELLS_MAX, p->scroll.view.w / p->cell_w);
	if (rows < 1 || cols < 1)
		rows = cols = 0;
	if (rows == p->rows && cols == p->cols)
		return;
	size_t count = (size_t)rows * (size_t)cols;
	struct cell *cells = calloc(count + 1, sizeof(*cells));
	struct cell *shown = calloc(count + 1, sizeof(*shown));
	if (cells == NULL || shown == NULL) {
		free(cells);
		free(shown);
		return;
	}
	free(p->cells);
	free(p->shown);
	p->cells = cells;
	p->shown = shown;
	p->rows = rows;
	p->cols = cols;
	paint(w);
	turn(p);
	atom__damage(w);
}

static void scrolled(atom_widget *w)
{
	struct grid *p = w->priv;
	atom__damage_area(w, p->scroll.track[ATOM_VERTICAL]);
	size_t first = (size_t)((p->scroll.offset[1] + p->cell_h / 2) / p->cell_h);
	if (first == p->first)
		return;
	p->first = first;
	/* The program answers with the line it really shows. While the thumb is
	 * held it stays under the pointer. */
	p->moving = true;
	p->model.scroll(w, first, p->model.data);
	if (!w->dead)
		p->moving = false;
}

void atom_grid_bar_set(atom_widget *w, size_t first, size_t last)
{
	struct grid *p = get(w);
	if (p == NULL || p->model.scroll == NULL)
		return;
	if (last == p->last && first == p->first)
		return;
	bool held = p->moving && p->scroll.drag != 0;
	int64_t offset = p->scroll.offset[1];
	p->first = first;
	p->last = last;
	if (p->cell_h == 0 || w->geom.w == 0)
		return;
	place_bar(w);
	if (held)
		p->scroll.offset[1] = offset;
	atom__damage_area(w, p->scroll.track[ATOM_VERTICAL]);
}

/* ---- Drawing -------------------------------------------------------------- */

static atom_color palette(int n)
{
	static const uint32_t base[16] = {
		0x1a1b26, 0xf7768e, 0x9ece6a, 0xe0af68, 0x7aa2f7, 0xad8ee6, 0x449dab, 0xa9b1d6,
		0x414868, 0xff7a93, 0xb9f27c, 0xff9e64, 0x7da6ff, 0xbb9af7, 0x0db9d7, 0xc0caf5,
	};
	static const unsigned char level[6] = { 0, 95, 135, 175, 215, 255 };
	uint32_t rgb;
	if (n < 16) {
		rgb = base[n];
	} else if (n < 232) {
		n -= 16;
		rgb = (uint32_t)level[n / 36] << 16 | (uint32_t)level[n / 6 % 6] << 8 |
			level[n % 6];
	} else {
		rgb = (uint32_t)(8 + 10 * (n - 232)) * 0x010101u;
	}
	return 0xff000000u | rgb;
}

static atom_color color(int value, atom_color standard)
{
	if (value >= 0x1000000)
		return 0xff000000u | (uint32_t)(value & 0xffffff);
	return value >= 0 && value < 256 ? palette(value) : standard;
}

static void inks(const struct cell *c, atom_color fg, atom_color bg,
	atom_color *ink, atom_color *paper)
{
	*ink = color(c->style.fg, fg);
	*paper = color(c->style.bg, bg);
	if ((c->style.attrs & ATOM_GRID_REVERSE) != 0) {
		atom_color swap = *ink;
		*ink = *paper;
		*paper = swap;
	}
	if ((c->style.attrs & ATOM_GRID_DIM) != 0) {
		uint32_t mixed = 0xff000000u;
		for (int shift = 0; shift < 24; shift += 8)
			mixed |= ((*ink >> shift & 0xff) * 6 + (*paper >> shift & 0xff) * 4) /
				10 << shift;
		*ink = mixed;
	}
}

static void draw_row(atom_widget *w, struct atom_surface *s, int row,
	atom_color fg, atom_color bg)
{
	struct grid *p = w->priv;
	int x = p->scroll.view.x, y = p->scroll.view.y + row * p->cell_h;
	struct atom_rect line = { x, y, p->scroll.view.w, p->cell_h };
	struct atom_rect old = atom_draw_clip(s, atom_rect_intersect(s->clip, line));
	if (atom_rect_empty(s->clip)) {
		atom_draw_clip(s, old);
		return;
	}
	/* Fills first, then the text, so that no fill covers a letter. */
	atom_color ink, paper;
	for (int col = 0; col < p->cols;) {
		inks(at(p->shown, p, row, col), fg, bg, &ink, &paper);
		int from = col;
		atom_color next = paper;
		while (++col < p->cols) {
			inks(at(p->shown, p, row, col), fg, bg, &ink, &next);
			if (next != paper)
				break;
		}
		/* What is left of the row at the right looks like its last cell. */
		int end = col == p->cols ? line.w : col * p->cell_w;
		if (paper != bg)
			atom_draw_fill(s, (struct atom_rect){ x + from * p->cell_w, y,
				end - from * p->cell_w, p->cell_h }, paper);
	}
	const struct place *cur = &p->shown_cursor;
	bool here = cur->row == row && w->focused &&
		(atom__win(w)->keyboard_inside || atom__win(w)->offscreen);
	for (int col = 0; col < p->cols; col++) {
		const struct cell *c = at(p->shown, p, row, col);
		int cx = x + col * p->cell_w, width = max_int(1, c->width) * p->cell_w;
		inks(c, fg, bg, &ink, &paper);
		if (here && cur->col == col && cur->shape == ATOM_GRID_CURSOR_BLOCK) {
			atom_draw_fill(s, (struct atom_rect){ cx, y, width, p->cell_h },
				atom__color(w, "caret"));
			ink = paper;
		}
		if (c->text[0] != '\0') {
			struct atom_font *f = font(w, c->style.attrs);
			if (f != NULL)
				atom_text_draw(s, f, cx, y + p->ascent, c->text,
					strlen(c->text), ink);
		}
		int thin = max_int(1, atom__px(w, 1));
		if ((c->style.attrs & ATOM_GRID_UNDERLINE) != 0 && c->width > 0)
			atom_draw_fill(s, (struct atom_rect){ cx, y + p->ascent + 2 * thin,
				width, thin }, ink);
	}
	if (here && cur->shape == ATOM_GRID_CURSOR_BAR)
		atom_draw_fill(s, (struct atom_rect){ x + cur->col * p->cell_w, y,
			max_int(1, atom__px(w, 2)), p->cell_h }, atom__color(w, "caret"));
	atom_draw_clip(s, old);
}

static void draw(atom_widget *w, struct atom_surface *s)
{
	struct grid *p = w->priv;
	atom_color fg = atom__color(w, "fg"), bg = atom__color(w, "bg");
	/* The strip below the last row has the look of the row above it. */
	atom_color ink, paper = bg;
	if (p->rows > 0)
		inks(at(p->shown, p, p->rows - 1, p->cols - 1), fg, bg, &ink, &paper);
	atom_draw_fill(s, p->scroll.view, bg);
	int used = p->rows * p->cell_h;
	if (paper != bg && used < p->scroll.view.h)
		atom_draw_fill(s, (struct atom_rect){ p->scroll.view.x,
			p->scroll.view.y + used, p->scroll.view.w,
			p->scroll.view.h - used }, paper);
	for (int row = 0; row < p->rows; row++)
		draw_row(w, s, row, fg, bg);
	atom__scroll_draw(w, s);
}

/* ---- Input ---------------------------------------------------------------- */

static bool on_key(atom_widget *w, const struct atom_event *ev)
{
	struct grid *p = w->priv;
	const struct tam_kbd *kbd = &atom__win(w)->kbd;
	if (p->model.key == NULL)
		return false;
	/* A change of layout ends a pending accent, and so does a key that types
	 * no character. Backspace does only that: it takes back the accent. */
	if (p->compose_serial != kbd->serial)
		tam_compose_reset(&p->compose);
	p->compose_serial = kbd->serial;
	bool shortcut = (ev->mods & (ATOM_MOD_CTRL | ATOM_MOD_ALT | ATOM_MOD_META)) != 0;
	bool pending = tam_compose_active(&p->compose);
	if (pending && (shortcut || ev->cp < 32)) {
		tam_compose_reset(&p->compose);
		if (ev->key == ATOM_KEY_BACKSPACE && !shortcut)
			return true;
		pending = false;
	}
	tam_key_event_t key;
	bool press = tam_kbd_event(kbd, ev->key, &key);
	if (!shortcut && ev->cp >= 32 && (pending || !press)) {
		uint32_t cp = ev->cp;
		enum tam_compose_status status = tam_kbd_compose_feed(&p->compose, ev->cp, &cp);
		if (status == TAM_COMPOSE_CANCELLED)
			status = tam_kbd_compose_feed(&p->compose, ev->cp, &cp);
		if (status == TAM_COMPOSE_COMPLETED) {
			key = (tam_key_event_t){ .type = TAM_KEY_CHAR, .codepoint = cp };
			press = true;
		} else if (status != TAM_COMPOSE_IDLE) {
			return true;
		}
	}
	return press && p->model.key(w, &key, p->model.data);
}

static int button_of(uint32_t button)
{
	return button == ATOM_BTN_LEFT ? TAM_MOUSE_LEFT :
		button == ATOM_BTN_RIGHT ? TAM_MOUSE_RIGHT :
		button == ATOM_BTN_MIDDLE ? TAM_MOUSE_MIDDLE : -1;
}

static unsigned key_mods(unsigned mods)
{
	return ((mods & ATOM_MOD_CTRL) != 0 ? TAM_MOD_CTRL : 0) |
		((mods & ATOM_MOD_ALT) != 0 ? TAM_MOD_ALT : 0) |
		((mods & ATOM_MOD_SHIFT) != 0 ? TAM_MOD_SHIFT : 0);
}

static int cell_from(int pixels, int size)
{
	/* Towards the top and left also when it is negative. */
	return (pixels >= 0 ? pixels / size : -((size - 1 - pixels) / size)) + 1;
}

static bool on_button(atom_widget *w, const struct atom_event *ev, int button,
	bool motion)
{
	struct grid *p = w->priv;
	if (p->model.mouse == NULL || button < 0)
		return true;
	const tam_key_event_t mouse = {
		.type = TAM_KEY_MOUSE, .button = button, .mods = key_mods(ev->mods),
		.col = cell_from(ev->x - p->scroll.view.x, p->cell_w),
		.row = cell_from(ev->y - p->scroll.view.y, p->cell_h),
		.motion = motion, .release = ev->type == ATOM_EV_RELEASE,
	};
	p->model.mouse(w, &mouse, p->model.data);
	return true;
}

static bool on_wheel(atom_widget *w, const struct atom_event *ev)
{
	struct grid *p = w->priv;
	if (p->model.wheel == NULL || ev->axis != ATOM_VERTICAL)
		return false;
	if ((ev->delta > 0) != (p->wheel > 0))
		p->wheel = 0;
	p->wheel += ev->delta;
	int lines = (int)(p->wheel / p->cell_h);
	p->wheel -= (double)lines * p->cell_h;
	if (lines != 0)
		p->model.wheel(w, cell_from(ev->y - p->scroll.view.y, p->cell_h),
			cell_from(ev->x - p->scroll.view.x, p->cell_w), lines,
			p->model.data);
	return true;
}

static bool event(atom_widget *w, const struct atom_event *ev)
{
	struct grid *p = w->priv;
	if (p->cell_h == 0)
		return false;
	switch (ev->type) {
	case ATOM_EV_KEY:
		return on_key(w, ev);
	case ATOM_EV_FOCUS_IN:
	case ATOM_EV_FOCUS_OUT:
		tam_compose_reset(&p->compose);
		damage_cursor(w, &p->shown_cursor);
		return false;
	case ATOM_EV_SCROLL:
		return on_wheel(w, ev);
	case ATOM_EV_PRESS:
		if (ev->button == ATOM_BTN_LEFT && p->held == 0 && atom__scroll_event(w, ev))
			return true;
		atom_focus(w);
		if (p->held == 0) /* else a second button during a drag */
			p->held = (unsigned)(button_of(ev->button) + 1);
		return on_button(w, ev, button_of(ev->button), false);
	case ATOM_EV_MOTION: {
		bool was_sticky = p->scroll.sticky;
		if (atom__scroll_event(w, ev))
			return true;
		if (was_sticky && !p->scroll.sticky) {
			place_bar(w);
			atom__damage_area(w, p->scroll.track[ATOM_VERTICAL]);
		}
		return w->pressed && p->held != 0 && on_button(w, ev, (int)p->held - 1, true);
	}
	case ATOM_EV_LEAVE:
		if (p->scroll.sticky && !p->scroll.locked && !w->pressed) {
			atom__scroll_event(w, ev);
			place_bar(w);
			atom__damage_area(w, p->scroll.track[ATOM_VERTICAL]);
		}
		return false;
	case ATOM_EV_RELEASE:
		if (p->scroll.drag != 0) {
			if (p->scroll.locked) {
				p->scroll.anchor = atom__win(w)->pointer_y;
				p->scroll.drag_offset = p->scroll.offset[ATOM_VERTICAL];
				return true;
			}
			p->scroll.drag = 0;
			if (p->scroll.sticky) {
				p->scroll.sticky = false;
				atom__win_sticky_scroll_set(w, false, false);
			}
			place_bar(w); /* the thumb goes to the line that shows */
			atom__damage_area(w, p->scroll.track[ATOM_VERTICAL]);
			return true;
		}
		if (p->held == 0)
			return true; /* pressed on the scrollbar */
		if (button_of(ev->button) == (int)p->held - 1)
			p->held = 0;
		return on_button(w, ev, button_of(ev->button), false);
	default:
		return false;
	}
}

static uint32_t pointer_shape(const atom_widget *w)
{
	const struct grid *p = w->priv;
	return p->model.mouse != NULL ? ATOM_CURSOR_SHAPE_TEXT : ATOM_CURSOR_SHAPE_DEFAULT;
}

/* ---- The clipboard -------------------------------------------------------- */

bool atom_grid_copy(atom_widget *w, const char *text, size_t len)
{
	return get(w) != NULL && text != NULL &&
		atom_wl_window_set_clipboard(&atom__win(w)->wl, text, len);
}

static void paste_end(struct grid *p)
{
	if (p->paste_fd >= 0) {
		atom_loop_unwatch(atom_main_loop(), p->paste_fd);
		close(p->paste_fd);
		p->paste_fd = -1;
	}
	atom_loop_timer_cancel(atom_main_loop(), p->paste_timer);
	p->paste_timer = 0;
	free(p->paste);
	p->paste = NULL;
	p->paste_len = p->paste_cap = 0;
}

static void paste_give(atom_widget *w, bool whole)
{
	struct grid *p = w->priv;
	char *text = p->paste;
	size_t len = p->paste_len;
	p->paste = NULL;
	paste_end(p);
	bool good = whole && len > 0 && tam_utf8_valid(text, len);
	int calls = p->pastes;
	p->pastes = 0;
	while (calls-- > 0 && !w->dead)
		p->model.paste(w, good ? text : NULL, good ? len : 0, p->model.data);
	free(text);
}

static bool paste_late(void *data)
{
	atom_widget *w = data;
	((struct grid *)w->priv)->paste_timer = 0;
	paste_give(w, false);
	return false;
}

static void paste_wait(atom_widget *w)
{
	struct grid *p = w->priv;
	atom_loop_timer_cancel(atom_main_loop(), p->paste_timer);
	p->paste_timer = atom_loop_timer(atom_main_loop(), PASTE_WAIT_MS, paste_late, w);
}

static void paste_ready(int fd, unsigned events, void *data)
{
	(void)events;
	atom_widget *w = data;
	struct grid *p = w->priv;
	for (;;) {
		if (p->paste_len == p->paste_cap) {
			size_t cap = p->paste_cap > 0 ? 2 * p->paste_cap : 16384;
			char *more = cap <= PASTE_MAX ? realloc(p->paste, cap) : NULL;
			if (more == NULL) {
				paste_give(w, false);
				return;
			}
			p->paste = more;
			p->paste_cap = cap;
		}
		ssize_t n = read(fd, p->paste + p->paste_len, p->paste_cap - p->paste_len);
		if (n > 0) {
			p->paste_len += (size_t)n;
			continue;
		}
		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
			paste_wait(w);
			return;
		}
		paste_give(w, n == 0);
		return;
	}
}

void atom_grid_paste(atom_widget *w)
{
	struct grid *p = get(w);
	if (p == NULL || p->model.paste == NULL)
		return;
	if (p->pastes++ > 0)
		return; /* on its way already */
	p->paste_fd = atom_wl_window_paste(&atom__win(w)->wl, false);
	if (p->paste_fd < 0 || atom_loop_watch(atom_main_loop(), p->paste_fd,
	    ATOM_FD_READ, paste_ready, w) != 0)
		paste_give(w, false);
	else
		paste_wait(w);
}

/* ---- The widget ----------------------------------------------------------- */

static void destroy(atom_widget *w)
{
	struct grid *p = w->priv;
	paste_end(p);
	free(p->cells);
	free(p->shown);
}

static bool grid_sticky_key(atom_widget *w, const struct atom_event *ev)
{
	struct grid *p = w->priv;
	struct atom_scroll *s = &p->scroll;
	if (p->cell_h == 0 || !s->sticky || s->drag != ATOM_VERTICAL + 1 ||
	    ev->type != ATOM_EV_KEY || ev->mods != 0)
		return false;
	int64_t max = s->extent[ATOM_VERTICAL] - s->view.h;
	if (max < 0)
		max = 0;
	if (max == 0)
		return false;
	int64_t offset = s->offset[ATOM_VERTICAL];
	switch (ev->key) {
	case ATOM_KEY_UP: offset -= p->cell_h; break;
	case ATOM_KEY_DOWN: offset += p->cell_h; break;
	case ATOM_KEY_PAGEUP: offset -= s->view.h; break;
	case ATOM_KEY_PAGEDOWN: offset += s->view.h; break;
	case ATOM_KEY_HOME: offset = 0; break;
	case ATOM_KEY_END: offset = max; break;
	default: return false;
	}
	offset = offset < 0 ? 0 : offset > max ? max : offset;
	if (offset != s->offset[ATOM_VERTICAL]) {
		s->offset[ATOM_VERTICAL] = offset;
		scrolled(w);
	}
	s->anchor = atom__win(w)->pointer_y;
	s->drag_offset = s->offset[ATOM_VERTICAL];
	return true;
}

static void grid_sticky_release(atom_widget *w, bool by_click)
{
	struct grid *p = w->priv;
	atom__scroll_sticky_release(w, by_click);
	place_bar(w);
	atom__damage_area(w, p->scroll.track[ATOM_VERTICAL]);
}

const struct atom_class atom__grid_class = {
	.name = "grid",
	.measure = measure,
	.allocate = allocate,
	.translate = atom__scroll_translate,
	.draw = draw,
	.event = event,
	.sticky_key = grid_sticky_key,
	.sticky_release = grid_sticky_release,
	.destroy = destroy,
	.cursor = pointer_shape,
	.focusable = true,
	.takes_tab = true,
	.all_buttons = true,
	.all_repeat = true,
};

atom_widget *atom_grid_add(atom_widget *parent,
	const struct atom_grid_model *model)
{
	if (model == NULL || model->paint == NULL)
		return NULL;
	atom_widget *w = atom__new(&atom__grid_class, parent, sizeof(struct grid));
	if (w == NULL)
		return NULL;
	struct grid *p = w->priv;
	p->model = *model;
	p->zoom = 100;
	p->cursor.row = p->shown_cursor.row = -1;
	p->paste_fd = -1;
	p->scroll.policy[ATOM_VERTICAL] = model->scroll != NULL ?
		ATOM_SCROLL_ON : ATOM_SCROLL_OFF;
	p->scroll.scrolled = scrolled;
	w->expand_x = w->expand_y = 1;
	return w;
}

void atom_grid_size_get(const atom_widget *w, int *rows, int *cols)
{
	const struct grid *p = get(w);
	if (rows != NULL)
		*rows = p != NULL ? p->rows : 0;
	if (cols != NULL)
		*cols = p != NULL ? p->cols : 0;
}

void atom_grid_zoom_set(atom_widget *w, int percent)
{
	struct grid *p = get(w);
	percent = percent < 50 ? 50 : percent > 300 ? 300 : percent;
	if (p == NULL || percent == p->zoom)
		return;
	p->zoom = percent;
	atom__relayout(w);
	atom__damage(w);
}

int atom_grid_zoom_get(const atom_widget *w)
{
	const struct grid *p = get(w);
	return p != NULL ? p->zoom : 100;
}

bool atom_grid_cell_get(const atom_widget *w, int row, int col,
	const char **text, struct atom_grid_style *style)
{
	const struct grid *p = get(w);
	bool in = p != NULL && row >= 0 && row < p->rows && col >= 0 && col < p->cols;
	const struct cell *c = in ? at(p->shown, p, row, col) : NULL;
	if (text != NULL)
		*text = !in || c->width == 0 ? "" : c->text[0] != '\0' ? c->text : " ";
	if (style != NULL)
		*style = in ? c->style : plain;
	return in;
}

bool atom_grid_cursor_get(const atom_widget *w, int *row, int *col)
{
	const struct grid *p = get(w);
	if (p == NULL || p->shown_cursor.row < 0)
		return false;
	if (row != NULL)
		*row = p->shown_cursor.row;
	if (col != NULL)
		*col = p->shown_cursor.col;
	return true;
}
