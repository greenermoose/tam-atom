/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "win.h"

struct confirmation {
	atom_widget *owner, *prior, *cancel;
	atom_confirm_cb callback;
	void *data;
};

static void dialog_allocate(atom_widget *w)
{
	atom_widget *panel = w->first;
	if (panel == NULL)
		return;
	struct atom_rect bounds = atom_rect_inset(w->geom, atom__px(w, 12));
	int width = atom__px(w, 390);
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

static const struct atom_class dialog_class = {
	.name = "window", .container = true, .single_child = true,
	.allocate = dialog_allocate, .draw = dialog_draw, .child_clip = dialog_clip,
};

void atom__dialog_finish(atom_widget *root, bool accepted, bool notify)
{
	struct atom_win *win = atom__win(root);
	atom_widget *dialog = win->modal;
	if (dialog == NULL)
		return;
	struct confirmation state = *(struct confirmation *)dialog->priv;
	win->modal = NULL;
	atom_del(dialog);
	atom_focus(state.prior);
	if (notify && state.callback != NULL && !state.owner->dead)
		state.callback(state.owner, accepted, state.data);
}

static void answer(atom_widget *button, void *data)
{
	atom_widget *root = atom_window(button);
	struct confirmation *c = data;
	atom__dialog_finish(root, button != c->cancel, true);
}

void atom__dialog_unref(atom_widget *root, atom_widget *gone)
{
	struct atom_win *win = atom__win(root);
	if (win->modal == NULL)
		return;
	if (win->modal == gone) {
		struct confirmation *c = gone->priv;
		win->modal = NULL;
		atom_focus(c->prior);
		return;
	}
	struct confirmation *c = win->modal->priv;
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
	if (owner == NULL || owner->dead || owner->root->dead || atom_disabled_get(owner))
		return -1;
	atom_widget *root = owner->root;
	struct atom_win *win = atom__win(root);
	if (win->modal != NULL)
		return -1;
	atom_widget *dialog = atom__new(&dialog_class, root, sizeof(struct confirmation));
	if (dialog == NULL)
		return -1;
	dialog->overlay = true;
	atom_widget *body = atom_box_add(dialog, ATOM_VERTICAL);
	atom_box_padding_set(body, 16);
	atom_widget *heading = atom_label_add(body, title);
	atom_widget *label = atom_label_add(body, message);
	atom_style(heading, "heading");
	atom_label_wrap_set(label, true);
	atom_widget *actions = atom_box_add(body, ATOM_HORIZONTAL);
	atom_box_padding_set(actions, 0);
	atom_widget *cancel = atom_button_add(actions, "Cancel");
	atom_widget *accept = atom_button_add(actions, accept_label);
	atom_style(accept, "danger");
	struct confirmation *c = dialog->priv;
	if (heading == NULL || label == NULL || cancel == NULL || accept == NULL ||
	    atom_on(cancel, ATOM_CLICKED, answer, c) < 0 ||
	    atom_on(accept, ATOM_CLICKED, answer, c) < 0) {
		atom_del(dialog);
		return -1;
	}
	*c = (struct confirmation){ owner, win->focus, cancel, callback, data };
	atom__popup_close(root);
	if (win->grab != NULL) {
		win->grab->pressed = false;
		win->grab = NULL;
	}
	win->modal = dialog;
	atom_focus(cancel);
	atom__relayout(root);
	return 0;
}
