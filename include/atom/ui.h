/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Widgets. A widget is created inside its parent and is visible at once;
 * the parent owns it, so deleting a window deletes everything in it.
 *
 *     atom_init();
 *     atom_widget *win = atom_win_add("Hello", "org.tamlinux.hello", 0, 0);
 *     atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
 *     atom_label_add(box, "Hello, world");
 *     atom_widget *ok = atom_button_add(box, "Close");
 *     atom_on(ok, ATOM_CLICKED, on_close, NULL);
 *     return atom_run();
 *
 * Sizes given by the app are logical pixels; tam-atom scales them to the
 * output. Layout follows GTK's measure-then-allocate with minimum and
 * natural sizes, and EFL's expand weights and alignment
 * (ideas/synthesis.md). */
#ifndef ATOM_UI_H
#define ATOM_UI_H

#include <stdbool.h>
#include <stdint.h>

#include "atom/draw.h"
#include "atom/font.h"
#include "atom/loop.h"
#include "atom/theme.h"

typedef struct atom_widget atom_widget;

enum atom_orient {
	ATOM_HORIZONTAL = 0,
	ATOM_VERTICAL = 1
};

enum atom_align {
	ATOM_FILL = 0,
	ATOM_START,
	ATOM_CENTER,
	ATOM_END
};

enum atom_signal {
	ATOM_CLICKED = 0, /* a button was activated by pointer or key */
	ATOM_CLOSE,       /* a window was asked to close; with no handler
	                     it is deleted, and the last one quits */
	ATOM_DESTROY,     /* the widget is being deleted */
	ATOM_SELECTED,    /* a list selection changed or was clicked again */
	ATOM_CHANGED,     /* entry or text view content changed */
	ATOM_ACTIVATED,   /* Enter in a single-line entry */
	ATOM_SHORTCUTS_INHIBIT_CHANGED, /* effective window capture changed */
	ATOM_SIGNALS
};

typedef void (*atom_cb)(atom_widget *w, void *data);

/* The application: theme, main loop and (on the first window) the
 * Wayland connection. Returns 0, or -1. */
int atom_init(void);
/* Run the main loop until atom_quit. Returns quit's code. */
int atom_run(void);
/* Keep the loop running after the last display window closes. */
void atom_keep_running_set(bool keep_running);
void atom_quit(int code);
/* Whether atom_run returned because the compositor closed the connection,
 * as it does at logout, and not because of a display error. Both make
 * atom_run return 1. Valid until the next atom_init. */
bool atom_display_closed(void);
/* Delete every window and close the connection. */
void atom_shutdown(void);
struct atom_loop *atom_main_loop(void);
/* Call fn from the main loop once the compositor has handled everything
 * asked of it so far, the closing of deleted windows included: they are off
 * the screen and have let go of the pointer and the keyboard. Returns -1
 * when there is no compositor to ask; then fn is not called. It is not
 * called either when the connection ends first. */
int atom_display_sync(void (*fn)(void *data), void *data);
const struct atom_theme *atom_theme_get(void);
/* Replace the theme for every window (copied). */
void atom_theme_set(const struct atom_theme *t);
/* Reload the user theme from disk, run registered reload callbacks, and
 * relayout and redraw every open window. */
void atom_theme_reload(void);
/* Register a callback run whenever atom_theme_reload() reloads the theme
 * (for example, to re-apply application-specific [style] rules). */
typedef void (*atom_theme_reload_cb)(struct atom_theme *t, void *data);
int atom_theme_on_reload(atom_theme_reload_cb cb, void *data);
/* The last error, for messages. */
const char *atom_error(void);

/* Windows. w and h are the size to open at in logical pixels, 0 for the
 * content's natural size. NULL when the display cannot be reached. */
atom_widget *atom_win_add(const char *title, const char *app_id, int w, int h);
/* A window that draws into memory and never touches the display, at
 * scale120 / 120 (120 is 1). For tests, and for screenshots. */
atom_widget *atom_win_offscreen(int w, int h, unsigned scale120);

/* Layer surfaces: windows anchored to an output, not managed as toplevels.
 * They are the base for panels, bars and desktop widgets. */
enum atom_layer {
	ATOM_LAYER_BACKGROUND = 0,
	ATOM_LAYER_BOTTOM = 1,
	ATOM_LAYER_TOP = 2,
	ATOM_LAYER_OVERLAY = 3
};
/* Anchor bit flags; combine them to pin an edge or a corner. */
enum {
	ATOM_ANCHOR_TOP = 1,
	ATOM_ANCHOR_BOTTOM = 2,
	ATOM_ANCHOR_LEFT = 4,
	ATOM_ANCHOR_RIGHT = 8
};
struct atom_output_info {
	uint32_t id; /* pass to atom_layer_add; 0 lets the compositor choose */
	int32_t scale;
	int width, height;
	char name[64];
};
/* Connected outputs, with index 0 first. Returns the number copied, or
 * the total when out is NULL. */
size_t atom_outputs(struct atom_output_info *out, size_t cap);
/* Open a layer surface. w/h of 0 lets the compositor size that axis; the
 * matching opposite anchors are added automatically. The namespace names
 * the surface to the compositor. NULL when the global is missing or the
 * arguments are invalid. */
atom_widget *atom_layer_add(const char *namespace, uint32_t output,
	enum atom_layer layer, unsigned anchor, int w, int h);
/* Move an open layer surface to other edges in one step, at the next
 * commit. The exclusive zone moves with it. Close its popups first: they
 * keep opening away from the old edge. */
void atom_layer_anchor_set(atom_widget *win, unsigned anchor);
/* Reserve space from the anchored edge (0 follows other panels, -1 does
 * not). Margins shift the surface from its anchor. Both apply at the next
 * commit. */
void atom_layer_exclusive_zone_set(atom_widget *win, int zone);
void atom_layer_margin_set(atom_widget *win, int top, int right, int bottom,
	int left);

/* A panel beside a bar that belongs to another program, which therefore
 * cannot be a popup of it. It fits its content as atom_layer_popup_fit does
 * and stays on its output. It takes the keyboard when it opens and keeps it
 * until the user turns to something else; lost is then called once, and also
 * when the compositor closes the panel. Delete the panel there or later. */
struct atom_layer_panel {
	const char *name;  /* names the surface to the compositor */
	uint32_t output;
	unsigned edge;     /* ATOM_ANCHOR_TOP or ATOM_ANCHOR_BOTTOM */
	int x;             /* left side, logical; below 0 centers the panel */
	int bar;           /* height the bar takes at that edge, logical */
	int gap;           /* bar again when it does not reserve its space, or 0 */
	int min_width;
	void (*lost)(atom_widget *panel, void *data);
	void *data;
};
/* NULL as for atom_layer_add. The options are copied; name need not last. */
atom_widget *atom_layer_panel_add(const struct atom_layer_panel *options);

/* Request exclusive keyboard focus for a transient layer surface.
 * Ordinary layer surfaces leave this off. */
void atom_layer_keyboard_set(atom_widget *win, bool exclusive);

/* Opt in to premultiplied ARGB buffers before the layer's first frame.
 * Use a transparent window background style for a clear backdrop.
 * Returns 0 on success and -1 if the layer is invalid or already configured. */
int atom_layer_alpha_enable(atom_widget *win);

/* Open a grabbing popup from a configured top or bottom layer: during a
 * press callback (which supplies the serial), or while the pointer is over
 * one of its surfaces (the pointer-enter serial is used, so hover can open
 * one without a press). A non-NULL rectangle is in layer-local logical
 * pixels; NULL anchors to the widget. The popup accepts normal children. */
atom_widget *atom_layer_popup_add(atom_widget *anchor,
	const struct atom_rect *rect, int width, int height);
/* Enable automatic content-fitting on an open layer popup: measures the
 * widget tree's true natural width and height (including scrollable content)
 * and repositions the popup to fit within the available output space minus
 * a small margin, re-fitting automatically on subsequent layout updates.
 * min_width > 0 sets a lower bound on width (still clamped to output). */
void atom_layer_popup_fit(atom_widget *popup, int min_width);
/* Keep the popup width and grow its height to fit content within the output.
 * The initial height is retained when the content is shorter. */
void atom_layer_popup_grow_height(atom_widget *popup);

/* Natural height at the given width, including scrollable content.
 * Width and returned height are in device pixels. */
int atom_widget_content_height(atom_widget *widget, int width);

/* Prepare a window's children immediately before allocation. Width is
 * the space inside the window padding, in device pixels. The callback
 * may change children and their layout hints but must keep win alive. */
typedef void (*atom_prepare_layout_cb)(atom_widget *win, int width, void *data);
void atom_win_prepare_layout_set(atom_widget *win, atom_prepare_layout_cb cb,
	void *data);

/* Observe an unmodified left or right press. Return true to consume it.
 * Open a grabbing popup synchronously while the input serial is valid. */
typedef bool (*atom_surface_press_cb)(atom_widget *hit, int x, int y, void *data);
void atom_win_press_set(atom_widget *win, atom_surface_press_cb cb, void *data);

enum atom_pointer_button {
	ATOM_POINTER_LEFT = 0x110, ATOM_POINTER_RIGHT = 0x111,
	ATOM_POINTER_MIDDLE = 0x112
};

/* Observe unmodified presses, including middle. Return true to consume
 * the press. The legacy observer runs for unconsumed left/right presses. */
typedef bool (*atom_surface_button_cb)(atom_widget *hit, int x, int y,
	enum atom_pointer_button button, void *data);
void atom_win_button_press_set(atom_widget *win, atom_surface_button_cb cb, void *data);

/* Observe pointer entry and departure for the whole surface. Motion between
 * child widgets does not report a transition. The callback may change layout
 * but must keep win alive. A NULL callback removes the observer. */
typedef void (*atom_surface_hover_cb)(atom_widget *win, bool inside, void *data);
void atom_win_hover_set(atom_widget *win, atom_surface_hover_cb cb, void *data);

/* Observe which child widget the pointer is over. Fires on every hover
 * change, including departure (hover is NULL). Opening a grabbing popup
 * here uses the pointer-enter serial, so hover can open one without a press.
 * A NULL callback removes the observer. */
typedef void (*atom_widget_hover_cb)(atom_widget *win, atom_widget *hover,
	void *data);
void atom_win_widget_hover_set(atom_widget *win, atom_widget_hover_cb cb,
	void *data);

/* Observe a completed, unmodified left or right click on the window.
 * Coordinates are in logical pixels. The hit widget is borrowed for the
 * duration of the callback; schedule tree changes for after it returns. */
typedef void (*atom_surface_click_cb)(atom_widget *hit, int x, int y,
	void *data);
void atom_win_click_set(atom_widget *win, atom_surface_click_cb cb, void *data);

/* Lay out and draw an offscreen window now; its pixels. */
const struct atom_surface *atom_win_render(atom_widget *win);
/* Style class for a window: flush, with no space around its content. */
void atom_win_title_set(atom_widget *win, const char *title);
/* A request can be queued (0) before the compositor confirms it. Returns
 * -1 when capture cannot be requested. The active getter requires both
 * keyboard focus and compositor confirmation. */
int atom_win_inhibit_shortcuts(atom_widget *win, bool enabled);
bool atom_win_shortcuts_inhibit_available(const atom_widget *win);
bool atom_win_shortcuts_inhibit_active(const atom_widget *win);

/* Name the unshifted, unlocked symbol in the window keyboard layout. */
int atom_win_base_keysym_name(const atom_widget *win, uint32_t code,
	char *out, size_t size);

/* Filter physical key presses and releases before ordinary widget and
 * accelerator handling. Open menus and modal dialogs take precedence.
 * Return true to consume the event. keysym is NULL when unmapped, and
 * otherwise valid only during the call. Passing NULL removes the filter. */
typedef bool (*atom_key_filter_cb)(atom_widget *win, uint32_t code,
	unsigned mods, const char *keysym, bool pressed, void *data);
void atom_win_key_filter_set(atom_widget *win, atom_key_filter_cb cb, void *data);
/* Call cb when the key (an evdev code, ATOM_KEY_*) is pressed with exactly
 * mods (ATOM_MOD_*) held, wherever focus is in the window. Window keys run
 * before the focused widget sees the key. Returns 0, or -1 when full. */
int atom_win_key(atom_widget *win, unsigned mods, uint32_t key, atom_cb cb,
	void *data);
/* A binding for scope and its descendants. The nearest matching scope
 * handles the key before window bindings; deletion removes the binding.
 * The callback receives scope. Escape can use the same mechanism. */
int atom_scope_key(atom_widget *scope, unsigned mods, uint32_t key, atom_cb cb,
	void *data);


/* Boxes lay their children out in a row or a column. Style class: card. */
atom_widget *atom_box_add(atom_widget *parent, enum atom_orient o);
/* Center a child of a horizontal box by sharing spare width between two
 * expanding children, one on each side. Other children keep their natural
 * widths when this fits. Pass a NULL anchor to restore ordinary allocation.
 * Returns -1 for an invalid box or child order. */
int atom_box_center_on(atom_widget *box, atom_widget *anchor,
	atom_widget *left_gap, atom_widget *right_gap);
/* Test whether the visible children fit at their natural widths. The
 * box itself may be hidden. Width is in device pixels and includes box
 * padding. With centered=true, require the configured anchor to center. */
bool atom_box_fits(atom_widget *box, int width, bool centered);
/* Space between children and around them, logical pixels; -1 for the
 * theme's value. */
void atom_box_spacing_set(atom_widget *box, int spacing);
void atom_box_padding_set(atom_widget *box, int padding);

/* Labels show text, on one line (cut with an ellipsis when narrow) or
 * wrapped. Style classes: muted, small, title, heading, accent, danger,
 * info, badge, pill, keycap. */
atom_widget *atom_label_add(atom_widget *parent, const char *text);
void atom_label_text_set(atom_widget *label, const char *text);
const char *atom_label_text_get(const atom_widget *label);
void atom_label_wrap_set(atom_widget *label, bool wrap);

/* Buttons emit ATOM_CLICKED. Style classes: accent, danger, flat. Use nav or current for wrapping, left-aligned rows with a parent-supplied width. */
atom_widget *atom_button_add(atom_widget *parent, const char *text);
void atom_button_text_set(atom_widget *button, const char *text);

/* A panel header row: an expandable horizontal slot for the panel's title,
 * search field, or controls, followed by a standard 28x28 close X button.
 * Returns the slot box, or NULL on failure. The close button shows a "Close"
 * tooltip, highlights on hover and focus, uses the pointer cursor, and calls
 * on_close on primary press or Enter/Space. */
atom_widget *atom_panel_header_add(atom_widget *parent, atom_cb on_close,
	void *data);
/* The close X button created by atom_panel_header_add for slot, or NULL. */
atom_widget *atom_panel_header_close_get(const atom_widget *slot);

/* The header every Tamlinux program window starts with: what the window shows
 * at the left; the program's name, its version ("1.2.3", shown as v1.2.3) and
 * the close X of the panels at the right. Add it first, to a window styled
 * "flush", so that it runs along the whole top.
 * The X asks the window to close exactly as the compositor does (ATOM_CLOSE),
 * so a program that asks about unsaved work asks here too. The X never takes
 * the keyboard from the program. Returns the header, or NULL on failure. */
atom_widget *atom_win_header_add(atom_widget *win, const char *name,
	const char *version);
/* What the window shows, such as a file's name; NULL or "" for nothing. */
void atom_win_header_subject_set(atom_widget *header, const char *text);
const char *atom_win_header_subject_get(const atom_widget *header);
atom_widget *atom_win_header_close_get(const atom_widget *header);

/* A thin line across a box (it runs across the box's direction). */
atom_widget *atom_separator_add(atom_widget *parent);

/* Plain UTF-8 text widgets. The getter's result belongs to the widget
 * and is valid until its next edit or deletion. NULL text clears a field.
 * The setter returns -1 for invalid UTF-8, text over 64 KiB or allocation
 * failure. It replaces the text, puts the caret at the end and resets undo.
 * Style class: search. Both widgets share the setters and getter. */
atom_widget *atom_entry_add(atom_widget *parent);
atom_widget *atom_text_view_add(atom_widget *parent);
int atom_entry_text_set(atom_widget *entry, const char *text);
const char *atom_entry_text_get(const atom_widget *entry);
/* Insert text at the caret, replacing any selection, as typing does:
 * the change can be undone. -1 if the entry is not editable. */
int atom_entry_insert(atom_widget *entry, const char *text);
/* The selection as byte offsets into the text; true when it is not
 * empty. With no selection, start and end are both the caret. */
bool atom_entry_selection_get(const atom_widget *entry, size_t *start,
	size_t *end);
void atom_entry_placeholder_set(atom_widget *entry, const char *text);
void atom_entry_editable_set(atom_widget *entry, bool editable);
/* Mask typed characters as bullets, disable copy/cut/primary/undo/IME,
 * and wipe the text buffer before freeing. Single-line entries only. */
void atom_entry_secret_set(atom_widget *entry, bool secret);
/* Publish UTF-8 text using the window's most recent input serial.
 * Returns 0 when queued, or -1 when unavailable or invalid. */
int atom_clipboard_set(atom_widget *w, const char *text);

/* A scroller owns one child. Axis policy defaults to OFF, AUTO. */
enum atom_scroll_policy { ATOM_SCROLL_OFF, ATOM_SCROLL_AUTO, ATOM_SCROLL_ON };
atom_widget *atom_scroller_add(atom_widget *parent);
void atom_scroller_policy_set(atom_widget *scroller,
	enum atom_scroll_policy horizontal, enum atom_scroll_policy vertical);
/* Let the scroller take focus and handle arrows, paging, Home and End. */
void atom_scroller_keyboard_set(atom_widget *scroller, bool enabled);
/* Reveal a rectangle in logical content coordinates. */
void atom_scroller_region_show(atom_widget *scroller, int x, int y, int w, int h);

/* The toolkit owns the rows. Build each row once, then update its contents
 * on fill. Callbacks may modify the supplied row subtree and read the model.
 * Model data must remain valid until the list is deleted. */
typedef void (*atom_list_fill_cb)(atom_widget *row, size_t index, void *data);
#define ATOM_LIST_NONE SIZE_MAX
atom_widget *atom_list_add(atom_widget *parent, int row_height,
	atom_cb build, atom_list_fill_cb fill, void *data);
/* Refreshes the model even if count is unchanged. A removed selection is
 * cleared. Returns -1 for an invalid count or widget. */
int atom_list_count_set(atom_widget *list, size_t count);
size_t atom_list_selected_get(const atom_widget *list);
/* Out-of-range indices are ignored. A valid index is scrolled into view. */
void atom_list_selected_set(atom_widget *list, size_t index);

/* Cells are parent-owned vertical boxes with zero padding and spacing.
 * Coordinates start at zero. Later cells are drawn above earlier cells. */
atom_widget *atom_table_add(atom_widget *parent, size_t columns, size_t rows);
atom_widget *atom_table_cell_add(atom_widget *table, size_t column, size_t row,
	size_t column_span, size_t row_span);
void atom_table_spacing_set(atom_widget *table, int horizontal, int vertical);
void atom_table_column_expand_set(atom_widget *table, size_t column, int weight);

/* Split along the given axis. Each side is a vertical content box.
 * Ratio is the first side's share, from 0 to 1 (initially 0.5). */
atom_widget *atom_panes_add(atom_widget *parent, enum atom_orient axis);
atom_widget *atom_panes_first(const atom_widget *panes);
atom_widget *atom_panes_second(const atom_widget *panes);
void atom_panes_ratio_set(atom_widget *panes, double ratio);
double atom_panes_ratio_get(const atom_widget *panes);

/* A canvas draws its own rectangle. The draw callback gets the canvas's
 * place in device pixels with the clip already limited to it; use the
 * atom_draw_* calls. Give it a size with atom_min_size and atom_expand.
 * With an input callback the canvas takes keyboard focus and receives
 * pointer motion, departure, presses of the left, middle and right
 * buttons (holding the pointer while a button is down, so a drag keeps
 * reporting), releases, wheel scrolls and keys, at positions relative
 * to its top left in device pixels. Return true when the input was
 * used; an unused scroll goes on to the canvas's ancestors. Call
 * atom_canvas_redraw after the app's data changes. */
enum atom_canvas_input_type {
	ATOM_CANVAS_MOTION,
	ATOM_CANVAS_LEAVE,
	ATOM_CANVAS_PRESS,
	ATOM_CANVAS_RELEASE,
	ATOM_CANVAS_KEY,
	ATOM_CANVAS_SCROLL
};

struct atom_canvas_input {
	enum atom_canvas_input_type type;
	int x, y;        /* device pixels from the canvas's top left */
	uint32_t button; /* enum atom_pointer_button values */
	uint32_t key;    /* ATOM_KEY_* */
	unsigned mods;   /* ATOM_MOD_* */
	bool inside;     /* motion and release: the pointer is over it */
	uint32_t cp;     /* key: the character it types, or 0 */
	enum atom_orient axis; /* scroll: ATOM_VERTICAL for the wheel */
	double delta;    /* scroll: device pixels, positive down or right;
	                  * one wheel notch is 48 logical pixels */
};

/* The pointer shape over a canvas. A canvas with an input callback
 * shows COL_RESIZE until the app chooses another. */
enum atom_canvas_cursor {
	ATOM_CANVAS_CURSOR_DEFAULT,
	ATOM_CANVAS_CURSOR_POINTER,
	ATOM_CANVAS_CURSOR_CROSSHAIR,
	ATOM_CANVAS_CURSOR_MOVE,
	ATOM_CANVAS_CURSOR_GRAB,
	ATOM_CANVAS_CURSOR_GRABBING,
	ATOM_CANVAS_CURSOR_COL_RESIZE
};

typedef void (*atom_canvas_draw_cb)(atom_widget *canvas,
	struct atom_surface *s, struct atom_rect area, void *data);
typedef bool (*atom_canvas_input_cb)(atom_widget *canvas,
	const struct atom_canvas_input *input, void *data);
atom_widget *atom_canvas_add(atom_widget *parent, atom_canvas_draw_cb draw,
	void *data);
void atom_canvas_input_set(atom_widget *canvas, atom_canvas_input_cb input,
	void *data);
void atom_canvas_redraw(atom_widget *canvas);
void atom_canvas_cursor_set(atom_widget *canvas, enum atom_canvas_cursor c);

/* For drawing callbacks: logical to device pixels in w's window, w's
 * theme colour for prop (or the palette colour of that name), and a
 * font for w's scale. */
int atom_widget_px(const atom_widget *w, int logical);
atom_color atom_widget_color(const atom_widget *w, const char *prop);
struct atom_font *atom_widget_font(const atom_widget *w,
	enum atom_font_role role, int logical_px);

/* Copies the labels. A user change emits ATOM_SELECTED. Setting the
 * index from code is silent. The getter returns SIZE_MAX for an invalid
 * widget. An empty menu cannot be created. */
atom_widget *atom_dropdown_add(atom_widget *parent, const char *const *labels,
	size_t count);
void atom_dropdown_selected_set(atom_widget *dropdown, size_t index);
size_t atom_dropdown_selected_get(const atom_widget *dropdown);

/* Copies a plain-text hover hint. Newlines start new lines.
 * NULL or an empty string clears it.
 * Returns -1 for an invalid widget or allocation failure. */
int atom_tooltip_set(atom_widget *anchor, const char *text);
/* Immediately show a passive plain-text tooltip without changing the
 * hover hint. The pointer must be over the visible anchor. Returns 0
 * on success or -1 if the tooltip cannot be opened. */
int atom_tooltip_show(atom_widget *anchor, const char *text);

/* A confirmation takes over the owner's window until answered. Returns
 * -1 if it cannot be opened, including when a dialog is already active.
 * The callback runs after closing. Deleting the owner ends the dialog
 * silently. The prompt and labels are copied. */
typedef void (*atom_confirm_cb)(atom_widget *owner, bool accepted, void *data);
int atom_confirm(atom_widget *owner, const char *title, const char *message,
	const char *accept_label, atom_confirm_cb callback, void *data);

/* A custom modal dialog over owner's window. Build children inside the
 * returned vertical box, then call atom_dialog_open. Pressing Esc or closing
 * via atom_dialog_close destroys the modal, restores focus, and calls
 * finish (unless owner was deleted first). Returns NULL if a modal is
 * already active or owner is invalid. */
atom_widget *atom_dialog_add(atom_widget *owner, int width,
	atom_confirm_cb finish, void *data);
void atom_dialog_open(atom_widget *body, atom_widget *focus);
void atom_dialog_close(atom_widget *body, bool accepted);

/* Every widget. */
void atom_del(atom_widget *w);
/* Share of spare space across and down (0 takes none). */
void atom_expand(atom_widget *w, int x, int y);
void atom_align(atom_widget *w, enum atom_align x, enum atom_align y);
/* A minimum size in logical pixels (0 for none). */
void atom_min_size(atom_widget *w, int width, int height);
/* A theme style class, such as "accent"; NULL or "" for none. */
void atom_style(atom_widget *w, const char *style);
void atom_visible_set(atom_widget *w, bool visible);
/* As set; a visible widget in a hidden one is not on the screen. */
bool atom_visible_get(const atom_widget *w);
void atom_disabled_set(atom_widget *w, bool disabled);
bool atom_disabled_get(const atom_widget *w);
/* Give w the keyboard focus (when it can take it). */
void atom_focus(atom_widget *w);
bool atom_focused(const atom_widget *w);
/* Run cb on a signal. Several callbacks may watch one signal. Returns 0,
 * or -1 when out of memory. */
int atom_on(atom_widget *w, enum atom_signal sig, atom_cb cb, void *data);
/* Send a signal as if it happened (ATOM_CLICKED to a button, ...). */
void atom_emit(atom_widget *w, enum atom_signal sig);
atom_widget *atom_parent(const atom_widget *w);
atom_widget *atom_window(const atom_widget *w);
void atom_data_set(atom_widget *w, void *data);
void *atom_data_get(const atom_widget *w);
/* The widget's place in its window, in device pixels (for tests). */
struct atom_rect atom_geometry(const atom_widget *w);

#endif
