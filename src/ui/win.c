/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Windows: the root of a widget tree. A window is an xdg toplevel
 * (borderless and opaque: tam-pane draws the frame) or an offscreen
 * surface. It owns input routing, focus, and drawing: layout and damage
 * are collected during events, then drawn once per compositor frame,
 * only where something changed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tam.h>

#include "atom/proto.h"
#include "win.h"

struct atom_wl_display *atom__display(void);
int atom__app_add_win(atom_widget *win);

static bool valid_window(const atom_widget *root);


/* The class: a window lays its children out as a column. */

static int win_padding(const atom_widget *w)
{
	return atom__metric(w, "padding");
}

static int win_spacing(const atom_widget *w)
{
	return atom__px(w, atom_theme_core_metric(atom__theme(), "spacing"));
}

static void win_measure(atom_widget *w, enum atom_orient o, int for_size,
	int *min, int *nat)
{
	atom__box_measure(w, o, for_size, min, nat, ATOM_VERTICAL,
		win_spacing(w), win_padding(w));
}

static void win_allocate(atom_widget *w)
{
	atom__box_allocate(w, ATOM_VERTICAL, win_spacing(w), win_padding(w));
	atom_widget *modal = atom__win(w)->modal;
	if (modal != NULL)
		atom__place(modal, w->geom);
}

static void win_draw(atom_widget *w, struct atom_surface *s)
{
	atom_draw_fill(s, w->geom, atom__color(w, "bg"));
}

static void cancel_repeat(struct atom_win *win)
{
	atom_loop_timer_cancel(atom_main_loop(), win->repeat_timer);
	win->repeat_timer = 0;
	win->repeat_code = 0;
	win->repeat_sticky = false;
}

void atom__win_sticky_scroll_set(atom_widget *w, bool active, bool locked)
{
	if (w == NULL || w->root == NULL)
		return;
	struct atom_win *win = atom__win(w);
	if (win == NULL)
		return;
	if (active) {
		win->sticky_scroll = w;
		win->sticky_locked = locked;
		return;
	}
	if (win->sticky_scroll == w) {
		win->sticky_scroll = NULL;
		win->sticky_locked = false;
		if (win->repeat_sticky)
			cancel_repeat(win);
	}
}

void atom__win_sticky_scroll_release(atom_widget *root, bool by_click)
{
	if (root == NULL || root->priv == NULL)
		return;
	struct atom_win *win = root->priv;
	atom_widget *w = win->sticky_scroll;
	if (w == NULL) {
		win->sticky_locked = false;
		return;
	}
	win->sticky_scroll = NULL;
	win->sticky_locked = false;
	if (win->repeat_sticky)
		cancel_repeat(win);
	if (!w->dead && w->cls->sticky_release != NULL)
		w->cls->sticky_release(w, by_click);
}

static atom_widget *layer_popup, *layer_anchor;
static struct atom_rect layer_anchor_geometry, layer_anchor_box;

void atom__layer_popup_unref(atom_widget *gone)
{
	if (gone == layer_popup) {
		struct atom_win *win = atom__win(gone);
		atom_wl_window_close(&win->wl);
		win->wl_open = false;
		layer_popup = layer_anchor = NULL;
		return;
	}
	for (atom_widget *w = layer_anchor; w != NULL; w = w->parent) {
		if (w == gone) {
			atom_del(layer_popup);
			return;
		}
	}
}

static void clear_release_hooks(struct atom_win *win)
{
	for (int i = 0; i < 2; i++) {
		win->wl.bufs[i].released = NULL;
		win->wl.bufs[i].release_data = NULL;
	}
}

static void win_destroy(atom_widget *w)
{
	struct atom_win *win = w->priv;
	tam_loop_defer_cancel(atom_main_loop(), atom__win_update, w);
	clear_release_hooks(win);
	cancel_repeat(win);
	atom__popup_close(w);
	for (int i = 0; i < win->nfonts; i++)
		if (win->fonts[i].ok)
			atom_font_close(&win->fonts[i].font);
	if (win->wl_open)
		atom_wl_window_close(&win->wl);
	free(win->offpx);
	free(win->title);
}

const struct atom_class atom__win_class = {
	.name = "window",
	.measure = win_measure,
	.allocate = win_allocate,
	.draw = win_draw,
	.destroy = win_destroy,
	.container = true,
	.hover_themed = true,
};

/* Fonts are opened at device sizes, so a new scale drops them. */
static void drop_fonts(struct atom_win *win)
{
	for (int i = 0; i < win->nfonts; i++)
		if (win->fonts[i].ok)
			atom_font_close(&win->fonts[i].font);
	win->nfonts = 0;
}

static void set_device_size(atom_widget *root)
{
	struct atom_win *win = root->priv;
	win->w = (int)(((long)win->lw * win->scale120 + 60) / 120);
	win->h = (int)(((long)win->lh * win->scale120 + 60) / 120);
	if (win->w < 1)
		win->w = 1;
	if (win->h < 1)
		win->h = 1;
	atom_damage_reset(&win->damage, win->w, win->h);
	atom_damage_all(&win->damage);
	atom__frames_reset(&win->frames, win->w, win->h);
	win->need_layout = true;
}

static void panel_fit(atom_widget *root);

static void layout(atom_widget *root)
{
	struct atom_win *win = root->priv;
	root->geom = (struct atom_rect){ 0, 0, win->w, win->h };
	if (win->prepare_layout)
		win->prepare_layout(root,
			atom_rect_inset(root->geom, win_padding(root)).w,
			win->prepare_layout_data);
	win_allocate(root);
	win->need_layout = false;
	if (win->auto_fit && root == layer_popup) {
		if (win->fit_height_only)
			atom_layer_popup_grow_height(root);
		else
			atom_layer_popup_fit(root, win->fit_min_w);
	}
	panel_fit(root);
	if (win->reveal_focus && win->focus != NULL)
		atom__scroll_reveal_focus(win->focus);
	win->reveal_focus = false;
	atom__popup_layout(root);
	if (layer_anchor && layer_anchor->root == root) {
		struct atom_rect now = layer_anchor->geom;
		struct atom_rect old = layer_anchor_geometry;
		if (now.x != old.x || now.y != old.y || now.w != old.w || now.h != old.h)
			atom_del(layer_popup);
	}
	atom_damage_reset(&win->damage, win->w, win->h);
	atom_damage_all(&win->damage);
}

static void refresh_hover(atom_widget *root);

static void schedule(atom_widget *root);

static void buffer_ready(void *data)
{
	atom_widget *root = data;
	clear_release_hooks(root->priv);
	if (!root->dead)
		schedule(root);
}

static bool within(const atom_widget *w, const atom_widget *top);

/* Whether anything drawn after w reaches into its view. */
static bool covered(const struct atom_win *win, const atom_widget *w,
	struct atom_rect view)
{
	const struct atom_popup_state *popup = &win->popup;
	if (win->modal != NULL || (popup->anchor != NULL && popup->local &&
	    !atom_rect_empty(atom_rect_intersect(popup->rect, view))))
		return true;
	/* A focus ring draws just outside its widget. */
	if (win->focus != NULL && !within(win->focus, w) &&
	    !atom_rect_empty(atom_rect_intersect(view, atom_rect_inset(
		    win->focus->geom, -atom__px(w, 3)))))
		return true;
	for (const atom_widget *p = w; p->parent != NULL; p = p->parent)
		for (const atom_widget *c = p->next; c != NULL; c = c->next)
			if (c->visible && !c->dead && !c->overlay &&
			    !atom_rect_empty(atom_rect_intersect(c->geom, view)))
				return true;
	return false;
}

/* Paint the shifted view after all. */
static void shift_cancel(struct atom_win *win)
{
	if (win->shift_widget != NULL)
		atom_damage_add(&win->damage, win->shift.view);
	win->shift_widget = NULL;
}

static int sign(int64_t v) { return (v > 0) - (v < 0); }

bool atom__win_shift(atom_widget *w, struct atom_rect view, int64_t dx,
	int64_t dy)
{
	struct atom_win *win = atom__win(w);
	for (const atom_widget *p = w->parent; p != NULL; p = p->parent)
		if (p->cls->child_clip != NULL)
			view = atom_rect_intersect(view, p->cls->child_clip(p));
	bool pending = win->shift_widget != NULL;
	bool ok = !win->need_layout && !win->damage.full &&
		(dx == 0 || dy == 0) && !atom_rect_empty(view) &&
		!covered(win, w, view);
	if (ok && pending)
		ok = win->shift_widget == w && win->shift.view.x == view.x &&
			win->shift.view.y == view.y && win->shift.view.w == view.w &&
			win->shift.view.h == view.h;
	/* Several steps before one frame add up, all one way: what left and
	 * came back may have changed while nothing damaged it. */
	ok = ok && (!pending || (sign(win->shift.dx) == sign(dx) &&
		sign(win->shift.dy) == sign(dy)));
	int64_t tx = (pending ? win->shift.dx : 0) + dx;
	int64_t ty = (pending ? win->shift.dy : 0) + dy;
	ok = ok && tx > -view.w && tx < view.w && ty > -view.h && ty < view.h;

	/* Pixels still to be painted move too, so paint them where they go.
	 * Before the first step there must be none. */
	struct atom_rect moved[ATOM_DAMAGE_MAX];
	int nmoved = 0;
	const struct atom_rect *rects;
	int n = atom_damage_rects(&win->damage, &rects);
	for (int i = 0; ok && i < n; i++) {
		struct atom_rect r = atom_rect_intersect(rects[i], view);
		if (atom_rect_empty(r))
			continue;
		ok = pending;
		r.x += (int)dx;
		r.y += (int)dy;
		moved[nmoved++] = atom_rect_intersect(r, view);
	}
	if (!ok) {
		shift_cancel(win);
		return false;
	}
	for (int i = 0; i < nmoved; i++)
		atom_damage_add(&win->damage, moved[i]);
	win->shift_widget = w;
	win->shift = (struct atom_shift){ view, (int)tx, (int)ty };
	return true;
}

static bool hover_control(const struct atom_win *win)
{
	return win->pointer_inside && !win->grab && win->hover &&
		win->hover->focusable && win->hover->visible && !atom_disabled_get(win->hover) &&
		win->wl.dpy && win->wl.dpy->panel_hover && win->wl.dpy->ptr_focus == &win->wl;
}

void atom__win_update(void *data)
{
	atom_widget *root = data;
	struct atom_win *win = root->priv;
	win->scheduled = false;
	if (root->dead)
		return;
	/* Not in atom_layer_add: the caller's settings go out with this. */
	atom_wl_layer_commit(&win->wl);
	/* Without fractional scaling the integer buffer scale applies. */
	if (!win->offscreen && win->wl_open && win->wl.viewport == 0) {
		unsigned s = (unsigned)win->wl.buffer_scale * 120u;
		if (s >= 120 && s != win->scale120) {
			atom__popup_close(root);
			win->scale120 = s;
			drop_fonts(win);
			set_device_size(root);
		}
	}
	/* Not before the first configure: a layout at zero size would make
	 * scrollers reveal the focus in an empty view and keep that offset. */
	if (win->need_layout && win->configured)
		layout(root);
	if (win->wl_open)
		atom__entry_ime_sync(win->focus);
	if (atom_damage_empty(&win->damage))
		return;
	/* Do not flash the new page at the old size. Until the configure
	 * arrives the old frame and its input coordinates still apply. */
	if (win->waiting_resize && hover_control(win))
		return;
	/* A resize is not pointer motion. Hit testing the old coordinates
	 * against the new layout here can switch straight back to a neighbour. */
	if (!win->preserve_hover || !hover_control(win) || atom_rect_empty(win->hover->geom)) {
		win->preserve_hover = false;
		refresh_hover(root);
	}
	if (root->dead)
		return;
	if (win->damage.full)
		win->shift_widget = NULL;
	if (win->offscreen) {
		struct atom_surface s;
		atom_surface_init(&s, win->offpx, win->w, win->h, win->w);
		if (win->shift_widget != NULL) {
			atom__shift_pixels(win->offpx, win->offpx, win->w, win->h,
				&win->shift);
			atom_damage_add(&win->damage,
				atom__shift_strip(&win->shift));
			win->shift_widget = NULL;
		}
		atom__win_paint(root, &s, &win->damage);
		atom_damage_reset(&win->damage, win->w, win->h);
		return;
	}
	if (!win->configured || (!win->configure_pending && atom_wl_window_frame_pending(&win->wl)))
		return; /* the frame callback comes back here */
	clear_release_hooks(win);
	struct atom_buffer *b = atom_wl_window_buffer(&win->wl, win->w, win->h);
	if (b == NULL) {
		/* The first release wakes the window. Keep damage pending
		 * across allocation failures as well. */
		for (int i = 0; i < 2; i++) {
			if (win->wl.bufs[i].busy) {
				win->wl.bufs[i].released = buffer_ready;
				win->wl.bufs[i].release_data = root;
			}
		}
		return;
	}
	/* What b needs: this frame's damage, after copying across what it
	 * missed while frames went into the other buffer (frame.c). */
	int idx = (int)(b - win->wl.bufs);
	/* A shifted view changed all over, but only its strip is painted. */
	struct atom_damage paint = win->damage, changed = win->damage;
	const struct atom_shift *shift = NULL;
	if (win->shift_widget != NULL) {
		shift = &win->shift;
		atom_damage_add(&paint, atom__shift_strip(shift));
		atom_damage_add(&changed, shift->view);
	}
	struct atom_damage draw = atom__frames_prepare(&win->frames,
		win->wl.bufs, idx, &paint, shift);
	struct atom_surface s;
	atom_surface_init(&s, b->pixels, b->width, b->height, b->width);
	s.argb = win->wl.argb;
	atom__win_paint(root, &s, &draw);

	struct atom_wl_rect wr[ATOM_DAMAGE_MAX];
	const struct atom_rect *rects;
	int n = atom_damage_rects(&changed, &rects);
	for (int i = 0; i < n; i++)
		wr[i] = (struct atom_wl_rect){ rects[i].x, rects[i].y, rects[i].w,
			rects[i].h };
	if (win->preserve_hover && hover_control(win)) {
		struct atom_rect a = win->hover_before, z = win->hover->geom;
		atom_wl_preserve_hover(&win->wl,
			(struct atom_wl_rect){a.x, a.y, a.w, a.h},
			(struct atom_wl_rect){z.x, z.y, z.w, z.h}, win->scale120);
	}
	win->preserve_hover = false;
	if (win->hover)
		win->hover_before = win->hover->geom;
	atom_wl_window_present_damage(&win->wl, b, win->lw, win->lh, wr,
		(size_t)n);
	win->configure_pending = false;
	atom__frames_done(&win->frames, win->wl.bufs, idx, &changed);
	atom_damage_reset(&win->damage, win->w, win->h);
	win->shift_widget = NULL;
}

static void schedule(atom_widget *root)
{
	struct atom_win *win = root->priv;
	if (!win->scheduled) {
		win->scheduled = atom_loop_defer(atom_main_loop(), atom__win_update, root) == 0;
	}
}

/* Focus, hover and grab. */

bool atom__focus_visible(const atom_widget *w)
{
	(void)w;
	/* Drawn whenever a widget has focus; focus moves only by keyboard
	 * (a click does not take it), as GTK's focus-visible would. */
	return true;
}

void atom__win_focus_set(atom_widget *root, atom_widget *w)
{
	struct atom_win *win = root->priv;
	if (win->focus == w)
		return;
	atom_widget *old = win->focus;
	win->focus = w;
	if (atom__entry_is(old))
		atom_wl_window_text_input_disable(&win->wl);
	if (old != NULL) {
		old->focused = false;
		if (old->cls->event != NULL)
			old->cls->event(old, &(struct atom_event){
				.type = ATOM_EV_FOCUS_OUT });
		atom__damage(old);
	}
	if (w != NULL) {
		w->focused = true;
		if (win->need_layout)
			win->reveal_focus = true;
		else
			atom__scroll_reveal_focus(w);
		if (w->cls->event != NULL)
			w->cls->event(w, &(struct atom_event){
				.type = ATOM_EV_FOCUS_IN });
		atom__damage(w);
	}
}

static bool within(const atom_widget *w, const atom_widget *top)
{
	for (; w != NULL; w = w->parent)
		if (w == top)
			return true;
	return false;
}

void atom__win_unref(atom_widget *root, atom_widget *gone)
{
	if (root == NULL || root->priv == NULL)
		return;
	struct atom_win *win = root->priv;
	atom__layer_popup_unref(gone);
	atom__popup_unref(root, gone);
	atom__dialog_unref(root, gone);
	if (win->shift_widget != NULL && within(win->shift_widget, gone))
		shift_cancel(win);
	for (int i = 0; i < win->nkeys; ) {
		if (!within(win->keys[i].scope, gone)) {
			i++;
			continue;
		}
		win->nkeys--;
		memmove(&win->keys[i], &win->keys[i + 1],
			(size_t)(win->nkeys - i) * sizeof(win->keys[0]));
	}
	if (win->focus != NULL && within(win->focus, gone)) {
		atom__entry_blur(win->focus);
		atom_wl_window_text_input_disable(&win->wl);
		win->focus->focused = false;
		win->focus = NULL;
	}
	if (win->hover != NULL && within(win->hover, gone)) {
		win->preserve_hover = false;
		win->hover->hover = false;
		atom_wl_window_set_cursor(&win->wl, ATOM_CURSOR_SHAPE_DEFAULT);
		win->hover = NULL;
	}
	if (win->grab != NULL && within(win->grab, gone)) {
		win->grab->pressed = false;
		win->grab = NULL;
		atom_wl_window_set_cursor(&win->wl, ATOM_CURSOR_SHAPE_DEFAULT);
	}
	if (win->sticky_scroll != NULL && within(win->sticky_scroll, gone)) {
		win->sticky_scroll = NULL;
		win->sticky_locked = false;
		if (win->repeat_sticky)
			cancel_repeat(win);
	}
}

static bool send(atom_widget *w, const struct atom_event *ev)
{
	if (w != NULL && !w->dead && w->cls->event != NULL &&
	    !atom_disabled_get(w))
		return w->cls->event(w, ev);
	return false;
}

static uint32_t widget_cursor(const atom_widget *w)
{
	if (w != NULL && !atom_disabled_get(w)) {
		if (w->cls->cursor != NULL)
			return w->cls->cursor(w);
		if (atom__entry_is(w))
			return ATOM_CURSOR_SHAPE_TEXT;
	}
	return ATOM_CURSOR_SHAPE_DEFAULT;
}

void atom__cursor_refresh(atom_widget *w)
{
	struct atom_win *win = atom__win(w);
	if (win == NULL)
		return;
	atom_widget *shown = win->grab != NULL && win->grab->cls->cursor != NULL ?
		win->grab : win->hover;
	if (shown == w)
		atom_wl_window_set_cursor(&win->wl, widget_cursor(w));
}

/* Entering or leaving a container is frequent, and a container can be as
 * large as the screen: redraw it only when that changes how it looks. */
static void damage_hover(atom_widget *w)
{
	if (w->cls->hover_themed && !w->pressed && !w->focused &&
	    !atom_theme_has_state(atom__theme(), w->cls->name, w->style, "hover"))
		return;
	atom__damage(w);
}

static void set_hover(atom_widget *root, atom_widget *w)
{
	struct atom_win *win = root->priv;
	atom_widget *cursor = win->grab != NULL && win->grab->cls->cursor != NULL ?
		win->grab : w;
	atom_wl_window_set_cursor(&win->wl, widget_cursor(cursor));
	if (win->hover == w)
		return;
	win->preserve_hover = false;
	atom_widget *old = win->hover;
	win->hover = w;
	if (w)
		win->hover_before = w->geom;
	atom__popup_hover(root, w);
	if (old != NULL) {
		old->hover = false;
		send(old, &(struct atom_event){ .type = ATOM_EV_LEAVE });
		damage_hover(old);
	}
	if (w != NULL) {
		w->hover = true;
		send(w, &(struct atom_event){ .type = ATOM_EV_ENTER });
		damage_hover(w);
	}
	if (win->widget_hover != NULL)
		win->widget_hover(root, w, win->widget_hover_data);
}

static void refresh_hover(atom_widget *root)
{
	struct atom_win *win = root->priv;
	if (win->pointer_inside && win->grab == NULL)
		set_hover(root, atom__hit(root, win->pointer_x, win->pointer_y));
}

static int to_device(const struct atom_win *win, double v)
{
	return (int)(v * (double)win->scale120 / 120.0);
}

static void set_pointer_inside(atom_widget *root, bool inside)
{
	struct atom_win *win = root->priv;
	if (win->pointer_inside == inside)
		return;
	win->pointer_inside = inside;
	if (win->surface_hover)
		win->surface_hover(root, inside, win->surface_hover_data);
}

static void on_pointer(void *ud, double x, double y)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	if (win->need_layout && win->configured)
		layout(root);
	int dx = to_device(win, x), dy = to_device(win, y);
	win->pointer_x = dx;
	win->pointer_y = dy;
	win->pointer_logical_x = (int)x;
	win->pointer_logical_y = (int)y;
	set_pointer_inside(root, true);
	/* Motion queued with a configure still refers to the displayed frame. */
	atom_widget *hit = win->preserve_hover && hover_control(win) &&
		atom_rect_contains(win->hover_before, dx, dy) ?
		win->hover : atom__hit(root, dx, dy);
	if (win->grab != NULL) {
		/* While a button is held, only the widget that took the press
		 * is "hovered" (pressed buttons look up only while inside). */
		set_hover(root, hit == win->grab ? win->grab : NULL);
		send(win->grab, &(struct atom_event){ .type = ATOM_EV_MOTION,
			.x = dx, .y = dy, .inside = hit == win->grab });
		return;
	}
	if (win->sticky_scroll != NULL && win->sticky_locked) {
		send(win->sticky_scroll, &(struct atom_event){ .type = ATOM_EV_MOTION,
			.x = dx, .y = dy, .inside = hit == win->sticky_scroll });
		return;
	}
	set_hover(root, hit);
	if (hit != NULL)
		send(hit, &(struct atom_event){ .type = ATOM_EV_MOTION,
			.x = dx, .y = dy, .inside = true });
}

static void on_pointer_leave(void *ud)
{
	atom_widget *root = ud;
	set_pointer_inside(root, false);
	set_hover(root, NULL);
}

#define ATOM_BTN_RIGHT 0x111u

static void on_button(void *ud, uint32_t button, bool pressed, uint32_t time)
{
	(void)time;
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	if (pressed)
		atom__tooltip_cancel(root);
	if (atom__popup_parent_button(root, button, pressed))
		return;
	if (button != ATOM_BTN_LEFT && button != ATOM_BTN_MIDDLE &&
	    button != ATOM_BTN_RIGHT)
		return;
	if (win->need_layout && win->configured)
		layout(root);
	atom_widget *hit = win->pointer_inside ?
		atom__hit(root, win->pointer_x, win->pointer_y) : NULL;
	unsigned mods = tam_kbd_mods(&win->kbd);
	if (layer_popup != NULL && layer_popup != root) {
		if (pressed) {
			if (hit != NULL && mods == 0 && win->button_press &&
			    win->button_press(hit, win->pointer_logical_x,
				    win->pointer_logical_y,
				    (enum atom_pointer_button)button,
				    win->button_press_data))
				return;
			atom_del(layer_popup);
		}
		return;
	}
	if (pressed && win->sticky_scroll != NULL && win->sticky_locked) {
		atom__win_sticky_scroll_release(root, true);
		refresh_hover(root);
		return;
	}
	if (pressed && hit != NULL && mods == 0 && win->button_press &&
	    win->button_press(hit, win->pointer_logical_x, win->pointer_logical_y,
		(enum atom_pointer_button)button, win->button_press_data))
		return;
	if (pressed && hit != NULL && mods == 0 && win->press != NULL &&
	    button != ATOM_BTN_MIDDLE &&
	    win->press(hit, win->pointer_logical_x, win->pointer_logical_y,
		win->press_data))
		return;
	if (win->click != NULL && button != ATOM_BTN_MIDDLE) {
		if (pressed) {
			win->click_button = hit != NULL && mods == 0 ? button : 0;
			win->click_x = win->pointer_x;
			win->click_y = win->pointer_y;
		} else if (win->click_button == button) {
			win->click_button = 0;
			if (hit != NULL && mods == 0 &&
			    hit == atom__hit(root, win->click_x, win->click_y))
				win->click(hit, win->pointer_logical_x,
					win->pointer_logical_y,
					win->click_data);
		}
	}
	/* A canvas that takes input gets every button; a second button
	 * during a drag goes to the widget holding the pointer. */
	bool held_canvas = win->grab != NULL &&
		atom__takes_buttons(win->grab);
	if (held_canvas && button != win->grab_button) {
		send(win->grab, &(struct atom_event){
			.type = pressed ? ATOM_EV_PRESS : ATOM_EV_RELEASE,
			.x = win->pointer_x, .y = win->pointer_y, .button = button,
			.mods = mods, .inside = hit == win->grab });
		return;
	}
	if (button != ATOM_BTN_LEFT && !(pressed ?
	    win->grab == NULL && atom__takes_buttons(hit) : held_canvas)) {
		if (button == ATOM_BTN_MIDDLE && pressed && atom__entry_is(hit))
			send(hit, &(struct atom_event){ .type = ATOM_EV_PRESS,
				.x = win->pointer_x, .y = win->pointer_y, .button = button,
				.mods = mods, .inside = true });
		return;
	}
	if (pressed) {
		set_hover(root, hit);
		atom_widget *t = win->hover;
		if (t == NULL || atom_disabled_get(t))
			return;
		win->grab = t;
		win->grab_button = button;
		t->pressed = true;
		send(t, &(struct atom_event){ .type = ATOM_EV_PRESS,
			.x = win->pointer_x, .y = win->pointer_y,
			.button = button, .mods = mods, .inside = true });
		atom__damage(t);
		return;
	}
	atom_widget *g = win->grab;
	if (g == NULL)
		return;
	win->grab = NULL;
	bool inside = hit == g;
	set_hover(root, hit);
	g->pressed = false;
	atom__damage(g);
	send(g, &(struct atom_event){ .type = ATOM_EV_RELEASE,
		.x = win->pointer_x, .y = win->pointer_y,
		.button = button, .inside = inside });
}

static void on_axis(void *ud, uint32_t axis, double value, int32_t v120)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	if (!win->pointer_inside || axis > 1)
		return;
	if (win->need_layout && win->configured)
		layout(root);
	double logical = v120 != 0 ? 48.0 * v120 / 120.0 : value;
	atom__tooltip_cancel(root);
	if (atom__popup_parent_axis(root, axis, logical))
		return;
	struct atom_event ev = {
		.type = ATOM_EV_SCROLL,
		.x = win->pointer_x, .y = win->pointer_y,
		.axis = axis == 0 ? ATOM_VERTICAL : ATOM_HORIZONTAL,
		.delta = logical * win->scale120 / 120.0,
		.mods = tam_kbd_mods(&win->kbd),
	};
	for (atom_widget *w = atom__hit(root, win->pointer_x, win->pointer_y);
	     w != NULL; w = w->parent) {
		if (!send(w, &ev))
			continue;
		atom__popup_layout(root);
		refresh_hover(root);
		atom__tooltip_cancel(root);
		break;
	}
}

static bool accelerator(atom_widget *root, uint32_t code, unsigned mods)
{
	struct atom_win *win = root->priv;
	atom_widget *scope = win->focus != NULL ? win->focus : root;
	for (; scope != NULL && (win->modal == NULL || within(scope, win->modal));
	     scope = scope->parent) {
		/* A hidden or disabled focused subtree cannot take precedence. */
		bool eligible = true;
		for (atom_widget *w = scope; w != root; w = w->parent)
			if (!w->visible || w->disabled || w->dead)
				eligible = false;
		if (!eligible)
			continue;
		for (int i = 0; i < win->nkeys; i++) {
			if (win->keys[i].scope == scope && win->keys[i].key == code &&
			    win->keys[i].mods == mods) {
				win->keys[i].cb(scope, win->keys[i].data);
				return true;
			}
		}
	}
	return false;
}

static bool sticky_scroll_key(struct atom_win *win, uint32_t code, bool repeat)
{
	atom_widget *w = win->sticky_scroll;
	if (w == NULL || w->dead || win->popup.menu || win->modal != NULL)
		return false;
	if (tam_kbd_mods(&win->kbd) != 0)
		return false;
	switch (code) {
	case ATOM_KEY_UP:
	case ATOM_KEY_DOWN:
	case ATOM_KEY_PAGEUP:
	case ATOM_KEY_PAGEDOWN:
	case ATOM_KEY_HOME:
	case ATOM_KEY_END:
	case ATOM_KEY_LEFT:
	case ATOM_KEY_RIGHT:
		break;
	default:
		return false;
	}
	if (w->cls->sticky_key == NULL)
		return false;
	return w->cls->sticky_key(w, &(struct atom_event){
		.type = ATOM_EV_KEY, .key = code, .mods = 0, .repeat = repeat });
}

static bool dispatch_key(atom_widget *root, uint32_t code, bool repeat)
{
	struct atom_win *win = root->priv;
	unsigned mods = tam_kbd_mods(&win->kbd);
	if (win->modal) {
		struct atom__dialog *dialog = win->modal->priv;
		if (dialog->filter && !repeat && dialog->filter(dialog->data, code, mods))
			return false;
	}
	if (!repeat && win->modal && win->wl.guide && code == ATOM_KEY_G &&
	    (mods == ATOM_MOD_CTRL || (!mods && win->focus && strcmp(win->focus->cls->name, "entry")))) {
		win->wl.guide(win->wl.guide_data);
		return false;
	}
	if (atom__popup_key(root, code, repeat))
		return atom__win(root)->popup.menu;
	if (win->modal != NULL && code == ATOM_KEY_ESC) {
		if (!repeat)
			atom__dialog_finish(root, false, true);
		return false;
	}
	if (repeat && win->repeat_sticky)
		return sticky_scroll_key(win, code, true);
	if (!repeat && accelerator(root, code, mods & ~(unsigned)ATOM_MOD_ALTGR))
		return false;
	if (code == ATOM_KEY_TAB && (mods & ~(unsigned)ATOM_MOD_SHIFT) == 0) {
		if (win->focus != NULL && win->focus->cls->takes_tab &&
		    send(win->focus, &(struct atom_event){ .type = ATOM_EV_KEY,
			.key = code, .mods = mods, .repeat = repeat }))
			return true;
		if (root->dead)
			return true;
		atom_widget *n = atom__focus_next(root, win->focus,
			(mods & ATOM_MOD_SHIFT) != 0);
		if (n != NULL)
			atom__win_focus_set(root, n);
		return true;
	}
	bool arrow = code == ATOM_KEY_LEFT || code == ATOM_KEY_RIGHT ||
		code == ATOM_KEY_UP || code == ATOM_KEY_DOWN;
	bool handled = send(win->focus, &(struct atom_event){
		.type = ATOM_EV_KEY, .key = code, .mods = mods, .repeat = repeat,
		.cp = tam_kbd_char(&win->kbd, code) });
	/* Nothing typed it: g and Ctrl+G open the window's Guide. */
	if (!handled && !root->dead && !repeat && win->wl.guide &&
	    code == ATOM_KEY_G && (mods == 0 || mods == ATOM_MOD_CTRL)) {
		win->wl.guide(win->wl.guide_data);
		return true;
	}
	if (!handled && !root->dead && arrow && mods == 0) {
		if (win->need_layout && win->configured)
			layout(root);
		atom_widget *n = atom__focus_direction(root, win->focus, code);
		if (n != NULL)
			atom__win_focus_set(root, n);
	}
	return true;
}

static bool repeatable(const struct atom_win *win, uint32_t code)
{
	if (win->focus != NULL && win->focus->cls->all_repeat && win->modal == NULL)
		return code != ATOM_KEY_INSERT && code != ATOM_KEY_ESC;
	if (code == ATOM_KEY_TAB || code == ATOM_KEY_BACKSPACE ||
	    (code >= ATOM_KEY_HOME && code <= ATOM_KEY_DELETE))
		return code != ATOM_KEY_INSERT;
	unsigned mods = tam_kbd_mods(&win->kbd);
	uint32_t cp = tam_kbd_char(&win->kbd, code);
	return (mods & (ATOM_MOD_CTRL | ATOM_MOD_META | ATOM_MOD_ALT)) == 0 &&
		cp >= 32 && cp < TAM_KBD_DEAD_BIT;
}

static bool repeat_tick(void *ud)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	if (root->dead || !repeatable(win, win->repeat_code)) {
		cancel_repeat(win);
		return false;
	}
	dispatch_key(root, win->repeat_code, true);
	if (root->dead) {
		cancel_repeat(win);
		return false;
	}
	return win->repeat_timer != 0;
}

static bool repeat_start(void *ud)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	if (repeat_tick(root)) {
		atom_loop_timer_cancel(atom_main_loop(), win->repeat_timer);
		win->repeat_timer = atom_loop_timer(atom_main_loop(),
			(UINT64_C(1000) + (unsigned)win->repeat_rate / 2) /
			(unsigned)win->repeat_rate, repeat_tick, root);
	}
	return false;
}

static void sync_layout(struct atom_win *win)
{
	if (win->wl.dpy == NULL)
		return;
	tam_kbd_keymap(&win->kbd, &win->wl.dpy->keymap);
	tam_kbd_group(&win->kbd, win->wl.dpy->group);
}

static void on_key(void *ud, uint32_t code, bool pressed)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	if (pressed)
		atom__tooltip_cancel(root);
	sync_layout(win);
	tam_kbd_key(&win->kbd, code, pressed);
	if (pressed && sticky_scroll_key(win, code, false)) {
		cancel_repeat(win);
		if (!root->dead && win->repeat_rate > 0 && repeatable(win, code)) {
			win->repeat_sticky = true;
			win->repeat_code = code;
			win->repeat_timer = atom_loop_timer(atom_main_loop(),
				(unsigned)win->repeat_delay, repeat_start, root);
		}
		return;
	}
	if (!pressed && win->repeat_sticky && code == win->repeat_code) {
		cancel_repeat(win);
		return;
	}
	if (win->key_filter != NULL && !win->popup.menu && win->modal == NULL) {
		char name[64];
		const char *keysym = atom_kbd_keysym_name(&win->kbd, code,
			name, sizeof(name)) == 0 ? name : NULL;
		bool consumed = win->key_filter(root, code, tam_kbd_mods(&win->kbd),
			keysym, pressed, win->key_filter_data);
		if (root->dead)
			return;
		if (consumed) {
			if ((pressed && !tam_kbd_is_modifier(code)) || code == win->repeat_code)
				cancel_repeat(win);
			return;
		}
	}
	if (!pressed) {
		if (code == win->repeat_code)
			cancel_repeat(win);
		return;
	}
	if (tam_kbd_is_modifier(code) &&
	    tam_kbd_char(&win->kbd, code) != TAM_KBD_COMPOSE)
		return;
	cancel_repeat(win);
	if (dispatch_key(root, code, false) && !root->dead &&
	    win->repeat_rate > 0 && repeatable(win, code)) {
		win->repeat_code = code;
		win->repeat_timer = atom_loop_timer(atom_main_loop(),
			(unsigned)win->repeat_delay, repeat_start, root);
	}
}

static void on_repeat_info(void *ud, int32_t rate, int32_t delay)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	cancel_repeat(win);
	win->repeat_rate = rate;
	win->repeat_delay = delay;
}

static void on_focus_in(void *ud, const uint32_t *codes, size_t n)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	int32_t rate = 0, delay = 0;
	if (win->wl.dpy != NULL)
		atom_wl_display_repeat_info(win->wl.dpy, &rate, &delay);
	on_repeat_info(root, rate, delay);
	sync_layout(win);
	tam_kbd_enter(&win->kbd, codes, n);
	win->keyboard_inside = true;
	if (win->panel.edge != 0) {
		atom_wl_layer_set_keyboard_on_demand(&win->wl);
		atom_damage_all(&win->damage);
		schedule(root);
	}
	if (atom__entry_is(win->focus))
		atom__damage(win->focus);
}

static void panel_lost(atom_widget *root)
{
	struct atom_win *win = root->priv;
	void (*lost)(atom_widget *, void *) = win->panel.lost;
	win->panel.lost = NULL;
	if (lost != NULL && !root->dead)
		lost(root, win->panel.data);
}

static void on_focus_out(void *ud)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	cancel_repeat(win);
	atom__win_sticky_scroll_release(root, false);
	tam_kbd_leave(&win->kbd);
	win->keyboard_inside = false;
	atom__entry_blur(win->focus);
	atom_wl_window_text_input_disable(&win->wl);
	/* The keyboard going to the panel's own list is not leaving the panel. */
	if (win->popup.menu && win->popup.wl.dpy != NULL)
		return;
	panel_lost(root);
}

static void on_modifiers(void *ud, uint32_t depressed, uint32_t locked)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	sync_layout(win);
	tam_kbd_modifiers(&win->kbd, depressed, locked);
}

static void natural_size(atom_widget *root, int *lw, int *lh)
{
	struct atom_win *win = root->priv;
	int min, nat_w, nat_h;
	win_measure(root, ATOM_HORIZONTAL, -1, &min, &nat_w);
	win_measure(root, ATOM_VERTICAL, nat_w, &min, &nat_h);
	*lw = (int)(((long)nat_w * 120 + win->scale120 - 1) / win->scale120);
	*lh = (int)(((long)nat_h * 120 + win->scale120 - 1) / win->scale120);
}

static void on_configure(void *ud, int width, int height)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	int nw, nh;
	/* The scale of the display came with this first answer. Measure a
	 * panel now and ask for that size before drawing anything. */
	if (win->panel.edge != 0 && !win->panel_measured) {
		win->panel_measured = true;
		panel_fit(root);
		win->wl.layer_unsent = true;
		atom_wl_layer_commit(&win->wl);
		return;
	}
	if (width <= 0 || height <= 0)
		natural_size(root, &nw, &nh);
	if (width <= 0)
		width = win->req_w > 0 ? win->req_w : nw;
	if (height <= 0)
		height = win->req_h > 0 ? win->req_h : nh;
	bool changed = !win->configured || width != win->lw || height != win->lh;
	win->waiting_resize = false;
	if (changed && win->configured && (root == layer_popup || win->panel.edge))
		win->preserve_hover = hover_control(win) &&
			atom_rect_contains(win->hover_before, win->pointer_x, win->pointer_y);
	win->configured = true;
	if (win->lw != width || win->lh != height) {
		if (root != layer_popup)
			atom__layer_popup_unref(root);
		atom__popup_close(root);
	}
	win->lw = width;
	win->lh = height;
	if (changed)
		set_device_size(root);
	/* The compositor can withhold frame callbacks until we answer
	 * this configure with the requested size. */
	win->configure_pending = true;
	atom_damage_all(&win->damage);
	schedule(root);
}

static void on_close(void *ud)
{
	atom_emit(ud, ATOM_CLOSE);
	panel_lost(ud);
}

static void on_frame(void *ud)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	if (!atom_damage_empty(&win->damage) || win->need_layout)
		schedule(root);
}

static void on_scale(void *ud, uint32_t scale120)
{
	atom_widget *root = ud;
	struct atom_win *win = root->priv;
	if (scale120 == win->scale120)
		return;
	if (root != layer_popup)
		atom__layer_popup_unref(root);
	atom__popup_close(root);
	win->scale120 = scale120;
	drop_fonts(win);
	if (win->configured)
		set_device_size(root);
	schedule(root);
}

static void on_ime_focus(void *ud, bool entered)
{
	struct atom_win *win = atom__win(ud);
	if (!entered)
		atom__entry_blur(win->focus);
	else
		atom__entry_ime_sync(win->focus);
}

static void on_ime_batch(void *ud, unsigned before, unsigned after,
	const char *commit, const char *preedit, int32_t cursor)
{
	struct atom_win *win = atom__win(ud);
	if (win->keyboard_inside)
		atom__entry_ime_batch(win->focus, before, after, commit, preedit, cursor);
}

static void on_ime_sync(void *ud)
{
	struct atom_win *win = atom__win(ud);
	if (!win->need_layout)
		atom__entry_ime_sync(win->focus);
}

static void on_shortcuts_inhibit_changed(void *ud)
{
	atom__emit(ud, ATOM_SHORTCUTS_INHIBIT_CHANGED);
}

static const struct atom_wl_window_events win_events = {
	.configure = on_configure,
	.close = on_close,
	.frame = on_frame,
	.key = on_key,
	.repeat_info = on_repeat_info,
	.focus_in = on_focus_in,
	.focus_out = on_focus_out,
	.shortcuts_inhibit_changed = on_shortcuts_inhibit_changed,
	.modifiers = on_modifiers,
	.scale = on_scale,
	.pointer_enter = on_pointer,
	.pointer_leave = on_pointer_leave,
	.pointer_motion = on_pointer,
	.pointer_button = on_button,
	.pointer_axis = on_axis,
	.ime_focus = on_ime_focus,
	.ime_batch = on_ime_batch,
	.ime_sync = on_ime_sync,
};

static atom_widget *new_root(int w, int h, unsigned scale120)
{
	if (atom_init() != 0)
		return NULL;
	atom_widget *root = atom__new(&atom__win_class, NULL,
		sizeof(struct atom_win));
	if (root == NULL)
		return NULL;
	struct atom_win *win = root->priv;
	win->req_w = w > 0 ? w : 0;
	win->req_h = h > 0 ? h : 0;
	win->scale120 = scale120 >= 120 && scale120 <= 960 ? scale120 : 120;
	tam_kbd_init(&win->kbd);
	atom_damage_reset(&win->damage, 0, 0);
	atom__frames_reset(&win->frames, 0, 0);
	return root;
}

atom_widget *atom_win_add(const char *title, const char *app_id, int w, int h)
{
	struct atom_wl_display *dpy = atom__display();
	if (dpy == NULL)
		return NULL;
	atom_widget *root = new_root(w, h, 120);
	if (root == NULL)
		return NULL;
	struct atom_win *win = root->priv;
	if (atom_wl_window_open_on(&win->wl, dpy, title ? title : "",
		    app_id ? app_id : "tam-atom", &win_events, root) != 0) {
		atom__free_tree(root);
		return NULL;
	}
	win->wl_open = true;
	win->title = title ? strdup(title) : NULL;
	if (atom__app_add_win(root) != 0) {
		atom__free_tree(root);
		return NULL;
	}
	return root;
}

size_t atom_outputs(struct atom_output_info *out, size_t cap)
{
	struct atom_wl_display *dpy = atom__display();
	if (dpy == NULL)
		return 0;
	size_t n = dpy->noutputs;
	if (out == NULL)
		return n;
	if (n > cap)
		n = cap;
	for (size_t i = 0; i < n; i++) {
		out[i].id = dpy->outputs[i].id;
		out[i].scale = dpy->outputs[i].scale;
		out[i].width = dpy->outputs[i].width;
		out[i].height = dpy->outputs[i].height;
		snprintf(out[i].name, sizeof(out[i].name), "%s",
			dpy->outputs[i].name);
	}
	return n;
}

atom_widget *atom_layer_add(const char *namespace, uint32_t output,
	enum atom_layer layer, unsigned anchor, int w, int h)
{
	struct atom_wl_display *dpy = atom__display();
	if (dpy == NULL || (unsigned)layer > 3 || anchor > 15)
		return NULL;
	atom_widget *root = new_root(w, h, 120);
	if (root == NULL)
		return NULL;
	struct atom_win *win = root->priv;
	if (atom_wl_layer_open_on(&win->wl, dpy, namespace, output,
		    (uint32_t)layer, anchor, w, h, &win_events, root) != 0) {
		atom__free_tree(root);
		return NULL;
	}
	win->wl_open = true;
	if (atom__app_add_win(root) != 0) {
		atom__free_tree(root);
		return NULL;
	}
	schedule(root);
	return root;
}

atom_widget *atom_layer_popup_add(atom_widget *anchor,
	const struct atom_rect *rect, int width, int height)
{
	if (anchor == NULL || anchor->dead || atom_disabled_get(anchor) ||
	    width <= 0 || height <= 0)
		return NULL;
	struct atom_win *parent = atom__win(anchor);
	unsigned edge = parent->wl.layer_anchor & 3;
	uint32_t serial = parent->wl.dpy->input_serial;
	if (serial == 0)
		serial = parent->wl.dpy->pointer_enter_serial;
	if (!parent->configured || parent->wl.layer_surface == 0 ||
	    (edge != ATOM_ANCHOR_TOP && edge != ATOM_ANCHOR_BOTTOM) ||
	    serial == 0)
		return NULL;
	struct atom_rect box = rect != NULL ? *rect : anchor->geom;
	if (rect == NULL) {
		for (atom_widget *w = anchor->parent; w != NULL; w = w->parent)
			if (w->cls->child_clip)
				box = atom_rect_intersect(box, w->cls->child_clip(w));
		if (atom_rect_empty(box))
			return NULL;
		int right = (int)(((long)(box.x + box.w) * 120 + parent->scale120 - 1) /
			parent->scale120);
		int bottom = (int)(((long)(box.y + box.h) * 120 + parent->scale120 - 1) /
			parent->scale120);
		box.x = (int)((long)box.x * 120 / parent->scale120);
		box.y = (int)((long)box.y * 120 / parent->scale120);
		box.w = right - box.x;
		box.h = bottom - box.y;
	}
	box = atom_rect_intersect(box, (struct atom_rect){0, 0, parent->lw, parent->lh});
	if (atom_rect_empty(box))
		return NULL;
	struct atom_wl_display *dpy = parent->wl.dpy;
	for (size_t i = 0; i < dpy->noutputs; i++) {
		const struct atom_wl_output *out = &dpy->outputs[i];
		if (out->id != parent->wl.output || out->width <= 0 || out->height <= 0)
			continue;
		int mode_w = out->transform & 1 ? out->height : out->width;
		int mode_h = out->transform & 1 ? out->width : out->height;
		int max_w = (int)((long)mode_w * 120 / parent->scale120);
		int max_h = (int)((long)mode_h * 120 / parent->scale120) - parent->lh;
		width = width < max_w ? width : max_w;
		height = height < max_h ? height : max_h;
		break;
	}
	if (width <= 0 || height <= 0)
		return NULL;
	atom_del(layer_popup);
	atom_widget *root = new_root(width, height, parent->scale120);
	if (root == NULL)
		return NULL;
	struct atom_win *win = atom__win(root);
	struct atom_wl_rect position = {box.x, box.y, box.w, box.h};
	if (atom_wl_popup_open_on(&win->wl, &parent->wl, position, width, height,
	    serial, true, &win_events, root) != 0) {
		atom__free_tree(root);
		return NULL;
	}
	win->wl_open = true;
	if (atom__app_add_win(root) != 0) {
		atom__free_tree(root);
		return NULL;
	}
	layer_popup = root;
	layer_anchor = anchor;
	layer_anchor_geometry = anchor->geom;
	layer_anchor_box = box;
	return root;
}

int atom_widget_content_height(atom_widget *widget, int width)
{
	if (widget == NULL || widget->dead || width <= 0)
		return 0;
	struct atom_win *win = atom__win(widget);
	if (win == NULL)
		return 0;
	bool previous = win->measuring_fit;
	win->measuring_fit = true;
	int minimum, height;
	atom__measure(widget, ATOM_VERTICAL, width, &minimum, &height);
	win->measuring_fit = previous;
	return height;
}

/* The room for a popup or panel on output beside a bar, logical pixels; zero
 * when the output is not known. */
static void fit_limits(const struct atom_wl_display *dpy, uint32_t output,
	unsigned scale120, int bar, int *output_w, int *max_w, int *max_h)
{
	*output_w = *max_w = *max_h = 0;
	for (size_t i = 0; dpy != NULL && i < dpy->noutputs; i++) {
		const struct atom_wl_output *out = &dpy->outputs[i];
		if (out->id != output || out->width <= 0 || out->height <= 0)
			continue;
		int mode_w = out->transform & 1 ? out->height : out->width;
		int mode_h = out->transform & 1 ? out->width : out->height;
		int full_w = (int)((long)mode_w * 120 / scale120);
		int full_h = (int)((long)mode_h * 120 / scale120) - bar;
		*output_w = full_w;
		*max_w = full_w > 32 ? full_w - 16 : full_w;
		*max_h = full_h > 80 ? full_h - 16 : full_h;
		return;
	}
}

/* The logical size that shows root's content, between the least width and
 * the limits. */
static void fit_content(atom_widget *root, int min_width, int max_w, int max_h,
	int *w, int *h)
{
	struct atom_win *win = root->priv;
	unsigned scale = win->scale120 ? win->scale120 : 120;
	int minimum, natural;
	win->measuring_fit = true;
	atom__measure(root, ATOM_HORIZONTAL, -1, &minimum, &natural);
	win->measuring_fit = false;
	*w = (int)(((long)natural * 120 + scale - 1) / scale) + 2;
	*w = *w < min_width ? min_width : *w;
	*w = max_w > 0 && *w > max_w ? max_w : *w;
	*w = *w < 1 ? 1 : *w;
	int height = atom_widget_content_height(root,
		(int)(((long)*w * scale + 60) / 120));
	*h = (int)(((long)height * 120 + scale - 1) / scale) + 2;
	*h = max_h > 0 && *h > max_h ? max_h : *h;
	*h = *h < 1 ? 1 : *h;
}

/* Give a panel the size its content needs. It only grows, so buttons do not
 * move away from the pointer, and moves left when it would leave the output. */
static void panel_fit(atom_widget *root)
{
	struct atom_win *win = root->priv;
	if (win->panel.edge == 0)
		return;
	int output_w, max_w, max_h, w, h;
	fit_limits(win->wl.dpy, win->wl.output, win->scale120, win->panel.bar,
		&output_w, &max_w, &max_h);
	fit_content(root, win->panel.min_width, max_w, max_h, &w, &h);
	w = w < win->req_w ? win->req_w : w;
	h = h < win->req_h ? win->req_h : h;
	/* The display can have become smaller, or its scale larger. */
	w = max_w > 0 && w > max_w ? max_w : w;
	h = max_h > 0 && h > max_h ? max_h : h;
	if (w == win->req_w && h == win->req_h)
		return;
	win->req_w = w;
	win->req_h = h;
	atom_wl_layer_set_size(&win->wl, w, h);
	int x = win->panel.x > 0 ? win->panel.x : 0;
	if (output_w > 0 && x > output_w - w)
		x = output_w - w;
	const int gap = win->panel.gap;
	const bool top = win->panel.edge == ATOM_ANCHOR_TOP;
	atom_wl_layer_set_margin(&win->wl, top ? gap : 0, 0, top ? 0 : gap, x);
	/* As a popup does: ask now, and keep the old frame until the size
	 * arrives, so new content is never drawn at the old size. */
	if (win->configured) {
		win->wl.layer_unsent = true;
		atom_wl_layer_commit(&win->wl);
		win->waiting_resize = true;
	}
}

atom_widget *atom_layer_panel_add(const struct atom_layer_panel *options)
{
	if (options == NULL || (options->edge != ATOM_ANCHOR_TOP &&
	    options->edge != ATOM_ANCHOR_BOTTOM))
		return NULL;
	/* The size is a placeholder until on_configure measures. */
	atom_widget *root = atom_layer_add(options->name, options->output,
		ATOM_LAYER_TOP, options->edge |
		(options->x >= 0 ? ATOM_ANCHOR_LEFT : 0u), 1, 1);
	if (root == NULL)
		return NULL;
	struct atom_win *win = root->priv;
	win->panel = *options;
	win->panel.name = NULL;
	atom_wl_layer_set_keyboard(&win->wl, true);
	return root;
}

static void layer_popup_fit(atom_widget *root, int min_width, bool height_only)
{
	if (root == NULL || root != layer_popup || layer_anchor == NULL ||
	    layer_anchor->dead)
		return;
	struct atom_win *win = atom__win(root);
	struct atom_win *parent = atom__win(layer_anchor);
	if (win == NULL || parent == NULL || win->wl.popup == 0)
		return;
	bool was_fit = win->auto_fit;
	win->auto_fit = true;
	win->fit_height_only = height_only;
	win->fit_min_w = min_width > 0 ? min_width : 0;
	if (height_only && !win->configured)
		return;
	int output_w, max_w, max_h, target_w = win->req_w, target_h;
	fit_limits(parent->wl.dpy, parent->wl.output, parent->scale120,
		parent->lh, &output_w, &max_w, &max_h);
	if (height_only && max_h <= win->req_h)
		return;
	if (height_only) {
		unsigned scale = win->scale120 ? win->scale120 : 120;
		int height = atom_widget_content_height(root,
			(int)(((long)target_w * scale + 60) / 120));
		target_h = (int)(((long)height * 120 + scale - 1) / scale) + 2;
		target_h = max_h > 0 && target_h > max_h ? max_h : target_h;
	} else {
		/* A popup already fitted never becomes narrower. */
		int least = was_fit && win->req_w > min_width ? win->req_w : min_width;
		fit_content(root, least, max_w, max_h, &target_w, &target_h);
	}
	if ((was_fit || height_only) && target_h < win->req_h)
		target_h = win->req_h;
	if (max_h > 0 && target_h > max_h)
		target_h = max_h;
	if (height_only && target_h <= win->req_h)
		return;
	if (target_w == win->req_w && target_h == win->req_h)
		return;
	struct atom_wl_rect pos = {
		layer_anchor_box.x, layer_anchor_box.y,
		layer_anchor_box.w, layer_anchor_box.h
	};
	if (atom_wl_popup_reposition(&win->wl, &parent->wl, pos,
	    target_w, target_h) == 0) {
		win->waiting_resize = win->configured;
		win->req_w = target_w;
		win->req_h = target_h;
	}
}

void atom_layer_popup_fit(atom_widget *root, int min_width)
{
	layer_popup_fit(root, min_width, false);
}

void atom_layer_popup_grow_height(atom_widget *root)
{
	layer_popup_fit(root, 0, true);
}

void atom_win_prepare_layout_set(atom_widget *root, atom_prepare_layout_cb cb,
	void *data)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	win->prepare_layout = cb;
	win->prepare_layout_data = data;
	atom__relayout(root);
}

void atom_win_button_press_set(atom_widget *root, atom_surface_button_cb cb, void *data)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	win->button_press = cb;
	win->button_press_data = data;
}

void atom_win_press_set(atom_widget *root, atom_surface_press_cb cb, void *data)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	win->press = cb;
	win->press_data = data;
}

void atom_layer_anchor_set(atom_widget *root, unsigned anchor)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	atom_wl_layer_set_anchor(&win->wl, anchor);
	atom_damage_all(&win->damage);
	schedule(root);
}

void atom_layer_exclusive_zone_set(atom_widget *root, int zone)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	atom_wl_layer_set_exclusive_zone(&win->wl, zone);
	atom_damage_all(&win->damage);
	schedule(root);
}

void atom_layer_margin_set(atom_widget *root, int top, int right, int bottom,
	int left)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	atom_wl_layer_set_margin(&win->wl, top, right, bottom, left);
	atom_damage_all(&win->damage);
	schedule(root);
}

void atom_win_hover_set(atom_widget *root, atom_surface_hover_cb cb, void *data)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	win->surface_hover = cb;
	win->surface_hover_data = data;
}

void atom_win_widget_hover_set(atom_widget *root, atom_widget_hover_cb cb,
	void *data)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	win->widget_hover = cb;
	win->widget_hover_data = data;
}

void atom_win_click_set(atom_widget *root, atom_surface_click_cb cb, void *data)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	win->click = cb;
	win->click_data = data;
	win->click_button = 0;
}

void atom_layer_keyboard_set(atom_widget *root, bool exclusive)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	atom_wl_layer_set_keyboard(&win->wl, exclusive);
	atom_damage_all(&win->damage);
	schedule(root);
}

int atom_layer_alpha_enable(atom_widget *root)
{
	if (!valid_window(root))
		return -1;
	struct atom_win *win = atom__win(root);
	if (!win->wl.layer_surface || win->configured)
		return -1;
	win->wl.argb = true;
	return 0;
}

atom_widget *atom_win_offscreen(int w, int h, unsigned scale120)
{
	if (w <= 0 || h <= 0 || w > 8192 || h > 8192)
		return NULL;
	atom_widget *root = new_root(w, h, scale120);
	if (root == NULL)
		return NULL;
	struct atom_win *win = root->priv;
	win->offscreen = true;
	win->configured = true;
	win->lw = w;
	win->lh = h;
	set_device_size(root);
	win->offpx = calloc((size_t)win->w * (size_t)win->h, sizeof(uint32_t));
	if (win->offpx == NULL || atom__app_add_win(root) != 0) {
		atom__free_tree(root);
		return NULL;
	}
	return root;
}

const struct atom_surface *atom_win_render(atom_widget *root)
{
	static struct atom_surface s;
	if (root == NULL || root->cls != &atom__win_class)
		return NULL;
	struct atom_win *win = root->priv;
	if (!win->offscreen)
		return NULL;
	atom__win_update(root);
	atom_surface_init(&s, win->offpx, win->w, win->h, win->w);
	return &s;
}

static bool valid_window(const atom_widget *root)
{
	return root != NULL && !root->dead && root->cls == &atom__win_class;
}

int atom_win_inhibit_shortcuts(atom_widget *root, bool enabled)
{
	return valid_window(root) &&
		atom_wl_window_inhibit_shortcuts(&atom__win(root)->wl, enabled) ? 0 : -1;
}

bool atom_win_shortcuts_inhibit_available(const atom_widget *root)
{
	return valid_window(root) &&
		atom_wl_window_shortcuts_inhibit_available(&atom__win(root)->wl);
}

bool atom_win_shortcuts_inhibit_active(const atom_widget *root)
{
	return valid_window(root) &&
		atom_wl_window_shortcuts_inhibit_active(&atom__win(root)->wl);
}

int atom_win_base_keysym_name(const atom_widget *root, uint32_t code,
	char *out, size_t size)
{
	if (root == NULL || root->cls != &atom__win_class || root->dead)
		return -1;
	struct tam_kbd base;
	tam_kbd_init(&base);
	return atom_kbd_keysym_name(&base, code, out, size);
}

void atom_win_key_filter_set(atom_widget *root, atom_key_filter_cb cb, void *data)
{
	if (!valid_window(root))
		return;
	struct atom_win *win = atom__win(root);
	win->key_filter = cb;
	win->key_filter_data = data;
}

void atom_win_title_set(atom_widget *root, const char *title)
{
	if (root == NULL || root->cls != &atom__win_class || title == NULL)
		return;
	struct atom_win *win = root->priv;
	free(win->title);
	win->title = strdup(title);
	if (win->wl_open)
		atom_wl_window_set_title(&win->wl, title);
}

int atom_win_key(atom_widget *root, unsigned mods, uint32_t key, atom_cb cb,
	void *data)
{
	if (root == NULL || root->cls != &atom__win_class)
		return -1;
	return atom_scope_key(root, mods, key, cb, data);
}

int atom_scope_key(atom_widget *scope, unsigned mods, uint32_t key, atom_cb cb,
	void *data)
{
	if (scope == NULL || scope->dead || cb == NULL)
		return -1;
	struct atom_win *win = atom__win(scope);
	if (win == NULL || win->nkeys >= ATOM_WIN_KEYS)
		return -1;
	win->keys[win->nkeys].scope = scope;
	win->keys[win->nkeys].mods = mods;
	win->keys[win->nkeys].key = key;
	win->keys[win->nkeys].cb = cb;
	win->keys[win->nkeys].data = data;
	win->nkeys++;
	return 0;
}

/* Test hooks: feed input to an offscreen window as the compositor would.
 * Coordinates are logical pixels. */
void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_button(atom_widget *root, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);
void atom__test_middle(atom_widget *root);
void atom__test_pointer(atom_widget *root, double x, double y)
{
	on_pointer(root, x, y);
}
void atom__test_button(atom_widget *root, bool pressed)
{
	on_button(root, ATOM_BTN_LEFT, pressed, 0);
}
void atom__test_button_n(atom_widget *root, uint32_t button, bool pressed);
void atom__test_button_n(atom_widget *root, uint32_t button, bool pressed)
{
	on_button(root, button, pressed, 0);
}
void atom__test_pointer_leave(atom_widget *root);
void atom__test_pointer_leave(atom_widget *root)
{
	on_pointer_leave(root);
}
void atom__test_middle(atom_widget *root)
{
	on_button(root, ATOM_BTN_MIDDLE, true, 0);
}
void atom__test_key(atom_widget *root, uint32_t code, bool pressed)
{
	on_key(root, code, pressed);
}

void atom__test_repeat_info(atom_widget *root, int32_t rate, int32_t delay);
void atom__test_focus_out(atom_widget *root);
void atom__test_repeat_info(atom_widget *root, int32_t rate, int32_t delay)
{
	on_repeat_info(root, rate, delay);
}

void atom__test_focus_out(atom_widget *root)
{
	on_focus_out(root);
}

void atom__test_axis(atom_widget *root, uint32_t axis, double value,
	int32_t v120)
{
	on_axis(root, axis, value, v120);
}
