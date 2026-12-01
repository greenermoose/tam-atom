/* Hand-written Wayland requests for the interfaces tam-atom uses, from
 * the XML files in protocols/. Each function queues one request; the
 * ones that create an object return its new id, or 0 when it could not
 * be sent. Opcodes are named after the XML. */
#ifndef ATOM_PROTO_H
#define ATOM_PROTO_H

#include "atom/wire.h"

/* Event opcodes. */
enum {
	ATOM_DISPLAY_ERROR = 0, ATOM_DISPLAY_DELETE_ID = 1,
	ATOM_REGISTRY_GLOBAL = 0, ATOM_REGISTRY_GLOBAL_REMOVE = 1,
	ATOM_CALLBACK_DONE = 0,
	ATOM_SURFACE_ENTER = 0, ATOM_SURFACE_LEAVE = 1,
	ATOM_SURFACE_PREFERRED_BUFFER_SCALE = 2,
	ATOM_OUTPUT_GEOMETRY = 0, ATOM_OUTPUT_MODE = 1, ATOM_OUTPUT_DONE = 2,
	ATOM_OUTPUT_SCALE = 3, ATOM_OUTPUT_NAME = 4,
	ATOM_OUTPUT_DESCRIPTION = 5,
	ATOM_LAYER_SURFACE_CONFIGURE = 0, ATOM_LAYER_SURFACE_CLOSED = 1,
	ATOM_SHM_FORMAT = 0,
	ATOM_BUFFER_RELEASE = 0,
	ATOM_SEAT_CAPABILITIES = 0, ATOM_SEAT_NAME = 1,
	ATOM_KEYBOARD_KEYMAP = 0, ATOM_KEYBOARD_ENTER = 1, ATOM_KEYBOARD_LEAVE = 2,
	ATOM_KEYBOARD_KEY = 3, ATOM_KEYBOARD_MODIFIERS = 4,
	ATOM_KEYBOARD_REPEAT_INFO = 5,
	ATOM_POINTER_ENTER = 0, ATOM_POINTER_LEAVE = 1, ATOM_POINTER_MOTION = 2,
	ATOM_POINTER_BUTTON = 3, ATOM_POINTER_AXIS = 4, ATOM_POINTER_FRAME = 5,
	ATOM_POINTER_AXIS_SOURCE = 6, ATOM_POINTER_AXIS_STOP = 7,
	ATOM_POINTER_AXIS_DISCRETE = 8, ATOM_POINTER_AXIS_VALUE120 = 9,
	ATOM_DATA_OFFER_OFFER = 0,
	ATOM_DATA_SOURCE_TARGET = 0, ATOM_DATA_SOURCE_SEND = 1,
	ATOM_DATA_SOURCE_CANCELLED = 2,
	ATOM_DATA_DEVICE_DATA_OFFER = 0, ATOM_DATA_DEVICE_SELECTION = 5,
	ATOM_PRIMARY_OFFER_OFFER = 0,
	ATOM_PRIMARY_SOURCE_SEND = 0, ATOM_PRIMARY_SOURCE_CANCELLED = 1,
	ATOM_PRIMARY_DEVICE_DATA_OFFER = 0, ATOM_PRIMARY_DEVICE_SELECTION = 1,
	ATOM_WM_BASE_PING = 0,
	ATOM_XDG_SURFACE_CONFIGURE = 0,
	ATOM_POPUP_CONFIGURE = 0, ATOM_POPUP_DONE = 1,
	ATOM_TOPLEVEL_CONFIGURE = 0, ATOM_TOPLEVEL_CLOSE = 1,
	ATOM_TOPLEVEL_CONFIGURE_BOUNDS = 2, ATOM_TOPLEVEL_WM_CAPABILITIES = 3,
	ATOM_FRACTIONAL_PREFERRED_SCALE = 0,
	ATOM_TEXT_INPUT_ENTER = 0, ATOM_TEXT_INPUT_LEAVE = 1,
	ATOM_TEXT_INPUT_PREEDIT_STRING = 2, ATOM_TEXT_INPUT_COMMIT_STRING = 3,
	ATOM_TEXT_INPUT_DELETE_SURROUNDING_TEXT = 4, ATOM_TEXT_INPUT_DONE = 5
};

/* wl_seat capability bits, wl_shm formats, cursor shapes, text-input-v3. */
#define ATOM_SEAT_CAP_POINTER 1u
#define ATOM_SEAT_CAP_KEYBOARD 2u
#define ATOM_SHM_ARGB8888 0u
#define ATOM_SHM_XRGB8888 1u
#define ATOM_CURSOR_SHAPE_DEFAULT 1u
#define ATOM_CURSOR_SHAPE_POINTER 4u
#define ATOM_CURSOR_SHAPE_CROSSHAIR 8u
#define ATOM_CURSOR_SHAPE_TEXT 9u
#define ATOM_CURSOR_SHAPE_MOVE 13u
#define ATOM_CURSOR_SHAPE_GRAB 16u
#define ATOM_CURSOR_SHAPE_GRABBING 17u
#define ATOM_CURSOR_SHAPE_COL_RESIZE 30u
#define ATOM_CURSOR_SHAPE_ROW_RESIZE 31u
#define ATOM_SHORTCUTS_INHIBITOR_ACTIVE 0u
#define ATOM_SHORTCUTS_INHIBITOR_INACTIVE 1u
#define ATOM_TEXT_INPUT_HINT_NONE 0u
#define ATOM_TEXT_INPUT_PURPOSE_TERMINAL 13u

uint32_t atom_wl_display_sync(struct atom_wire *w, void *data);
uint32_t atom_wl_display_get_registry(struct atom_wire *w, void *data);
uint32_t atom_registry_bind(struct atom_wire *w, uint32_t registry,
	uint32_t name, const char *iface_name, uint32_t version,
	enum atom_iface iface, void *data);

uint32_t atom_compositor_create_surface(struct atom_wire *w, uint32_t comp,
	void *data);
void atom_surface_destroy(struct atom_wire *w, uint32_t surface);
void atom_surface_attach(struct atom_wire *w, uint32_t surface, uint32_t buffer);
void atom_surface_damage_buffer(struct atom_wire *w, uint32_t surface,
	int32_t x, int32_t y, int32_t width, int32_t height);
void atom_surface_set_buffer_scale(struct atom_wire *w, uint32_t surface,
	int32_t scale);
uint32_t atom_surface_frame(struct atom_wire *w, uint32_t surface, void *data);
void atom_surface_commit(struct atom_wire *w, uint32_t surface);

uint32_t atom_shm_create_pool(struct atom_wire *w, uint32_t shm, int fd,
	int32_t size);
uint32_t atom_shm_pool_create_buffer(struct atom_wire *w, uint32_t pool,
	int32_t offset, int32_t width, int32_t height, int32_t stride,
	uint32_t format, void *data);
void atom_shm_pool_destroy(struct atom_wire *w, uint32_t pool);
void atom_buffer_destroy(struct atom_wire *w, uint32_t buffer);

uint32_t atom_seat_get_pointer(struct atom_wire *w, uint32_t seat, void *data);
void atom_pointer_release(struct atom_wire *w, uint32_t pointer);
uint32_t atom_seat_get_keyboard(struct atom_wire *w, uint32_t seat, void *data);
void atom_keyboard_release(struct atom_wire *w, uint32_t keyboard);

/* keyboard-shortcuts-inhibit-unstable-v1. */
uint32_t atom_shortcuts_inhibit_create(struct atom_wire *w, uint32_t mgr,
	uint32_t surface, uint32_t seat, void *data);
void atom_shortcuts_inhibit_destroy(struct atom_wire *w, uint32_t inhibitor);
void atom_shortcuts_inhibit_mgr_destroy(struct atom_wire *w, uint32_t mgr);

/* cursor-shape-v1. */
uint32_t atom_cursor_shape_get_pointer(struct atom_wire *w, uint32_t mgr,
	uint32_t pointer, void *data);
void atom_cursor_shape_set(struct atom_wire *w, uint32_t dev, uint32_t serial,
	uint32_t shape);
void atom_cursor_shape_destroy(struct atom_wire *w, uint32_t dev);

/* wl_data_device_manager: clipboard. */
uint32_t atom_data_mgr_create_source(struct atom_wire *w, uint32_t mgr, void *data);
uint32_t atom_data_mgr_get_device(struct atom_wire *w, uint32_t mgr, uint32_t seat,
	void *data);
void atom_data_device_set_selection(struct atom_wire *w, uint32_t dev,
	uint32_t source, uint32_t serial);
void atom_data_source_offer(struct atom_wire *w, uint32_t source, const char *mime);
void atom_data_source_destroy(struct atom_wire *w, uint32_t source);
void atom_data_offer_receive(struct atom_wire *w, uint32_t offer, const char *mime,
	int fd);
void atom_data_offer_destroy(struct atom_wire *w, uint32_t offer);

/* zwp_primary_selection_device_manager_v1: primary selection. */
uint32_t atom_primary_mgr_create_source(struct atom_wire *w, uint32_t mgr,
	void *data);
uint32_t atom_primary_mgr_get_device(struct atom_wire *w, uint32_t mgr,
	uint32_t seat, void *data);
void atom_primary_device_set_selection(struct atom_wire *w, uint32_t dev,
	uint32_t source, uint32_t serial);
void atom_primary_source_offer(struct atom_wire *w, uint32_t source,
	const char *mime);
void atom_primary_source_destroy(struct atom_wire *w, uint32_t source);
void atom_primary_offer_receive(struct atom_wire *w, uint32_t offer,
	const char *mime, int fd);
void atom_primary_offer_destroy(struct atom_wire *w, uint32_t offer);

void atom_wm_base_pong(struct atom_wire *w, uint32_t wm_base, uint32_t serial);
uint32_t atom_wm_base_create_positioner(struct atom_wire *w, uint32_t wm);
void atom_positioner_place(struct atom_wire *w, uint32_t id, int width, int height,
	int x, int y, int anchor_width, int anchor_height);
void atom_positioner_place_layer(struct atom_wire *w, uint32_t id, int width,
	int height, int x, int y, int anchor_width, int anchor_height, bool above);
void atom_positioner_destroy(struct atom_wire *w, uint32_t id);
uint32_t atom_xdg_surface_get_popup(struct atom_wire *w, uint32_t surface,
	uint32_t parent, uint32_t positioner, void *data);
void atom_popup_grab(struct atom_wire *w, uint32_t id, uint32_t seat, uint32_t serial);
void atom_popup_reposition(struct atom_wire *w, uint32_t id,
	uint32_t positioner, uint32_t token);
void atom_popup_destroy(struct atom_wire *w, uint32_t id);
bool atom_surface_input_empty(struct atom_wire *w, uint32_t compositor, uint32_t surface);
uint32_t atom_wm_base_get_xdg_surface(struct atom_wire *w, uint32_t wm_base,
	uint32_t surface, void *data);
void atom_xdg_surface_destroy(struct atom_wire *w, uint32_t xdg_surface);
uint32_t atom_xdg_surface_get_toplevel(struct atom_wire *w, uint32_t xdg_surface,
	void *data);
void atom_xdg_surface_ack_configure(struct atom_wire *w, uint32_t xdg_surface,
	uint32_t serial);
void atom_toplevel_destroy(struct atom_wire *w, uint32_t toplevel);
void atom_toplevel_set_title(struct atom_wire *w, uint32_t toplevel,
	const char *title);
void atom_toplevel_set_app_id(struct atom_wire *w, uint32_t toplevel,
	const char *app_id);

/* viewporter: draw a buffer at a size other than its own. */
uint32_t atom_viewporter_get_viewport(struct atom_wire *w, uint32_t viewporter,
	uint32_t surface, void *data);
void atom_viewport_destroy(struct atom_wire *w, uint32_t viewport);
void atom_viewport_set_destination(struct atom_wire *w, uint32_t viewport,
	int32_t width, int32_t height);
/* fractional-scale-v1: the compositor's preferred scale, in 120ths. */
uint32_t atom_fractional_get(struct atom_wire *w, uint32_t manager,
	uint32_t surface, void *data);
void atom_fractional_destroy(struct atom_wire *w, uint32_t fractional);

/* text-input-unstable-v3: input methods. */
uint32_t atom_text_input_mgr_get(struct atom_wire *w, uint32_t mgr,
	uint32_t seat, void *data);
void atom_text_input_destroy(struct atom_wire *w, uint32_t ti);
void atom_text_input_enable(struct atom_wire *w, uint32_t ti);
void atom_text_input_disable(struct atom_wire *w, uint32_t ti);
void atom_text_input_set_surrounding(struct atom_wire *w, uint32_t ti,
	const char *text, int32_t cursor, int32_t anchor);
void atom_text_input_set_change_cause(struct atom_wire *w, uint32_t ti, bool from_ime);
void atom_text_input_set_content_type(struct atom_wire *w, uint32_t ti,
	uint32_t hint, uint32_t purpose);
void atom_text_input_set_cursor_rectangle(struct atom_wire *w, uint32_t ti,
	int32_t x, int32_t y, int32_t width, int32_t height);
void atom_text_input_commit(struct atom_wire *w, uint32_t ti);

/* wlr-layer-shell-unstable-v1: desktop layer surfaces. An output id of 0
 * means NULL, and lets the compositor choose the output. */
uint32_t atom_layer_shell_get_layer_surface(struct atom_wire *w, uint32_t shell,
	uint32_t surface, uint32_t output, uint32_t layer, const char *name,
	void *data);
void atom_layer_shell_destroy(struct atom_wire *w, uint32_t shell);
void atom_layer_surface_set_size(struct atom_wire *w, uint32_t ls,
	uint32_t width, uint32_t height);
void atom_layer_surface_set_anchor(struct atom_wire *w, uint32_t ls,
	uint32_t anchor);
void atom_layer_surface_set_exclusive_zone(struct atom_wire *w, uint32_t ls,
	int32_t zone);
void atom_layer_surface_set_margin(struct atom_wire *w, uint32_t ls,
	int32_t top, int32_t right, int32_t bottom, int32_t left);
void atom_layer_surface_set_keyboard_interactivity(struct atom_wire *w,
	uint32_t ls, uint32_t value);
bool atom_layer_surface_get_popup(struct atom_wire *w, uint32_t ls, uint32_t popup);
void atom_layer_surface_ack_configure(struct atom_wire *w, uint32_t ls,
	uint32_t serial);
void atom_layer_surface_destroy(struct atom_wire *w, uint32_t ls);

#endif
