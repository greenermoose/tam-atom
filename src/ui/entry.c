/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <tam_uni.h>

#include "atom/evdev.h"
#include "scroll.h"
#include "win.h"

#define TEXT_LIMIT (64u * 1024u)
#define HISTORY_LIMIT 16
#define PASTE_TIMEOUT_MS 30000

struct snapshot {
	char *text;
	size_t caret, anchor;
};

struct history {
	struct snapshot states[HISTORY_LIMIT];
	size_t count;
};

struct line {
	size_t start, end;
};

struct entry {
	struct atom_scroll scroll;
	struct snapshot edit;
	struct history undo, redo;
	struct tam_compose compose;
	uint32_t compose_serial; /* the layout the pending accent was typed on */
	char *placeholder, *preedit, *projection;
	size_t preedit_cursor;
	struct line *lines;
	size_t count, capacity;
	int line_height, preferred_x;
	bool multiline, editable, secret, selecting, mark, reveal, dirty, from_ime;
	bool preedit_cursor_hidden;
	int paste_fd, paste_timer;
	char *paste;
	size_t paste_len;
};

static const struct atom_class entry_class;
size_t atom__text_fit_row(struct atom_font *f, const char *s, size_t len, int maxw);

bool atom__entry_is(const atom_widget *w)
{
	return w != NULL && w->cls == &entry_class && !w->dead;
}

static const char *value(const struct entry *e)
{
	return e->edit.text != NULL ? e->edit.text : "";
}

static size_t lower(const struct snapshot *s)
{
	return s->caret < s->anchor ? s->caret : s->anchor;
}

static size_t upper(const struct snapshot *s)
{
	return s->caret > s->anchor ? s->caret : s->anchor;
}

static size_t next_cp(const char *s, size_t pos, size_t len)
{
	uint32_t cp;
	return pos < len ? pos + tam_utf8_decode(s + pos, len - pos, &cp) : len;
}

static bool boundary(const char *s, size_t pos, size_t len)
{
	return pos <= len && (pos == len || ((unsigned char)s[pos] & 0xc0) != 0x80);
}

static void wipe_bytes(void *p, size_t n)
{
	if (p == NULL || n == 0)
		return;
	volatile unsigned char *v = p;
	while (n--)
		*v++ = 0;
}

static void wipe_free_str(char *s)
{
	if (s != NULL) {
		wipe_bytes(s, strlen(s));
		free(s);
	}
}

static size_t secret_byte_to_proj(const char *s, size_t byte_pos)
{
	size_t len = strlen(s);
	if (byte_pos > len)
		byte_pos = len;
	size_t cps = 0;
	for (size_t i = 0; i < byte_pos; ) {
		i = next_cp(s, i, byte_pos);
		cps++;
	}
	return cps * 3; /* UTF-8 U+2022 BULLET is 3 bytes */
}

static size_t secret_proj_to_byte(const char *s, size_t proj_pos)
{
	size_t len = strlen(s);
	size_t target_cps = proj_pos / 3;
	size_t pos = 0;
	for (size_t i = 0; i < target_cps && pos < len; i++)
		pos = next_cp(s, pos, len);
	return pos;
}

static void stop_paste(struct entry *e)
{
	if (e->paste_fd >= 0) {
		atom_loop_unwatch(atom_main_loop(), e->paste_fd);
		close(e->paste_fd);
		e->paste_fd = -1;
	}
	atom_loop_timer_cancel(atom_main_loop(), e->paste_timer);
	e->paste_timer = 0;
	if (e->secret && e->paste != NULL)
		wipe_bytes(e->paste, e->paste_len);
	free(e->paste);
	e->paste = NULL;
	e->paste_len = 0;
}

static void invalidate(atom_widget *w, bool reveal)
{
	struct entry *e = w->priv;
	e->reveal |= reveal;
	atom__relayout(w);
}

static void drop_preedit(atom_widget *w)
{
	struct entry *e = w->priv;
	if (e->preedit != NULL) {
		free(e->preedit);
		e->preedit = NULL;
		e->dirty = true;
		invalidate(w, false);
	}
}

static void history_clear(struct history *h, bool wipe)
{
	while (h->count != 0) {
		char *t = h->states[--h->count].text;
		if (wipe)
			wipe_free_str(t);
		else
			free(t);
	}
}

static void history_push(struct history *h, struct snapshot s)
{
	if (h->count == HISTORY_LIMIT) {
		free(h->states[0].text);
		memmove(h->states, h->states + 1, (--h->count) * sizeof(s));
	}
	h->states[h->count++] = s;
}

/* CRLF is one break. Text views keep LF and tabs become spaces. */
static size_t normalize(char *out, const char *s, size_t len, bool multiline)
{
	size_t n = 0;
	for (size_t i = 0; i < len; i++) {
		char c = s[i];
		if (c == '\r') {
			if (i + 1 < len && s[i + 1] == '\n')
				i++;
			c = '\n';
		}
		if (c == '\t' || (!multiline && c == '\n'))
			c = ' ';
		if ((unsigned char)c >= 32 || c == '\n')
			out[n++] = c;
	}
	return n;
}

/* Two retained spans allow IME deletion around a selection to share the
 * same atomic replacement and history entry as its commit. */
static int replace(atom_widget *w, size_t lo, size_t hi,
	size_t keep_lo, size_t keep_hi, const char *s, size_t len, bool record)
{
	struct entry *e = w->priv;
	const char *old = value(e);
	size_t old_len = strlen(old);
	bool backwards = e->edit.caret < e->edit.anchor;
	if (len > TEXT_LIMIT || !tam_utf8_valid(s, len))
		return -1;
	char *result = malloc(old_len - (hi - lo) + (keep_hi - keep_lo) + len + 1);
	if (result == NULL)
		return -1;
	memcpy(result, old, lo);
	memcpy(result + lo, old + keep_lo, keep_hi - keep_lo);
	size_t offset = lo + (keep_hi - keep_lo);
	size_t caret = offset + normalize(result + offset, s, len, e->multiline);
	if (caret + old_len - hi > TEXT_LIMIT) {
		if (e->secret)
			wipe_bytes(result, caret);
		free(result);
		return -1;
	}
	memcpy(result + caret, old + hi, old_len - hi + 1);
	bool changed = strcmp(old, result) != 0;
	stop_paste(e);
	drop_preedit(w);
	e->mark = false;
	e->preferred_x = -1;
	if (e->secret)
		record = false;
	if (!record) {
		history_clear(&e->undo, e->secret);
		history_clear(&e->redo, e->secret);
	}
	if (changed) {
		if (record) {
			history_push(&e->undo, e->edit);
			history_clear(&e->redo, false);
		} else if (e->secret) {
			wipe_free_str(e->edit.text);
		} else {
			free(e->edit.text);
		}
		e->edit.text = result;
	} else {
		if (e->secret)
			wipe_free_str(result);
		else
			free(result);
	}
	size_t anchor = keep_hi != keep_lo ? lo : caret;
	e->edit.caret = backwards ? anchor : caret;
	e->edit.anchor = backwards ? caret : anchor;
	e->dirty = true;
	invalidate(w, true);
	if (changed)
		atom__emit(w, ATOM_CHANGED);
	return 0;
}

static int insert(atom_widget *w, const char *s, size_t len)
{
	struct entry *e = w->priv;
	size_t lo = lower(&e->edit), hi = upper(&e->edit);
	e->from_ime = false;
	return replace(w, lo, hi, lo, lo, s, len, true);
}

int atom_entry_text_set(atom_widget *w, const char *text)
{
	if (!atom__entry_is(w))
		return -1;
	struct entry *e = w->priv;
	e->from_ime = false;
	return replace(w, 0, strlen(value(e)), 0, 0,
		text != NULL ? text : "", text != NULL ? strnlen(text, TEXT_LIMIT + 1) : 0, false);
}

int atom_entry_insert(atom_widget *w, const char *text)
{
	if (!atom__entry_is(w) || text == NULL)
		return -1;
	struct entry *e = w->priv;
	if (!e->editable)
		return -1;
	return insert(w, text, strnlen(text, TEXT_LIMIT + 1));
}

bool atom_entry_selection_get(const atom_widget *w, size_t *start, size_t *end)
{
	size_t lo = 0, hi = 0;
	if (atom__entry_is(w)) {
		const struct entry *e = w->priv;
		lo = lower(&e->edit);
		hi = upper(&e->edit);
	}
	if (start != NULL)
		*start = lo;
	if (end != NULL)
		*end = hi;
	return lo != hi;
}

const char *atom_entry_text_get(const atom_widget *w)
{
	return atom__entry_is(w) ? value(w->priv) : "";
}

void atom_entry_placeholder_set(atom_widget *w, const char *text)
{
	if (!atom__entry_is(w))
		return;
	struct entry *e = w->priv;
	size_t len = text != NULL ? strnlen(text, TEXT_LIMIT + 1) : 0;
	if (len > TEXT_LIMIT || (len != 0 && !tam_utf8_valid(text, len)))
		return;
	char *new_text = len != 0 ? strdup(text) : NULL;
	if (len != 0 && new_text == NULL)
		return;
	free(e->placeholder);
	e->placeholder = new_text;
	atom__damage(w);
}

void atom_entry_editable_set(atom_widget *w, bool editable)
{
	if (!atom__entry_is(w))
		return;
	struct entry *e = w->priv;
	if (e->editable == editable)
		return;
	e->editable = editable;
	atom__entry_blur(w);
	atom__entry_ime_sync(w);
	atom__damage(w);
}

void atom_entry_secret_set(atom_widget *w, bool secret)
{
	if (!atom__entry_is(w))
		return;
	struct entry *e = w->priv;
	if (e->multiline || e->secret == secret)
		return;
	e->secret = secret;
	if (secret) {
		history_clear(&e->undo, true);
		history_clear(&e->redo, true);
		drop_preedit(w);
	}
	e->dirty = true;
	atom__entry_ime_sync(w);
	invalidate(w, true);
}

int atom_clipboard_set(atom_widget *w, const char *text)
{
	if (w == NULL || w->dead || text == NULL)
		return -1;
	size_t n = strnlen(text, TEXT_LIMIT + 1);
	struct atom_win *win = atom__win(w);
	if (win == NULL || n > TEXT_LIMIT || !tam_utf8_valid(text, n) ||
	    !atom_wl_window_set_clipboard(&win->wl, text, n))
		return -1;
	return 0;
}

static struct atom_font *font(const atom_widget *w)
{
	return atom__font(w, ATOM_FONT_SANS,
		atom_theme_metric(atom__theme(), "entry", w->style, NULL, "font"));
}

static int padding(const atom_widget *w)
{
	return atom__metric(w, "padding") + atom__px(w, 1);
}

static void measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	(void)for_size;
	struct entry *e = w->priv;
	struct atom_font *f = font(w);
	int line = f != NULL ? f->line_h : atom__px(w, 18);
	if (axis == ATOM_HORIZONTAL) {
		*min = atom__px(w, 60);
		*nat = atom__px(w, 260);
	} else {
		*min = 2 * padding(w) + line;
		*nat = *min + (e->multiline ? 4 * line : 0);
	}
}

static const char *display_text(const struct entry *e)
{
	return e->projection != NULL ? e->projection : value(e);
}

static size_t display_caret(const struct entry *e)
{
	if (e->secret)
		return secret_byte_to_proj(value(e), e->edit.caret);
	return e->projection != NULL ? lower(&e->edit) + e->preedit_cursor :
		e->edit.caret;
}

static void project(struct entry *e)
{
	free(e->projection);
	e->projection = NULL;
	if (e->secret) {
		const char *s = value(e);
		size_t len = strlen(s);
		size_t cps = 0;
		for (size_t i = 0; i < len; ) {
			i = next_cp(s, i, len);
			cps++;
		}
		e->projection = malloc(cps * 3 + 1);
		if (e->projection != NULL) {
			for (size_t i = 0; i < cps; i++) {
				e->projection[i * 3 + 0] = '\xe2';
				e->projection[i * 3 + 1] = '\x80';
				e->projection[i * 3 + 2] = '\xa2';
			}
			e->projection[cps * 3] = '\0';
		}
		return;
	}
	if (e->preedit == NULL)
		return;
	const char *s = value(e);
	size_t n = strlen(e->preedit), lo = lower(&e->edit), hi = upper(&e->edit);
	e->projection = malloc(lo + n + strlen(s + hi) + 1);
	if (e->projection != NULL) {
		memcpy(e->projection, s, lo);
		memcpy(e->projection + lo, e->preedit, n);
		strcpy(e->projection + lo + n, s + hi);
	}
}

static size_t row_bound(struct atom_font *f, const char *s, size_t len, int width)
{
	size_t fit = atom__text_fit_row(f, s, len, width);
	if (fit == len)
		return fit;
	for (size_t i = fit; i > 0; i--)
		if (s[i - 1] == ' ')
			return i;
	return fit != 0 ? fit : next_cp(s, 0, len);
}

static void wrap(struct entry *e, struct atom_font *f, int width)
{
	const char *s = display_text(e);
	size_t start = 0, len = strlen(s);
	size_t hard_end = e->multiline ? strcspn(s, "\n") : len;
	e->count = 0;
	for (;;) {
		if (e->count == e->capacity) {
			size_t capacity = e->capacity ? 2 * e->capacity : 16;
			void *lines = realloc(e->lines, capacity * sizeof(*e->lines));
			if (lines == NULL)
				return;
			e->lines = lines;
			e->capacity = capacity;
		}
		/* Keep spaces at wrap boundaries so each caret byte has a position. */
		size_t end = e->multiline && f != NULL ?
			start + row_bound(f, s + start, hard_end - start, width) : hard_end;
		e->lines[e->count++] = (struct line){start, end};
		if (end == len)
			break;
		start = end;
		if (end == hard_end) {
			start++;
			hard_end = start + strcspn(s + start, "\n");
		}
	}
}

static size_t row_at(const struct entry *e, size_t pos)
{
	size_t lo = 0, hi = e->count;
	while (lo + 1 < hi) {
		size_t mid = lo + (hi - lo) / 2;
		if (e->lines[mid].start <= pos)
			lo = mid;
		else
			hi = mid;
	}
	return lo;
}

static int pen_x(struct atom_font *f, const char *s, struct line line, size_t pos)
{
	if (pos > line.end)
		pos = line.end;
	return f != NULL ? atom_text_width(f, s + line.start, pos - line.start) : 0;
}

static int rows_y(const atom_widget *w)
{
	const struct entry *e = w->priv;
	int pad = padding(w);
	if (!e->multiline && w->geom.h > e->line_height)
		pad = (w->geom.h - e->line_height) / 2;
	return w->geom.y + pad - (int)e->scroll.offset[1];
}

static int rows_x(const atom_widget *w)
{
	const struct entry *e = w->priv;
	return w->geom.x + padding(w) - (int)e->scroll.offset[0];
}

static void allocate(atom_widget *w)
{
	struct entry *e = w->priv;
	struct atom_font *f = font(w);
	e->line_height = f != NULL && f->line_h > 0 ? f->line_h : 1;
	int pad = padding(w);
	int old_width = e->scroll.view.w, old_height = e->scroll.view.h;
	unsigned old_scale = e->scroll.scale;
	if (e->dirty) {
		project(e);
		e->dirty = false;
	}
	wrap(e, f, w->geom.w - 2 * pad);
	int64_t height = (int64_t)e->count * e->line_height + 2 * pad;
	bool bar = e->multiline && height > w->geom.h;
	if (bar) {
		wrap(e, f, w->geom.w - 2 * pad - atom__scroll_bar(w));
		height = (int64_t)e->count * e->line_height + 2 * pad;
	}
	const char *s = display_text(e);
	int64_t width = !e->multiline && f != NULL ?
		atom_text_width(f, s, strlen(s)) + 2 * pad + atom__px(w, 2) : w->geom.w;
	atom__scroll_configure(w, &e->scroll, false, bar, width, height);
	if ((e->reveal || (w->focused && (old_width != e->scroll.view.w ||
	    old_height != e->scroll.view.h || old_scale != e->scroll.scale))) && e->count != 0) {
		e->reveal = false;
		size_t caret = display_caret(e), row = row_at(e, caret);
		int x = pen_x(f, s, e->lines[row], caret);
		atom__scroll_reveal(w, x, e->multiline ? (int64_t)row * e->line_height : 0,
			2 * pad + atom__px(w, 2), e->line_height + 2 * pad);
	}
}

static void draw(atom_widget *w, struct atom_surface *surface)
{
	struct entry *e = w->priv;
	struct atom_font *f = font(w);
	int radius = atom__metric(w, "radius");
	atom_draw_rrect(surface, w->geom, radius, atom__color(w, "bg"));
	atom_draw_rrect_border(surface, w->geom, radius, atom__px(w, 1),
		atom__color(w, w->focused ? "ring" : "border"));
	atom__scroll_draw(w, surface);
	if (f == NULL || e->count == 0)
		return;
	struct atom_rect view = atom_rect_inset(e->scroll.view, padding(w));
	struct atom_rect old_clip = atom_draw_clip(surface,
		atom_rect_intersect(surface->clip, view));
	const char *s = display_text(e);
	int x = rows_x(w), y0 = rows_y(w);
	bool placeholder = *s == '\0' && e->placeholder != NULL;
	size_t caret = display_caret(e), caret_row = row_at(e, caret);
	size_t first = view.y > y0 ? (size_t)((view.y - y0) / e->line_height) : 0;
	for (size_t i = first; i < e->count; i++) {
		int y = y0 + (int)i * e->line_height;
		if (y >= view.y + view.h)
			break;
		struct line row = e->lines[i];
		size_t lo = lower(&e->edit), hi = upper(&e->edit);
		if (e->secret) {
			lo = secret_byte_to_proj(value(e), lo);
			hi = secret_byte_to_proj(value(e), hi);
		}
		size_t next = i + 1 < e->count ? e->lines[i + 1].start : row.end;
		if ((e->projection == NULL || e->secret) && lo != hi && hi > row.start && lo < next) {
			int left = lo > row.start ? pen_x(f, s, row, lo) : 0;
			int right = pen_x(f, s, row, hi);
			if (hi > row.end)
				right += atom__px(w, 4);
			atom_draw_fill(surface, (struct atom_rect){
				x + left, y, right - left, e->line_height },
				atom__color(w, "selected"));
		}
		if (placeholder)
			atom_text_draw_fit(surface, f, x, y + f->ascent,
				e->placeholder, strlen(e->placeholder), view.w,
				atom__color(w, "placeholder"));
		else
			atom_text_draw(surface, f, x, y + f->ascent,
				s + row.start, row.end - row.start, atom__color(w, "fg"));
		if (w->focused && e->editable && i == caret_row &&
		    !(e->projection != NULL && e->preedit_cursor_hidden) &&
		    (atom__win(w)->keyboard_inside || atom__win(w)->offscreen)) {
			int cx = x + pen_x(f, s, row, caret);
			atom_draw_fill(surface, (struct atom_rect){
				cx, y, atom__px(w, 1), e->line_height }, atom__color(w, "caret"));
		}
	}
	atom_draw_clip(surface, old_clip);
}

static bool paste_timeout(void *data)
{
	stop_paste(((atom_widget *)data)->priv);
	return false;
}

static void paste_ready(int fd, unsigned events, void *data)
{
	(void)events;
	atom_widget *w = data;
	struct entry *e = w->priv;
	if (w->dead || !w->focused) {
		stop_paste(e);
		return;
	}
	char chunk[4096];
	while (e->paste_len <= TEXT_LIMIT) {
		ssize_t n = read(fd, chunk, sizeof(chunk));
		if (n == 0) {
			char *text = e->paste;
			size_t len = e->paste_len;
			e->paste = NULL;
			stop_paste(e);
			if (len != 0)
				insert(w, text, len);
			if (e->secret)
				wipe_bytes(text, len);
			free(text);
			return;
		}
		if (n < 0) {
			if (errno == EINTR)
				continue;
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return;
			break;
		}
		if ((size_t)n > TEXT_LIMIT - e->paste_len)
			break;
		memcpy(e->paste + e->paste_len, chunk, (size_t)n);
		e->paste_len += (size_t)n;
	}
	stop_paste(e);
}

static void paste_start(atom_widget *w, bool primary)
{
	struct entry *e = w->priv;
	stop_paste(e);
	if (!e->editable)
		return;
	e->paste = malloc(TEXT_LIMIT);
	if (e->paste == NULL)
		return;
	e->paste_fd = atom_wl_window_paste(&atom__win(w)->wl, primary);
	if (e->paste_fd >= 0 &&
	    atom_loop_watch(atom_main_loop(), e->paste_fd, ATOM_FD_READ, paste_ready, w) == 0)
		e->paste_timer = atom_loop_timer(atom_main_loop(), PASTE_TIMEOUT_MS, paste_timeout, w);
	if (e->paste_timer == 0)
		stop_paste(e);
}

static void publish_primary(atom_widget *w)
{
	struct entry *e = w->priv;
	if (e->secret)
		return;
	size_t lo = lower(&e->edit), hi = upper(&e->edit);
	if (lo != hi)
		atom_wl_window_set_primary(&atom__win(w)->wl, value(e) + lo, hi - lo);
}

static void move_caret(atom_widget *w, size_t pos, bool extend)
{
	struct entry *e = w->priv;
	stop_paste(e);
	drop_preedit(w);
	e->from_ime = false;
	if (!extend)
		e->edit.anchor = pos;
	e->edit.caret = pos;
	invalidate(w, true);
}

void atom__entry_select_all(atom_widget *w)
{
	struct entry *e = w->priv;
	e->edit.anchor = 0;
	move_caret(w, strlen(value(e)), true);
}

static size_t hit_text(atom_widget *w, size_t row, int x)
{
	struct entry *e = w->priv;
	struct atom_font *f = font(w);
	if (e->count == 0)
		return 0;
	struct line line = e->lines[row];
	if (x <= 0 || f == NULL)
		return e->secret ? secret_proj_to_byte(value(e), line.start) : line.start;
	const char *s = e->secret ? display_text(e) : value(e);
	size_t at = line.start + atom_text_fit(f, s + line.start, line.end - line.start, x);
	size_t next = next_cp(s, at, line.end);
	int a = pen_x(f, s, line, at), b = pen_x(f, s, line, next);
	size_t hit = x - a > b - x ? next : at;
	return e->secret ? secret_proj_to_byte(value(e), hit) : hit;
}

static struct line paragraph(const struct entry *e)
{
	const char *s = value(e);
	size_t start = e->edit.caret;
	while (start > 0 && s[start - 1] != '\n')
		start--;
	return (struct line){start, start + strcspn(s + start, "\n")};
}

static bool word_char(const char *s, size_t pos, size_t len)
{
	uint32_t cp;
	if (pos >= len)
		return false;
	tam_utf8_decode(s + pos, len - pos, &cp);
	return cp >= 128 || (cp >= 'a' && cp <= 'z') ||
		(cp >= 'A' && cp <= 'Z') || (cp >= '0' && cp <= '9') || cp == '_';
}

static size_t word_move(const char *s, size_t p, size_t len, bool right)
{
	if (right) {
		while (word_char(s, p, len))
			p = next_cp(s, p, len);
		while (p < len && !word_char(s, p, len))
			p = next_cp(s, p, len);
	} else {
		while (p > 0 && !word_char(s, tam_utf8_prev(s, p), len))
			p = tam_utf8_prev(s, p);
		while (p > 0 && word_char(s, tam_utf8_prev(s, p), len))
			p = tam_utf8_prev(s, p);
	}
	return p;
}

static void restore(atom_widget *w, bool redo)
{
	struct entry *e = w->priv;
	struct history *from = redo ? &e->redo : &e->undo;
	struct history *to = redo ? &e->undo : &e->redo;
	if (!e->editable || from->count == 0)
		return;
	stop_paste(e);
	drop_preedit(w);
	e->from_ime = false;
	history_push(to, e->edit);
	e->edit = from->states[--from->count];
	e->dirty = true;
	e->mark = false;
	e->preferred_x = -1;
	invalidate(w, true);
	atom__emit(w, ATOM_CHANGED);
}

static void copy_cut(atom_widget *w, bool cut)
{
	struct entry *e = w->priv;
	if (e->secret)
		return;
	if (cut && !e->editable)
		return;
	size_t lo = lower(&e->edit), hi = upper(&e->edit);
	if (lo == hi) {
		struct line line = paragraph(e);
		lo = line.start;
		hi = line.end;
		if (value(e)[hi] == '\n')
			hi++;
	}
	if (lo == hi || !atom_wl_window_set_clipboard(&atom__win(w)->wl,
	    value(e) + lo, hi - lo))
		return;
	if (cut) {
		e->from_ime = false;
		replace(w, lo, hi, lo, lo, "", 0, true);
	}
}

static bool editing_shortcut(atom_widget *w, unsigned key, unsigned mods, bool repeat)
{
	struct entry *e = w->priv;
	if (mods == ATOM_MOD_CTRL) {
		switch (key) {
		case ATOM_KEY_A:
			e->edit.anchor = 0;
			move_caret(w, strlen(value(e)), true);
			publish_primary(w);
			return true;
		case ATOM_KEY_C: case ATOM_KEY_X:
			if (!repeat)
				copy_cut(w, key == ATOM_KEY_X);
			return true;
		case ATOM_KEY_V:
			if (!repeat)
				paste_start(w, false);
			return true;
		case ATOM_KEY_Y: case ATOM_KEY_Z:
			if (!repeat)
				restore(w, key == ATOM_KEY_Y);
			return true;
		}
	}
	if (mods == ATOM_MOD_ALT && key == ATOM_KEY_M) {
		e->mark = !e->mark;
		if (e->mark)
			move_caret(w, e->edit.caret, false);
		return true;
	}
	return false;
}

static bool navigate(atom_widget *w, unsigned key, bool ctrl, bool extend)
{
	struct entry *e = w->priv;
	const char *s = value(e);
	size_t pos = e->edit.caret, len = strlen(s);
	/* Use the committed text's rows for editing commands. */
	if (e->preedit != NULL)
		return false;
	if (e->dirty || e->line_height == 0 || atom__win(w)->need_layout)
		allocate(w);
	size_t row = row_at(e, pos);
	bool vertical = false;
	switch (key) {
	case ATOM_KEY_LEFT: case ATOM_KEY_RIGHT: {
		bool right = key == ATOM_KEY_RIGHT;
		if (!extend && !ctrl && e->edit.caret != e->edit.anchor)
			pos = right ? upper(&e->edit) : lower(&e->edit);
		else if (ctrl)
			pos = word_move(s, pos, len, right);
		else
			pos = right ? next_cp(s, pos, len) : tam_utf8_prev(s, pos);
		break;
	}
	case ATOM_KEY_HOME: case ATOM_KEY_END: {
		struct line line = paragraph(e);
		pos = key == ATOM_KEY_HOME ? (ctrl ? 0 : line.start) :
			(ctrl ? len : line.end);
		break;
	}
	case ATOM_KEY_UP: case ATOM_KEY_DOWN: case ATOM_KEY_PAGEUP: case ATOM_KEY_PAGEDOWN: {
		if (!e->multiline || ctrl || e->count == 0)
			return false;
		int page = e->scroll.view.h / e->line_height;
		if (page < 1)
			page = 1;
		int target = (int)row;
		switch (key) {
		case ATOM_KEY_UP: target--; break;
		case ATOM_KEY_DOWN: target++; break;
		case ATOM_KEY_PAGEUP: target -= page; break;
		default: target += page; break;
		}
		if (e->preferred_x < 0)
			e->preferred_x = pen_x(font(w), s, e->lines[row], pos);
		pos = target < 0 ? 0 : (size_t)target >= e->count ? len :
			hit_text(w, (size_t)target, e->preferred_x);
		if (target >= 0 && (size_t)target + 1 < e->count &&
		    pos == e->lines[target + 1].start)
			pos = tam_utf8_prev(s, pos);
		vertical = true;
		break;
	}
	default:
		return false;
	}
	if (!vertical)
		e->preferred_x = -1;
	move_caret(w, pos, extend);
	if (extend)
		publish_primary(w);
	return true;
}

static bool key_event(atom_widget *w, const struct atom_event *ev)
{
	struct entry *e = w->priv;
	unsigned key = ev->key, mods = ev->mods;
	/* So does a change of layout or group. */
	uint32_t serial = atom__win(w)->kbd.serial;
	if (e->compose_serial != serial)
		tam_compose_reset(&e->compose);
	e->compose_serial = serial;
	/* A key that types no character ends a pending sequence. Backspace does
	 * only that: it takes back the accent instead of a character. */
	bool shortcut = (mods & (ATOM_MOD_CTRL | ATOM_MOD_ALT | ATOM_MOD_META)) != 0;
	if (tam_compose_active(&e->compose) && (shortcut || ev->cp < 32)) {
		tam_compose_reset(&e->compose);
		if (key == ATOM_KEY_BACKSPACE && !shortcut)
			return true;
	}
	if (mods & ATOM_MOD_META)
		return false;
	if (editing_shortcut(w, key, mods, ev->repeat))
		return true;
	bool extend = (mods & ATOM_MOD_SHIFT) != 0 || e->mark;
	bool ctrl = (mods & ATOM_MOD_CTRL) != 0;
	if (mods == ATOM_MOD_ALT || mods == (ATOM_MOD_ALT | ATOM_MOD_SHIFT)) {
		switch (key) {
		case ATOM_KEY_COMMA: key = mods & ATOM_MOD_SHIFT ? ATOM_KEY_HOME : ATOM_KEY_LEFT; break;
		case ATOM_KEY_DOT: key = mods & ATOM_MOD_SHIFT ? ATOM_KEY_END : ATOM_KEY_RIGHT; break;
		case ATOM_KEY_D: key = ATOM_KEY_DELETE; break;
		case ATOM_KEY_BACKSPACE: break;
		case ATOM_KEY_ENTER: case ATOM_KEY_KPENTER: break;
		default: return false;
		}
		ctrl = true;
		extend = e->mark;
	} else if (mods & ATOM_MOD_ALT) {
		return false;
	}
	if (navigate(w, key, ctrl, extend))
		return true;
	if (key == ATOM_KEY_ENTER || key == ATOM_KEY_KPENTER) {
		if (e->editable && e->multiline && (!(mods & ATOM_MOD_CTRL) && !ev->repeat))
			insert(w, "\n", 1);
		else if (e->editable && !e->multiline && mods == 0 && !ev->repeat)
			atom__emit(w, ATOM_ACTIVATED);
		return true;
	}
	if (key == ATOM_KEY_BACKSPACE || key == ATOM_KEY_DELETE) {
		if (!e->editable)
			return true;
		size_t lo = lower(&e->edit), hi = upper(&e->edit);
		const char *s = value(e);
		if (lo == hi) {
			if (key == ATOM_KEY_BACKSPACE)
				lo = ctrl ? word_move(s, lo, strlen(s), false) : tam_utf8_prev(s, lo);
			else
				hi = ctrl ? word_move(s, hi, strlen(s), true) : next_cp(s, hi, strlen(s));
		}
		e->from_ime = false;
		replace(w, lo, hi, lo, lo, "", 0, true);
		return true;
	}
	if (!e->editable || ctrl || ev->cp < 32)
		return false;
	uint32_t cp = ev->cp;
	enum tam_compose_status status = tam_kbd_compose_feed(&e->compose, ev->cp, &cp);
	/* No rule accepts this key. Take it as if no sequence had been pending:
	 * a dead key starts a new one, and anything else is typed. */
	if (status == TAM_COMPOSE_CANCELLED)
		status = tam_kbd_compose_feed(&e->compose, ev->cp, &cp);
	if (status == TAM_COMPOSE_IDLE)
		cp = ev->cp;
	if (status == TAM_COMPOSE_IDLE || status == TAM_COMPOSE_COMPLETED) {
		char utf8[4];
		size_t n = tam_utf8_encode(cp, utf8);
		insert(w, utf8, n);
	}
	return true;
}

static bool event(atom_widget *w, const struct atom_event *ev)
{
	struct entry *e = w->priv;
	switch (ev->type) {
	case ATOM_EV_KEY:
		return key_event(w, ev);
	case ATOM_EV_FOCUS_IN:
		invalidate(w, true);
		return true;
	case ATOM_EV_FOCUS_OUT:
		atom__entry_blur(w);
		return true;
	default:
		break;
	}
	if (e->multiline && ev->button != ATOM_BTN_MIDDLE && atom__scroll_event(w, ev)) {
		atom__entry_ime_sync(w);
		return true;
	}
	if (ev->type == ATOM_EV_RELEASE) {
		bool was_selecting = e->selecting;
		e->selecting = false;
		if (was_selecting)
			publish_primary(w);
		return was_selecting;
	}
	if (ev->type != ATOM_EV_PRESS && !(ev->type == ATOM_EV_MOTION && e->selecting))
		return false;
	if (e->preedit != NULL || e->dirty || e->line_height == 0) {
		drop_preedit(w);
		allocate(w);
	}
	int row = (ev->y - rows_y(w)) / e->line_height;
	if (row < 0)
		row = 0;
	if (e->count != 0 && (size_t)row >= e->count)
		row = (int)e->count - 1;
	size_t pos = hit_text(w, (size_t)row, ev->x - rows_x(w));
	if (ev->type == ATOM_EV_PRESS) {
		atom_focus(w);
		e->mark = false;
		e->selecting = ev->button == ATOM_BTN_LEFT;
		if (ev->button == ATOM_BTN_MIDDLE && e->edit.caret != e->edit.anchor &&
		    pos >= lower(&e->edit) && pos <= upper(&e->edit)) {
			paste_start(w, true);
			return true;
		}
	}
	e->preferred_x = -1;
	move_caret(w, pos, ev->type == ATOM_EV_MOTION ||
		(ev->button == ATOM_BTN_LEFT && (ev->mods & ATOM_MOD_SHIFT) != 0));
	if (ev->button == ATOM_BTN_MIDDLE)
		paste_start(w, true);
	return true;
}

void atom__entry_blur(atom_widget *w)
{
	if (!atom__entry_is(w))
		return;
	struct entry *e = w->priv;
	stop_paste(e);
	drop_preedit(w);
	tam_compose_reset(&e->compose);
	e->mark = e->selecting = false;
	atom__damage(w);
}

void atom__entry_ime_sync(atom_widget *w)
{
	if (!atom__entry_is(w))
		return;
	struct atom_win *win = atom__win(w);
	struct entry *e = w->priv;
	if (!w->focused || !win->keyboard_inside || !e->editable || e->secret) {
		if (w->focused)
			atom_wl_window_text_input_disable(&win->wl);
		return;
	}
	if (e->count == 0 || win->need_layout)
		return;
	const char *text = value(e);
	size_t len = strlen(text), lo = lower(&e->edit), hi = upper(&e->edit);
	/* For a selection too large for the protocol, send the cursor
	 * without a selection and keep the real selection in the widget. */
	if (hi - lo > 4000)
		lo = hi = e->edit.caret;
	size_t spare = 4000 - (hi - lo), start = lo > spare / 2 ? lo - spare / 2 : 0;
	while (!boundary(text, start, len))
		start++;
	size_t end = len - start > 4000 ? start + 4000 : len;
	while (!boundary(text, end, len))
		end--;
	char surrounding[4001];
	memcpy(surrounding, text + start, end - start);
	surrounding[end - start] = '\0';
	size_t caret = display_caret(e), row = row_at(e, caret);
	int x = rows_x(w) + pen_x(font(w), display_text(e), e->lines[row], caret);
	int y = rows_y(w) + (int)row * e->line_height;
	struct atom_rect view = e->scroll.view;
	if (atom_rect_empty(view))
		return;
	if (x < view.x)
		x = view.x;
	if (y < view.y)
		y = view.y;
	if (x >= view.x + view.w)
		x = view.x + view.w - 1;
	if (y >= view.y + view.h)
		y = view.y + view.h - 1;
	unsigned scale = win->scale120;
	if (scale == 0)
		return;
	struct atom_wl_rect r = { (int)((int64_t)x * 120 / scale),
		(int)((int64_t)y * 120 / scale), 1,
		(int)(((int64_t)e->line_height * 120 + scale - 1) / scale) };
	atom_wl_window_text_input_state(&win->wl, surrounding,
		(int32_t)(e->edit.caret - start),
		(int32_t)((hi == lo ? e->edit.caret : e->edit.anchor) - start),
		r, e->from_ime);
	if (win->wl.dpy == NULL || !win->wl.dpy->ti_wait_for_done)
		e->from_ime = false;
}

void atom__entry_ime_batch(atom_widget *w, unsigned before, unsigned after,
	const char *commit, const char *preedit, int32_t cursor)
{
	if (!atom__entry_is(w) || !w->focused)
		return;
	struct entry *e = w->priv;
	if (!e->editable || e->secret)
		return;
	drop_preedit(w);
	const char *s = value(e);
	size_t lo = lower(&e->edit), hi = upper(&e->edit), len = strlen(s);
	bool deletion = (before || after) && before <= lo && after <= len - hi &&
		boundary(s, lo - before, len) && boundary(s, hi + after, len);
	if (commit != NULL || deletion) {
		size_t start = deletion ? lo - before : lo;
		size_t end = deletion ? hi + after : hi;
		e->from_ime = true;
		replace(w, start, end, lo, commit == NULL ? hi : lo,
			commit != NULL ? commit : "", commit != NULL ? strlen(commit) : 0, true);
	}
	if (!w->dead && w->focused && e->editable && preedit != NULL) {
		size_t n = strlen(preedit);
		if (n != 0 && n <= TEXT_LIMIT && tam_utf8_valid(preedit, n)) {
			e->preedit = malloc(n + 1);
			if (e->preedit != NULL) {
				size_t size = normalize(e->preedit, preedit, n, e->multiline);
				e->preedit[size] = '\0';
				e->preedit_cursor_hidden = cursor == -1;
				e->preedit_cursor = cursor >= 0 && boundary(e->preedit, (size_t)cursor, size) ?
					(size_t)cursor : size;
				e->dirty = true;
				invalidate(w, true);
			}
		}
	}
}

static void destroy(atom_widget *w)
{
	struct entry *e = w->priv;
	stop_paste(e);
	if (e->secret)
		wipe_free_str(e->edit.text);
	else
		free(e->edit.text);
	free(e->placeholder);
	if (e->secret)
		wipe_free_str(e->preedit);
	else
		free(e->preedit);
	free(e->projection);
	free(e->lines);
	history_clear(&e->undo, e->secret);
	history_clear(&e->redo, e->secret);
}

static bool entry_sticky_key(atom_widget *w, const struct atom_event *ev)
{
	struct entry *e = w->priv;
	if (!e->multiline || !atom__scroll_sticky_key(w, ev))
		return false;
	atom__entry_ime_sync(w);
	return true;
}

static const struct atom_class entry_class = {
	.name = "entry",
	.measure = measure,
	.allocate = allocate,
	.translate = atom__scroll_translate,
	.draw = draw,
	.event = event,
	.sticky_key = entry_sticky_key,
	.sticky_release = atom__scroll_sticky_release,
	.destroy = destroy,
	.input_self = true,
	.focusable = true,
};

static atom_widget *add(atom_widget *parent, bool multiline)
{
	atom_widget *w = atom__new(&entry_class, parent, sizeof(struct entry));
	if (w != NULL) {
		struct entry *e = w->priv;
		e->multiline = multiline;
		e->scroll.policy[0] = multiline ? ATOM_SCROLL_OFF : ATOM_SCROLL_AUTO;
		e->scroll.policy[1] = multiline ? ATOM_SCROLL_AUTO : ATOM_SCROLL_OFF;
		e->editable = true;
		e->paste_fd = -1;
		e->preferred_x = -1;
	}
	return w;
}

atom_widget *atom_entry_add(atom_widget *parent)
{
	return add(parent, false);
}

atom_widget *atom_text_view_add(atom_widget *parent)
{
	return add(parent, true);
}
