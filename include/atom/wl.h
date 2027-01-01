/* Shared Wayland display connection (globals, seat, clipboard, IME) and
 * per-window xdg-shell toplevels, on libtam-wire. */
#ifndef ATOM_WINDOW_H
#define ATOM_WINDOW_H

#include <tam_keymap.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "atom/shm.h"

struct atom_wl_window;
struct tam_wire;

/* Outputs the compositor advertised. The global name is used to notice
 * removal; the bound object id is what a layer surface attaches to. */
#define ATOM_WL_OUTPUTS 8
struct atom_wl_output {
	uint32_t global, id;
	int32_t scale, transform;
	int width, height;
	char name[64];
};

struct atom_wl_window_events {
	/* Draw and present a width x height frame. 0 means "you choose". */
	void (*configure)(void *ud, int width, int height);
	void (*close)(void *ud);
	/* The compositor is ready for the next frame. */
	void (*frame)(void *ud);
	/* Raw evdev key codes, as the kernel numbers them. */
	void (*key)(void *ud, uint32_t code, bool pressed);
	void (*focus_in)(void *ud, const uint32_t *codes, size_t n);
	void (*focus_out)(void *ud);
	/* The compositor's modifier state, in XKB's real-modifier bits. */
	void (*modifiers)(void *ud, uint32_t depressed, uint32_t locked);
	void (*repeat_info)(void *ud, int32_t rate, int32_t delay);
	/* The compositor's preferred scale for this window, in 120ths:
	 * 120 is 1, 150 is 1.25. Only sent when fractional scaling works. */
	void (*scale)(void *ud, uint32_t scale120);
	/* Pointer events (x, y in logical pixels). */
	void (*pointer_enter)(void *ud, double x, double y);
	void (*pointer_leave)(void *ud);
	void (*pointer_motion)(void *ud, double x, double y);
	void (*pointer_button)(void *ud, uint32_t button, bool pressed,
		uint32_t time);
	void (*pointer_axis)(void *ud, uint32_t axis, double value,
		int32_t v120);
	/* Input method (text-input-v3) events. text == NULL clears preedit. */
	void (*ime_preedit)(void *ud, const char *text, int32_t cursor_begin,
		int32_t cursor_end);
	void (*ime_commit)(void *ud, const char *text, size_t len);
	/* Widget clients manage enable/disable and submit full field state. */
	void (*ime_focus)(void *ud, bool entered);
	void (*ime_batch)(void *ud, unsigned before, unsigned after,
		const char *commit, const char *preedit, int32_t cursor);
	void (*ime_sync)(void *ud);
	void (*shortcuts_inhibit_changed)(void *ud);
	/* The compositor made this window wait a second or more, while it was
	 * visible, for a frame callback or for a free buffer. */
	void (*waited)(void *ud, double ms, bool for_buffer);
};

/* Someone waiting for the compositor's answer (atom_wl_display_after). */
struct atom_wl_after {
	struct atom_wl_after *next;
	uint32_t callback;
	void (*fn)(void *data);
	void *data;
};

/* One Wayland connection shared by 0..N windows in the process. */
struct atom_wl_display {
	struct tam_wire *wire; /* NULL when closed */
	uint32_t registry, compositor, shm, seat, wm_base;
	uint32_t layer_shell;
	struct atom_wl_output outputs[ATOM_WL_OUTPUTS];
	size_t noutputs;
	struct atom_wl_window *layers; /* open layer surfaces, by next_layer */
	uint32_t viewporter, fractional_manager;
	uint32_t cursor_shape_mgr, cursor_shape_dev;
	uint32_t panel_hover;
	uint32_t guide;
	uint32_t shortcuts_inhibit_mgr;
	uint32_t data_mgr, data_device;
	uint32_t primary_mgr, primary_device;
	uint32_t text_input_mgr, text_input;
	uint32_t compositor_version;
	uint32_t seat_version;
	uint32_t wm_base_version;
	uint32_t keyboard, pointer;
	uint32_t sync_cb;
	bool synced;
	struct atom_wl_after *afters;
	bool closed; /* the compositor ended the connection */
	uint32_t last_serial, input_serial; /* input_serial is valid during a press callback */
	uint32_t pointer_enter_serial;
	int32_t repeat_rate, repeat_delay;
	/* The compositor's keymap (no groups: not readable, use US) and the
	 * active group. */
	struct tam_keymap keymap;
	uint32_t group;
	bool keymap_warned;
	/* Currently focused windows for seat devices. */
	struct atom_wl_window *kbd_focus;
	struct atom_wl_window *ptr_focus;
	struct atom_wl_window *ti_focus;
	/* Pending pointer axis frame accumulator. */
	bool axis_pending[2];
	double axis_val[2];
	int32_t axis_v120[2];
	/* Seat-wide clipboard and primary selection state. */
	uint32_t pending_clip_offer, clip_offer, clip_source;
	char pending_clip_mime[64], clip_mime[64];
	char *clip_text;
	size_t clip_len;
	uint32_t pending_prim_offer, prim_offer, prim_source;
	char pending_prim_mime[64], prim_mime[64];
	char *prim_text;
	size_t prim_len;
	/* Input method (text-input-v3) double-buffered state on the seat. */
	bool ti_enabled;
	uint32_t ti_commit_serial, ti_enable_serial;
	bool ti_wait_for_done;
	unsigned ti_before, ti_after;
	char *ti_pending_preedit;
	int32_t ti_pending_cursor_begin, ti_pending_cursor_end;
	bool ti_has_pending_preedit;
	char *ti_pending_commit;
	bool ti_has_pending_commit;
	char err[200];
};

/* One xdg-shell toplevel window attached to a atom_wl_display. */
void atom_wl_guide_enable(struct atom_wl_window *, void (*show)(void *), void *data);
struct atom_wl_window {
	void (*guide)(void *);
	void *guide_data;
	struct atom_wl_display *dpy;
	uint32_t surface, xdg_surface, toplevel, popup;
	uint32_t layer_surface, output, layer_anchor;
	uint32_t layer_stretch; /* anchor bits an omitted size needs */
	struct atom_wl_window *next_layer;
	uint32_t viewport, fractional;
	uint32_t frame_cb;
	int dest_w, dest_h; /* the viewport destination last set */
	int32_t buffer_scale;
	int32_t sent_buffer_scale;
	uint32_t cursor_shape;
	uint32_t shortcuts_inhibitor;
	bool shortcuts_confirmed, shortcuts_active;
	int32_t ti_rect_x, ti_rect_y, ti_rect_w, ti_rect_h;
	bool ti_rect_valid;
	bool ti_rect_sent;
	char ti_surrounding[4001];
	int32_t ti_cursor, ti_anchor;
	bool ti_surrounding_sent;
	bool configured;
	bool layer_unsent; /* waiting for atom_wl_layer_commit */
	bool argb;
	int pending_w, pending_h;
	struct atom_buffer bufs[2];
	int on_outputs; /* monitors the surface is on */
	/* For waited, in monotonic ms, 0 when not waiting: when the window
	 * became visible, asked for a frame, and ran out of buffers. */
	double visible_ms, frame_req_ms, starved_ms;
	const struct atom_wl_window_events *ev;
	void *ud;
};

struct atom_wl_rect {
	int x, y, w, h;
};

/* Connect to Wayland, bind globals, and create seat devices. Returns 0, or
 * -1 with a message in dpy->err. */
int atom_wl_display_open(struct atom_wl_display *dpy);
void atom_wl_display_close(struct atom_wl_display *dpy);
int atom_wl_display_fd(const struct atom_wl_display *dpy);
/* Read and handle everything the socket has. Returns 0, or -1 on error. */
int atom_wl_display_dispatch(struct atom_wl_display *dpy);
/* Write queued requests: 0 done, 1 socket full, -1 error. */
int atom_wl_display_flush(struct atom_wl_display *dpy);
/* Call fn once the compositor has handled every request queued so far. */
int atom_wl_display_after(struct atom_wl_display *dpy, void (*fn)(void *data),
	void *data);
void atom_wl_display_repeat_info(const struct atom_wl_display *dpy, int32_t *rate,
	int32_t *delay);

/* Map a new toplevel window on an already-open atom_wl_display (non-blocking:
 * the compositor's configure arrives asynchronously via atom_wl_display_dispatch). */
int atom_wl_window_open_on(struct atom_wl_window *win, struct atom_wl_display *dpy,
	const char *title, const char *app_id,
	const struct atom_wl_window_events *ev, void *ud);
int atom_wl_popup_open_on(struct atom_wl_window *win, struct atom_wl_window *parent,
	struct atom_wl_rect anchor, int width, int height, uint32_t serial,
	bool interactive, const struct atom_wl_window_events *ev, void *ud);
int atom_wl_popup_reposition(struct atom_wl_window *win,
	struct atom_wl_window *parent, struct atom_wl_rect anchor,
	int width, int height);
/* Map a layer surface. output is an atom_wl_output.id, or 0 to let the
 * compositor choose. layer is 0..3 (background..overlay) and anchor is a
 * bitmask of 1 (top), 2 (bottom), 4 (left), 8 (right). Keyboard focus is
 * never requested here; it arrives with the UI's on-demand API.
 * Nothing shows until atom_wl_layer_commit asks for the first configure:
 * call the setters below before it, so the compositor answers once, with
 * the right size. */
int atom_wl_layer_open_on(struct atom_wl_window *win, struct atom_wl_display *dpy,
	const char *namespace, uint32_t output, uint32_t layer, uint32_t anchor,
	int width, int height, const struct atom_wl_window_events *ev, void *ud);
/* Move the surface to other edges; popups opened later follow it. */
void atom_wl_layer_set_anchor(struct atom_wl_window *win, uint32_t anchor);
void atom_wl_layer_set_exclusive_zone(struct atom_wl_window *win, int zone);
void atom_wl_layer_set_keyboard(struct atom_wl_window *win, bool exclusive);
/* Focus only when the user turns to the surface. */
void atom_wl_layer_set_keyboard_on_demand(struct atom_wl_window *win);
void atom_wl_layer_set_size(struct atom_wl_window *win, int width, int height);
void atom_wl_layer_set_margin(struct atom_wl_window *win, int top, int right,
	int bottom, int left);
/* Ask for the first configure. Does nothing after the first call. */
void atom_wl_layer_commit(struct atom_wl_window *win);

/* Destroy this window's Wayland objects and buffers on its shared display. */
void atom_wl_window_close(struct atom_wl_window *win);

/* A free buffer of this size, or NULL when both are still busy. */
struct atom_buffer *atom_wl_window_buffer(struct atom_wl_window *win, int width,
	int height);

/* Attach, damage, ask for a frame callback, commit. */
void atom_wl_window_present(struct atom_wl_window *win, struct atom_buffer *b,
	int width, int height);
void atom_wl_window_present_damage(struct atom_wl_window *win, struct atom_buffer *b,
	int width, int height, const struct atom_wl_rect *rects, size_t nrects);
bool atom_wl_window_can_scale(const struct atom_wl_window *win);
bool atom_wl_window_frame_pending(const struct atom_wl_window *win);
/* One commit only. Both control rectangles are in device pixels. */
void atom_wl_preserve_hover(struct atom_wl_window *win,
	struct atom_wl_rect before, struct atom_wl_rect after, unsigned scale120);

void atom_wl_window_set_title(struct atom_wl_window *win, const char *title);
void atom_wl_window_set_cursor(struct atom_wl_window *win, uint32_t shape);
bool atom_wl_window_inhibit_shortcuts(struct atom_wl_window *win, bool enabled);
bool atom_wl_window_shortcuts_inhibit_available(const struct atom_wl_window *win);
bool atom_wl_window_shortcuts_inhibit_active(const struct atom_wl_window *win);
bool atom_wl_window_set_clipboard(struct atom_wl_window *win, const char *text,
	size_t len);
void atom_wl_window_set_primary(struct atom_wl_window *win, const char *text, size_t len);
/* Start receiving clipboard or primary selection into a non-blocking pipe.
 * Returns the read fd, or -1 if no selection is available. */
int atom_wl_window_paste(struct atom_wl_window *win, bool primary);

/* Report the cursor cell rectangle in surface-local logical pixels to an
 * active text-input-v3 input method (deduplicated). */
void atom_wl_window_set_cursor_rect(struct atom_wl_window *win, int32_t x, int32_t y,
	int32_t width, int32_t height);
void atom_wl_window_text_input_disable(struct atom_wl_window *win);
void atom_wl_window_text_input_state(struct atom_wl_window *win, const char *text,
	int32_t cursor, int32_t anchor, struct atom_wl_rect rect, bool from_ime);
bool atom_wl_window_has_text_input(const struct atom_wl_window *win);

#endif
