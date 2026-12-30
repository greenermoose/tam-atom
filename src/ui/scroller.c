/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <math.h>
#include <limits.h>

#include "scroll.h"
#include "win.h"

struct scroller {
	struct atom_scroll scroll; /* first, as in the list */
	int placed_x, placed_y;
	bool pending;
	struct atom_rect region;
};

static int max_int(int a, int b) { return a > b ? a : b; }
static int min_int(int a, int b) { return a < b ? a : b; }

static int length(struct atom_rect r, enum atom_orient axis)
{
	return axis == ATOM_HORIZONTAL ? r.w : r.h;
}

static int start(struct atom_rect r, enum atom_orient axis)
{
	return axis == ATOM_HORIZONTAL ? r.x : r.y;
}

static int64_t limit(const struct atom_scroll *s, enum atom_orient axis)
{
	int64_t extra = s->extent[axis] - length(s->view, axis);
	return s->policy[axis] != ATOM_SCROLL_OFF && extra > 0 ? extra : 0;
}

static int64_t clamp_offset(const struct atom_scroll *s, enum atom_orient axis,
	int64_t offset)
{
	int64_t max = limit(s, axis);
	return offset < 0 ? 0 : offset > max ? max : offset;
}

int atom__scroll_bar(const atom_widget *w)
{
	return max_int(1, atom__metric(w, "bar"));
}

static bool within_track_cross(struct atom_rect r, enum atom_orient axis,
	int x, int y)
{
	return axis == ATOM_HORIZONTAL ?
		(y >= r.y && y < r.y + r.h) : (x >= r.x && x < r.x + r.w);
}

static void scroll_set_sticky(atom_widget *w, struct atom_scroll *s,
	enum atom_orient axis, int point, bool locked)
{
	s->drag = (int)axis + 1;
	s->sticky = true;
	s->locked = locked;
	s->anchor = point;
	s->drag_offset = s->offset[axis];
	atom__win_sticky_scroll_set(w, true, locked);
	atom__damage_area(w, s->track[axis]);
}

static void scroll_release_sticky(atom_widget *w, struct atom_scroll *s)
{
	if (!s->sticky && !s->locked)
		return;
	int axis = s->drag - 1;
	s->drag = 0;
	s->sticky = false;
	s->locked = false;
	atom__win_sticky_scroll_set(w, false, false);
	if (axis == 0 || axis == 1)
		atom__damage_area(w, s->track[axis]);
}

static void scroll_clear_drag(atom_widget *w, struct atom_scroll *s)
{
	if (s->sticky) {
		scroll_release_sticky(w, s);
		return;
	}
	s->drag = 0;
}

void atom__scroll_configure(atom_widget *w, struct atom_scroll *s,
	bool horizontal, bool vertical, int64_t width, int64_t height)
{
	struct atom_rect g = w->geom;
	int bar = atom__scroll_bar(w);
	int vbar = vertical ? min_int(bar, g.w) : 0;
	int hbar = horizontal ? min_int(bar, g.h) : 0;
	s->view = (struct atom_rect){ g.x, g.y, g.w - vbar, g.h - hbar };
	s->track[ATOM_HORIZONTAL] = (struct atom_rect){
		g.x, g.y + s->view.h, s->view.w, hbar };
	s->track[ATOM_VERTICAL] = (struct atom_rect){
		g.x + s->view.w, g.y, vbar, s->view.h };
	s->extent[ATOM_HORIZONTAL] = width;
	s->extent[ATOM_VERTICAL] = height;
	unsigned scale = atom__win(w)->scale120;
	for (int i = 0; i < 2; i++) {
		if (s->scale != 0 && s->scale != scale) {
			s->offset[i] = (int64_t)round((double)s->offset[i] * scale / s->scale);
			s->fraction[i] = 0;
			scroll_clear_drag(w, s);
		}
		s->offset[i] = clamp_offset(s, i, s->offset[i]);
	}
	if (s->sticky && s->drag != 0 && limit(s, (enum atom_orient)(s->drag - 1)) == 0)
		scroll_release_sticky(w, s);
	s->scale = scale;
}

struct atom_rect atom__scroll_clip(const atom_widget *w)
{
	const struct atom_scroll *s = w->priv;
	return s->view;
}

void atom__scroll_translate(atom_widget *w, int dx, int dy)
{
	struct atom_scroll *s = w->priv;
	s->view.x += dx;
	s->view.y += dy;
	for (int i = 0; i < 2; i++) {
		s->track[i].x += dx;
		s->track[i].y += dy;
	}
}

static struct atom_rect thumb(const struct atom_scroll *s, enum atom_orient axis)
{
	struct atom_rect r = s->track[axis];
	int n = length(r, axis);
	int64_t max = limit(s, axis);
	if (max == 0 || n == 0)
		return r;
	int minimum = axis == ATOM_HORIZONTAL ? r.h : r.w;
	int size = min_int(n, max_int(minimum,
		(int)((double)n * length(s->view, axis) / s->extent[axis])));
	int offset = (int)round((double)(n - size) * s->offset[axis] / max);
	if (axis == ATOM_HORIZONTAL) {
		r.x += offset;
		r.w = size;
	} else {
		r.y += offset;
		r.h = size;
	}
	return r;
}

void atom__scroll_draw(atom_widget *w, struct atom_surface *surface)
{
	struct atom_scroll *s = w->priv;
	for (int i = 0; i < 2; i++) {
		if (atom_rect_empty(s->track[i]))
			continue;
		atom_draw_fill(surface, s->track[i], atom__color(w, "track"));
		if (limit(s, i) > 0)
			atom_draw_rrect(surface, thumb(s, i), atom__px(w, 3),
				atom__color(w, s->drag == i + 1 && (w->pressed || s->sticky) ?
					"drag-thumb" : "thumb"));
	}
}

static void update(atom_widget *w, struct atom_scroll *s)
{
	struct atom_win *win = atom__win(w);
	if (win->need_layout)
		return;
	s->scrolled(w);
}

static bool move(atom_widget *w, enum atom_orient axis, int64_t offset)
{
	struct atom_scroll *s = w->priv;
	offset = clamp_offset(s, axis, offset);
	if (offset == s->offset[axis])
		return false;
	s->offset[axis] = offset;
	update(w, s);
	return true;
}

static int64_t reveal_axis(const struct atom_scroll *s, enum atom_orient axis,
	int64_t pos, int64_t len)
{
	int64_t offset = s->offset[axis];
	int view = length(s->view, axis);
	if (pos < offset || len > view)
		offset = pos;
	else if (pos + len > offset + view)
		offset = pos + len - view;
	return clamp_offset(s, axis, offset);
}

void atom__scroll_reveal(atom_widget *w, int64_t x, int64_t y,
	int64_t width, int64_t height)
{
	struct atom_scroll *s = w->priv;
	int64_t dest_x = reveal_axis(s, ATOM_HORIZONTAL, x, width);
	int64_t dest_y = reveal_axis(s, ATOM_VERTICAL, y, height);
	if (dest_x == s->offset[0] && dest_y == s->offset[1])
		return;
	scroll_release_sticky(w, s);
	s->offset[0] = dest_x;
	s->offset[1] = dest_y;
	update(w, s);
}

void atom__scroll_reveal_focus(atom_widget *w)
{
	struct atom_rect target = w->geom;
	for (atom_widget *p = w->parent; p != NULL; p = p->parent) {
		if (p->cls != &atom__scroller_class)
			continue;
		const struct atom_scroll *s = p->priv;
		int64_t x = (int64_t)target.x - s->view.x + s->offset[0];
		int64_t y = (int64_t)target.y - s->view.y + s->offset[1];
		atom__scroll_reveal(p, x, y, target.w, target.h);
		target.x = (int)(x + s->view.x - s->offset[0]);
		target.y = (int)(y + s->view.y - s->offset[1]);
		target = atom_rect_intersect(target, s->view);
		if (atom_rect_empty(target))
			target = s->view;
	}
}

static bool scroll_delta(atom_widget *w, const struct atom_event *ev)
{
	struct atom_scroll *s = w->priv;
	enum atom_orient axis = ev->axis;
	int64_t offset = s->offset[axis];
	if (ev->delta == 0 || (ev->delta < 0 ? offset == 0 :
	    offset >= limit(s, axis))) {
		s->fraction[axis] = 0;
		return false;
	}
	double delta = ev->delta + s->fraction[axis];
	int64_t pixels = (int64_t)delta;
	s->fraction[axis] = delta - (double)pixels;
	move(w, axis, offset + pixels);
	return true;
}

static void scroll_drag_to(atom_widget *w, struct atom_scroll *s,
	enum atom_orient axis, int point)
{
	int travel = length(s->track[axis], axis) - length(thumb(s, axis), axis);
	if (travel <= 0)
		return;
	double delta = ((double)point - s->anchor) * limit(s, axis) / travel;
	double target = s->drag_offset + delta;
	move(w, axis, target < 0 ? 0 : target > limit(s, axis) ?
		limit(s, axis) : (int64_t)round(target));
}

bool atom__scroll_sticky_key(atom_widget *w, const struct atom_event *ev)
{
	struct atom_scroll *s = w->priv;
	if (!s->sticky || s->drag == 0 || ev->type != ATOM_EV_KEY || ev->mods != 0)
		return false;
	enum atom_orient axis = (enum atom_orient)(s->drag - 1);
	if (limit(s, axis) == 0)
		return false;
	int step = atom__px(w, 32);
	int64_t offset = s->offset[axis];
	if (axis == ATOM_VERTICAL) {
		switch (ev->key) {
		case ATOM_KEY_UP: offset -= step; break;
		case ATOM_KEY_DOWN: offset += step; break;
		case ATOM_KEY_PAGEUP: offset -= s->view.h; break;
		case ATOM_KEY_PAGEDOWN: offset += s->view.h; break;
		case ATOM_KEY_HOME: offset = 0; break;
		case ATOM_KEY_END: offset = limit(s, axis); break;
		default: return false;
		}
	} else {
		switch (ev->key) {
		case ATOM_KEY_LEFT: offset -= step; break;
		case ATOM_KEY_RIGHT: offset += step; break;
		case ATOM_KEY_HOME: offset = 0; break;
		case ATOM_KEY_END: offset = limit(s, axis); break;
		default: return false;
		}
	}
	move(w, axis, offset);
	struct atom_win *win = atom__win(w);
	s->anchor = axis == ATOM_HORIZONTAL ? win->pointer_x : win->pointer_y;
	s->drag_offset = s->offset[axis];
	return true;
}

static bool over_any_thumb(const struct atom_scroll *s, int x, int y)
{
	for (int i = 0; i < 2; i++)
		if (!atom_rect_empty(s->track[i]) && limit(s, (enum atom_orient)i) > 0 &&
		    atom_rect_contains(thumb(s, (enum atom_orient)i), x, y))
			return true;
	return false;
}

void atom__scroll_sticky_release(atom_widget *w, bool by_click)
{
	struct atom_scroll *s = w->priv;
	struct atom_win *win = atom__win(w);
	int axis = s->drag - 1;
	if (by_click && win != NULL && (axis == 0 || axis == 1) &&
	    atom_rect_contains(thumb(s, (enum atom_orient)axis),
		win->pointer_x, win->pointer_y))
		s->skip_hover_latch = true;
	scroll_release_sticky(w, s);
}

bool atom__scroll_event(atom_widget *w, const struct atom_event *ev)
{
	struct atom_scroll *s = w->priv;
	if (ev->type == ATOM_EV_SCROLL) {
		bool moved = scroll_delta(w, ev);
		if (moved) {
			if (s->locked) {
				enum atom_orient axis = (enum atom_orient)(s->drag - 1);
				struct atom_win *win = atom__win(w);
				s->anchor = axis == ATOM_HORIZONTAL ?
					win->pointer_x : win->pointer_y;
				s->drag_offset = s->offset[axis];
			} else {
				scroll_release_sticky(w, s);
			}
		}
		return moved;
	}
	if (ev->type == ATOM_EV_LEAVE) {
		s->skip_hover_latch = false;
		if (s->sticky && !s->locked && !w->pressed)
			scroll_release_sticky(w, s);
		return false;
	}
	if (ev->type == ATOM_EV_PRESS) {
		scroll_clear_drag(w, s);
		s->skip_hover_latch = false;
		for (int i = 0; i < 2; i++) {
			if (!atom_rect_contains(s->track[i], ev->x, ev->y))
				continue;
			struct atom_rect t = thumb(s, i);
			int point = i == ATOM_HORIZONTAL ? ev->x : ev->y;
			if (limit(s, i) > 0 && atom_rect_contains(t, ev->x, ev->y)) {
				scroll_set_sticky(w, s, (enum atom_orient)i, point, true);
			} else {
				int page = length(s->view, i);
				move(w, i, s->offset[i] + (point < start(t, i) ? -page : page));
			}
			return true;
		}
	}
	if (ev->type == ATOM_EV_MOTION) {
		if (s->drag != 0 && s->sticky && !w->pressed) {
			enum atom_orient axis = (enum atom_orient)(s->drag - 1);
			if (limit(s, axis) == 0 ||
			    (!s->locked && !within_track_cross(s->track[axis], axis, ev->x, ev->y))) {
				scroll_release_sticky(w, s);
			} else {
				scroll_drag_to(w, s, axis,
					axis == ATOM_HORIZONTAL ? ev->x : ev->y);
				return true;
			}
		}
		if (s->drag != 0 && w->pressed) {
			enum atom_orient axis = (enum atom_orient)(s->drag - 1);
			scroll_drag_to(w, s, axis,
				axis == ATOM_HORIZONTAL ? ev->x : ev->y);
			return true;
		}
		if (s->skip_hover_latch && !over_any_thumb(s, ev->x, ev->y))
			s->skip_hover_latch = false;
		if (!w->pressed && ev->inside && s->drag == 0 && !s->skip_hover_latch) {
			for (int i = 0; i < 2; i++) {
				if (atom_rect_empty(s->track[i]) || limit(s, i) == 0)
					continue;
				if (atom_rect_contains(thumb(s, i), ev->x, ev->y)) {
					scroll_set_sticky(w, s, (enum atom_orient)i,
						i == ATOM_HORIZONTAL ? ev->x : ev->y, false);
					return true;
				}
			}
		}
		return false;
	}
	if (ev->type == ATOM_EV_RELEASE && s->drag != 0) {
		int axis = s->drag - 1;
		if (s->locked) {
			struct atom_win *win = atom__win(w);
			s->anchor = axis == ATOM_HORIZONTAL ? win->pointer_x : win->pointer_y;
			s->drag_offset = s->offset[axis];
			return true;
		}
		s->drag = 0;
		if (s->sticky) {
			s->sticky = false;
			atom__win_sticky_scroll_set(w, false, false);
		}
		atom__damage_area(w, s->track[axis]);
		return true;
	}
	return false;
}

static void measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	struct scroller *p = w->priv;
	enum atom_orient other = axis == ATOM_HORIZONTAL ? ATOM_VERTICAL : ATOM_HORIZONTAL;
	int gutter = p->scroll.policy[other] == ATOM_SCROLL_ON ? atom__scroll_bar(w) : 0;
	int lo = 0, hi = 0;
	if (w->first != NULL)
		atom__measure(w->first, axis, for_size < 0 ? -1 :
			max_int(0, for_size - gutter), &lo, &hi);
	struct atom_win *win = atom__win(w);
	if (p->scroll.policy[axis] != ATOM_SCROLL_OFF) {
		lo = min_int(lo, atom__px(w, 32));
		if (win == NULL || !win->measuring_fit)
			hi = min_int(hi, atom__px(w, 320));
	}
	*min = lo + gutter;
	*nat = hi + gutter;
}

static void scroll_content(atom_widget *w)
{
	struct scroller *p = w->priv;
	int x = (int)p->scroll.offset[0], y = (int)p->scroll.offset[1];
	if (w->first != NULL)
		atom__translate(w->first, p->placed_x - x, p->placed_y - y);
	p->placed_x = x;
	p->placed_y = y;
}

/* A scroller paints nothing behind its content, so moved pixels are right
 * only over what one of its ancestors paints evenly. True when that reaches
 * an opaque colour; corners gets the rounded card corners inside view, up to
 * CORNERS_MAX of them. */
#define CORNERS_MAX 4

static bool plain_behind(const atom_widget *w, struct atom_rect view,
	struct atom_rect *corners, int *count)
{
	*count = 0;
	for (const atom_widget *c = w; c->parent != NULL; c = c->parent) {
		const atom_widget *p = c->parent;
		for (const atom_widget *q = c->prev; q != NULL; q = q->prev)
			if (q->visible && !q->dead && !q->overlay &&
			    !atom_rect_empty(atom_rect_intersect(q->geom, view)))
				return false;
		/* A scroller paints only its tracks, outside what it clips. */
		if (p->cls->draw == NULL || p->cls == &atom__scroller_class)
			continue;
		if (p->cls != &atom__box_class && p->cls != &atom__win_class)
			return false;
		atom_color bg = atom__color(p, "bg");
		if (ATOM_ALPHA(bg) == 0)
			continue;
		struct atom_rect g = p->geom;
		struct atom_rect in = atom_rect_intersect(g, view);
		if (in.x != view.x || in.y != view.y || in.w != view.w ||
		    in.h != view.h)
			return false;
		int r = p->cls == &atom__box_class ? atom__metric(p, "radius") : 0;
		for (int i = 0; r > 0 && i < 4; i++) {
			struct atom_rect corner = atom_rect_intersect(view,
				(struct atom_rect){
					i % 2 == 0 ? g.x : g.x + g.w - r,
					i < 2 ? g.y : g.y + g.h - r, r, r });
			if (atom_rect_empty(corner))
				continue;
			if (*count == CORNERS_MAX)
				return false;
			corners[(*count)++] = corner;
		}
		if (ATOM_ALPHA(bg) == 255)
			return true;
	}
	return false;
}

/* r is painted over the content and stays put: paint it again, and where
 * the move took its old pixels. */
static void repaint_fixed(atom_widget *w, struct atom_rect view,
	struct atom_rect r)
{
	const struct atom_shift *shift = &atom__win(w)->shift;
	r = atom_rect_intersect(r, view);
	if (atom_rect_empty(r))
		return;
	atom__damage_area(w, r);
	r.x += shift->dx;
	r.y += shift->dy;
	atom__damage_area(w, atom_rect_intersect(r, view));
}

static void scrolled(atom_widget *w)
{
	struct scroller *p = w->priv;
	struct atom_scroll *s = &p->scroll;
	int dx = p->placed_x - (int)s->offset[0];
	int dy = p->placed_y - (int)s->offset[1];
	struct atom_rect view = s->view;
	for (const atom_widget *a = w->parent; a != NULL; a = a->parent)
		if (a->cls->child_clip != NULL)
			view = atom_rect_intersect(view, a->cls->child_clip(a));
	struct atom_rect corners[CORNERS_MAX];
	int count;
	/* An empty view is refused, which drops any earlier step. */
	bool plain = plain_behind(w, view, corners, &count);
	bool shift = atom__win_shift(w, plain ? view : (struct atom_rect){ 0 },
		dx, dy);
	scroll_content(w);
	if (!shift) {
		atom__damage(w);
		return;
	}
	/* The track can be clipped away, so damage the strip as well: it is
	 * what asks for the frame. */
	atom__damage_area(w, atom__shift_strip(&atom__win(w)->shift));
	atom__damage_area(w, s->track[dx != 0 ? ATOM_HORIZONTAL : ATOM_VERTICAL]);
	for (int i = 0; i < count; i++)
		repaint_fixed(w, view, corners[i]);
	if (!w->focused || !atom__focus_visible(w))
		return;
	/* The ring's sides along the move look the same after it. */
	struct atom_rect g = w->geom;
	int b = max_int(1, atom__px(w, 2));
	if (dy != 0) {
		repaint_fixed(w, view, (struct atom_rect){ g.x, g.y, g.w, b });
		repaint_fixed(w, view,
			(struct atom_rect){ g.x, g.y + g.h - b, g.w, b });
	} else {
		repaint_fixed(w, view, (struct atom_rect){ g.x, g.y, b, g.h });
		repaint_fixed(w, view,
			(struct atom_rect){ g.x + g.w - b, g.y, b, g.h });
	}
}

static void allocate(atom_widget *w)
{
	struct scroller *p = w->priv;
	struct atom_scroll *s = &p->scroll;
	bool h = s->policy[0] == ATOM_SCROLL_ON;
	bool v = s->policy[1] == ATOM_SCROLL_ON;
	int bar = atom__scroll_bar(w);
	int width, height;
	for (;;) {
		int vw = max_int(0, w->geom.w - (v ? bar : 0));
		int vh = max_int(0, w->geom.h - (h ? bar : 0));
		int lo = 0, hi = 0;
		if (w->first != NULL)
			atom__measure(w->first, ATOM_HORIZONTAL, -1, &lo, &hi);
		width = s->policy[0] == ATOM_SCROLL_OFF ? vw : max_int(vw, hi);
		hi = 0;
		if (w->first != NULL)
			atom__measure(w->first, ATOM_VERTICAL, width, &lo, &hi);
		height = s->policy[1] == ATOM_SCROLL_OFF ? vh : max_int(vh, hi);
		bool next_h = h || (s->policy[0] == ATOM_SCROLL_AUTO && width > vw);
		bool next_v = v || (s->policy[1] == ATOM_SCROLL_AUTO && height > vh);
		if (h == next_h && v == next_v)
			break;
		h = next_h;
		v = next_v;
	}
	atom__scroll_configure(w, s, h, v, width, height);
	if (p->pending) {
		p->pending = false;
		struct atom_rect r = p->region;
		s->offset[0] = reveal_axis(s, ATOM_HORIZONTAL, atom__px(w, r.x), atom__px(w, r.w));
		s->offset[1] = reveal_axis(s, ATOM_VERTICAL, atom__px(w, r.y), atom__px(w, r.h));
	}
	p->placed_x = (int)s->offset[0];
	p->placed_y = (int)s->offset[1];
	if (w->first != NULL)
		atom__place(w->first, (struct atom_rect){
			s->view.x - p->placed_x, s->view.y - p->placed_y,
			width, height });
}

static void scroller_focus_ring(atom_widget *w, struct atom_surface *surface)
{
	if (w->focused && atom__focus_visible(w))
		atom_draw_rrect_border(surface, w->geom, 0, max_int(1, atom__px(w, 2)),
			atom_theme_color(atom__theme(), "button", "", "focus", "ring"));
}

static bool scroller_event(atom_widget *w, const struct atom_event *ev)
{
	if (ev->type != ATOM_EV_KEY)
		return atom__scroll_event(w, ev);
	if (ev->mods != 0 || !w->focusable)
		return false;

	struct atom_scroll *s = w->priv;
	enum atom_orient axis = ATOM_VERTICAL;
	int64_t offset = s->offset[axis];
	int step = atom__px(w, 32);
	switch (ev->key) {
	case ATOM_KEY_UP: offset -= step; break;
	case ATOM_KEY_DOWN: offset += step; break;
	case ATOM_KEY_PAGEUP: offset -= s->view.h; break;
	case ATOM_KEY_PAGEDOWN: offset += s->view.h; break;
	case ATOM_KEY_HOME: offset = 0; break;
	case ATOM_KEY_END: offset = limit(s, axis); break;
	case ATOM_KEY_LEFT:
	case ATOM_KEY_RIGHT:
		axis = ATOM_HORIZONTAL;
		offset = s->offset[axis] + (ev->key == ATOM_KEY_LEFT ? -step : step);
		break;
	default:
		return false;
	}
	if (s->policy[axis] == ATOM_SCROLL_OFF)
		return false;
	move(w, axis, offset);
	return true;
}

const struct atom_class atom__scroller_class = {
	.name = "scroller",
	.measure = measure,
	.allocate = allocate,
	.translate = atom__scroll_translate,
	.draw = atom__scroll_draw,
	.draw_overlay = scroller_focus_ring,
	.event = scroller_event,
	.sticky_key = atom__scroll_sticky_key,
	.sticky_release = atom__scroll_sticky_release,
	.child_clip = atom__scroll_clip,
	.single_child = true,
	.container = true,
	.hover_themed = true,
};

atom_widget *atom_scroller_add(atom_widget *parent)
{
	atom_widget *w = atom__new(&atom__scroller_class, parent, sizeof(struct scroller));
	if (w != NULL) {
		struct scroller *p = w->priv;
		p->scroll.policy[1] = ATOM_SCROLL_AUTO;
		p->scroll.scrolled = scrolled;
	}
	return w;
}

void atom_scroller_policy_set(atom_widget *w,
	enum atom_scroll_policy horizontal, enum atom_scroll_policy vertical)
{
	if (w == NULL || w->cls != &atom__scroller_class || w->dead ||
	    (unsigned)horizontal > ATOM_SCROLL_ON || (unsigned)vertical > ATOM_SCROLL_ON)
		return;
	struct scroller *p = w->priv;
	p->scroll.policy[0] = horizontal;
	p->scroll.policy[1] = vertical;
	scroll_clear_drag(w, &p->scroll);
	atom__relayout(w);
}

void atom_scroller_keyboard_set(atom_widget *w, bool enabled)
{
	if (w == NULL || w->cls != &atom__scroller_class || w->dead)
		return;
	w->focusable = enabled;
	if (!enabled && w->focused)
		atom__win_focus_set(w->root, NULL);
}

void atom_scroller_region_show(atom_widget *w, int x, int y, int width, int height)
{
	if (w == NULL || w->cls != &atom__scroller_class || w->dead)
		return;
	/* Keep scaling within the rectangle coordinate range. */
	const int max = INT_MAX / 16;
	if (x < 0 || y < 0 || width < 0 || height < 0 ||
	    x > max || y > max || width > max || height > max)
		return;
	struct scroller *p = w->priv;
	if (!atom__win(w)->need_layout) {
		atom__scroll_reveal(w, atom__px(w, x), atom__px(w, y),
			atom__px(w, width), atom__px(w, height));
		return;
	}
	p->pending = true;
	p->region = (struct atom_rect){ x, y, width, height };
}
