/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "win.h"


static void dialog_allocate(atom_widget *w)
{
	atom_widget *panel = w->first;
	if (panel == NULL)
		return;
	struct atom_rect bounds = atom_rect_inset(w->geom, atom__px(w, 12));
	int width = atom__px(w, ((struct atom__dialog *)w->priv)->width);
	if (width > bounds.w)
		width = bounds.w;
	int min, height;
	atom__measure(panel, ATOM_VERTICAL, width, &min, &height);
	if (height > bounds.h)
		height = bounds.h;
	atom__place(panel, (struct atom_rect){
		bounds.x + (bounds.w - width) / 2,
		bounds.y + (bounds.h - height) / 2, width, height });
}

static void dialog_draw(atom_widget *w, struct atom_surface *s)
{
	atom_draw_fill(s, w->geom, 0x99000000u);
	if (w->first == NULL)
		return;
	struct atom_rect frame = w->first->geom;
	int radius = atom__px(w, 6);
	atom_draw_rrect(s, frame, radius, atom__color(w, "bg"));
	atom_draw_rrect_border(s, frame, radius, atom__px(w, 1),
		atom_theme_color(atom__theme(), "button", "", NULL, "border"));
}

static struct atom_rect dialog_clip(const atom_widget *w)
{
	return w->first != NULL ? w->first->geom : (struct atom_rect){0};
}

static void dialog_destroy(atom_widget *w)
{
	struct atom__dialog *d = w->priv;
	if (d->drop != NULL)
		d->drop(d->data);
}

static const struct atom_class dialog_class = {
	.name = "window", .container = true, .single_child = true,
	.allocate = dialog_allocate, .draw = dialog_draw, .child_clip = dialog_clip,
	.destroy = dialog_destroy,
};

void atom__dialog_finish(atom_widget *root, bool accepted, bool notify)
{
	struct atom_win *win = atom__win(root);
	atom_widget *dialog = win->modal;
	if (dialog == NULL)
		return;
	struct atom__dialog *in = dialog->priv, state = *in;
	in->drop = NULL; /* data lives until finish has run */
	win->modal = state.under;
	atom_del(dialog);
	atom_focus(state.prior);
	if (notify && state.finish != NULL && !state.owner->dead)
		state.finish(state.owner, accepted, state.data);
	if (state.drop != NULL)
		state.drop(state.data);
}

atom_widget *atom__dialog_add(atom_widget *owner)
{
	if (owner == NULL || owner->dead || owner->root->dead || atom_disabled_get(owner))
		return NULL;
	atom_widget *root = owner->root;
	if (atom__win(root)->modal != NULL)
		return NULL;
	atom_widget *dialog = atom__new(&dialog_class, root, sizeof(struct atom__dialog));
	if (dialog == NULL)
		return NULL;
	dialog->overlay = true;
	atom_widget *body = atom_box_add(dialog, ATOM_VERTICAL);
	if (body == NULL)
		atom_del(dialog);
	atom_box_padding_set(body, 16);
	return body;
}

void atom__dialog_open(atom_widget *body, const struct atom__dialog *state,
	atom_widget *focus)
{
	atom_widget *dialog = body->parent, *root = body->root;
	struct atom_win *win = atom__win(root);
	struct atom__dialog *d = dialog->priv;
	*d = *state;
	d->prior = win->focus;
	atom__popup_close(root);
	atom__win_sticky_scroll_release(root, false);
	if (win->grab != NULL) {
		win->grab->pressed = false;
		win->grab = NULL;
	}
	win->modal = dialog;
	atom_focus(focus);
	atom__relayout(root);
}

static void cancel_clicked(atom_widget *button, void *data)
{
	(void)data;
	atom__dialog_finish(atom_window(button), false, true);
}

static void accept_clicked(atom_widget *button, void *data)
{
	(void)data;
	atom__dialog_finish(atom_window(button), true, true);
}

void atom__dialog_unref(atom_widget *root, atom_widget *gone)
{
	struct atom_win *win = atom__win(root);
	if (win->modal == NULL)
		return;
	if (win->modal == gone) {
		struct atom__dialog *c = gone->priv;
		win->modal = c->under;
		atom_focus(c->prior);
		return;
	}
	struct atom__dialog *c = win->modal->priv;
	if (c->under == gone) c->under = NULL;
	if (c->under) {
		struct atom__dialog *d = c->under->priv;
		if (d->prior == gone) d->prior = NULL;
		if (d->owner == gone) {
			atom_widget *old = c->under;
			c->under = NULL;
			c->prior = NULL;
			atom_del(old);
		}
	}
	for (atom_widget *w = c->prior; w != NULL; w = w->parent)
		if (w == gone) {
			c->prior = NULL;
			break;
		}
	for (atom_widget *w = c->owner; w != NULL; w = w->parent)
		if (w == gone) {
			atom__dialog_finish(root, false, false);
			return;
		}
}

int atom_confirm(atom_widget *owner, const char *title, const char *message,
	const char *accept_label, atom_confirm_cb callback, void *data)
{
	atom_widget *body = atom__dialog_add(owner);
	if (body == NULL)
		return -1;
	atom_widget *heading = atom_label_add(body, title);
	atom_widget *label = atom_label_add(body, message);
	atom_style(heading, "heading");
	atom_label_wrap_set(label, true);
	atom_widget *actions = atom_box_add(body, ATOM_HORIZONTAL);
	atom_box_padding_set(actions, 0);
	atom_widget *cancel = atom_button_add(actions, "Cancel");
	atom_widget *accept = atom_button_add(actions, accept_label);
	atom_style(accept, "danger");
	if (heading == NULL || label == NULL || cancel == NULL || accept == NULL ||
	    atom_on(cancel, ATOM_CLICKED, cancel_clicked, NULL) < 0 ||
	    atom_on(accept, ATOM_CLICKED, accept_clicked, NULL) < 0) {
		atom_del(body->parent);
		return -1;
	}
	atom__dialog_open(body, &(struct atom__dialog){ .owner = owner, .width = 390,
		.finish = callback, .data = data }, cancel);
	return 0;
}

atom_widget *atom_dialog_add(atom_widget *owner, int width,
	atom_confirm_cb finish, void *data)
{
	if (width <= 0)
		return NULL;
	atom_widget *body = atom__dialog_add(owner);
	if (body == NULL)
		return NULL;
	struct atom__dialog *d = body->parent->priv;
	*d = (struct atom__dialog){
		.owner = owner,
		.width = width,
		.finish = finish,
		.data = data,
	};
	return body;
}

void atom_dialog_open(atom_widget *body, atom_widget *focus)
{
	if (body == NULL || body->dead || body->parent == NULL || body->parent->dead)
		return;
	struct atom__dialog state = *(const struct atom__dialog *)body->parent->priv;
	atom__dialog_open(body, &state, focus);
}

void atom_dialog_close(atom_widget *body, bool accepted)
{
	if (body == NULL || body->dead || body->root == NULL || body->root->dead)
		return;
	if (atom__win(body->root)->modal != body->parent)
		return;
	atom__dialog_finish(body->root, accepted, true);
}
