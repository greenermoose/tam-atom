/* Hand-written Wayland requests. Opcodes and argument order come from
 * the XML files in protocols/; tests/test_wire.c checks every one we
 * send against them. */
#include "atom/proto.h"

#include <stddef.h>

/* A request that creates an object: allocate the id, send, and give the
 * id back if sending failed. */
static uint32_t send_new(struct atom_wire *w, uint32_t object, uint16_t op,
	struct atom_msg *m, uint32_t id)
{
	if (id == 0)
		return 0;
	if (atom_wire_send(w, object, op, m) != 0) {
		atom_wire_free_id(w, id);
		return 0;
	}
	return id;
}

static void send0(struct atom_wire *w, uint32_t object, uint16_t op)
{
	struct atom_msg m;
	atom_msg_init(&m);
	(void)atom_wire_send(w, object, op, &m);
}

uint32_t atom_wl_display_sync(struct atom_wire *w, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_CALLBACK, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, 1, 0, &m, id);
}

uint32_t atom_wl_display_get_registry(struct atom_wire *w, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_REGISTRY, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, 1, 1, &m, id);
}

uint32_t atom_registry_bind(struct atom_wire *w, uint32_t registry,
	uint32_t name, const char *iface_name, uint32_t version,
	enum atom_iface iface, void *data)
{
	/* bind's new_id has no fixed interface, so the wire carries the
	 * interface name and version before the id. */
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, iface, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, name);
	atom_msg_str(&m, iface_name);
	atom_msg_u32(&m, version);
	atom_msg_u32(&m, id);
	return send_new(w, registry, 0, &m, id);
}

uint32_t atom_compositor_create_surface(struct atom_wire *w, uint32_t comp,
	void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_SURFACE, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, comp, 0, &m, id);
}

void atom_surface_destroy(struct atom_wire *w, uint32_t surface)
{
	send0(w, surface, 0);
	atom_wire_zombie(w, surface);
}

void atom_surface_attach(struct atom_wire *w, uint32_t surface, uint32_t buffer)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, buffer);
	atom_msg_i32(&m, 0);
	atom_msg_i32(&m, 0);
	(void)atom_wire_send(w, surface, 1, &m);
}

void atom_surface_damage_buffer(struct atom_wire *w, uint32_t surface,
	int32_t x, int32_t y, int32_t width, int32_t height)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_i32(&m, x);
	atom_msg_i32(&m, y);
	atom_msg_i32(&m, width);
	atom_msg_i32(&m, height);
	(void)atom_wire_send(w, surface, 9, &m);
}

void atom_surface_set_buffer_scale(struct atom_wire *w, uint32_t surface,
	int32_t scale)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_i32(&m, scale);
	(void)atom_wire_send(w, surface, 8, &m);
}

uint32_t atom_surface_frame(struct atom_wire *w, uint32_t surface, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_CALLBACK, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, surface, 3, &m, id);
}

void atom_surface_commit(struct atom_wire *w, uint32_t surface)
{
	send0(w, surface, 6);
}

uint32_t atom_shm_create_pool(struct atom_wire *w, uint32_t shm, int fd,
	int32_t size)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_SHM_POOL, NULL);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_fd(&m, fd);
	atom_msg_i32(&m, size);
	return send_new(w, shm, 0, &m, id);
}

uint32_t atom_shm_pool_create_buffer(struct atom_wire *w, uint32_t pool,
	int32_t offset, int32_t width, int32_t height, int32_t stride,
	uint32_t format, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_BUFFER, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_i32(&m, offset);
	atom_msg_i32(&m, width);
	atom_msg_i32(&m, height);
	atom_msg_i32(&m, stride);
	atom_msg_u32(&m, format);
	return send_new(w, pool, 0, &m, id);
}

void atom_shm_pool_destroy(struct atom_wire *w, uint32_t pool)
{
	send0(w, pool, 1);
	atom_wire_zombie(w, pool);
}

void atom_buffer_destroy(struct atom_wire *w, uint32_t buffer)
{
	send0(w, buffer, 0);
	atom_wire_zombie(w, buffer);
}

uint32_t atom_seat_get_pointer(struct atom_wire *w, uint32_t seat, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_POINTER, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, seat, 0, &m, id);
}

void atom_pointer_release(struct atom_wire *w, uint32_t pointer)
{
	send0(w, pointer, 1);
	atom_wire_zombie(w, pointer);
}

uint32_t atom_seat_get_keyboard(struct atom_wire *w, uint32_t seat, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_KEYBOARD, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, seat, 1, &m, id);
}

void atom_keyboard_release(struct atom_wire *w, uint32_t keyboard)
{
	/* Not a zombie: a keymap event still in flight carries an fd, which
	 * must be taken from the queue, so the id keeps its interface until
	 * delete_id. */
	send0(w, keyboard, 0);
}

uint32_t atom_shortcuts_inhibit_create(struct atom_wire *w, uint32_t mgr,
	uint32_t surface, uint32_t seat, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_SHORTCUTS_INHIBITOR, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, surface);
	atom_msg_u32(&m, seat);
	return send_new(w, mgr, 1, &m, id);
}

void atom_shortcuts_inhibit_destroy(struct atom_wire *w, uint32_t inhibitor)
{
	send0(w, inhibitor, 0);
	atom_wire_zombie(w, inhibitor);
}

void atom_shortcuts_inhibit_mgr_destroy(struct atom_wire *w, uint32_t mgr)
{
	send0(w, mgr, 0);
	atom_wire_zombie(w, mgr);
}

uint32_t atom_cursor_shape_get_pointer(struct atom_wire *w, uint32_t mgr,
	uint32_t pointer, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_CURSOR_SHAPE_DEV, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, pointer);
	return send_new(w, mgr, 1, &m, id);
}

void atom_cursor_shape_set(struct atom_wire *w, uint32_t dev, uint32_t serial,
	uint32_t shape)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, serial);
	atom_msg_u32(&m, shape);
	(void)atom_wire_send(w, dev, 1, &m);
}

void atom_cursor_shape_destroy(struct atom_wire *w, uint32_t dev)
{
	send0(w, dev, 0);
	atom_wire_zombie(w, dev);
}

uint32_t atom_data_mgr_create_source(struct atom_wire *w, uint32_t mgr, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_DATA_SOURCE, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, mgr, 0, &m, id);
}

uint32_t atom_data_mgr_get_device(struct atom_wire *w, uint32_t mgr, uint32_t seat,
	void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_DATA_DEVICE, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, seat);
	return send_new(w, mgr, 1, &m, id);
}

void atom_data_device_set_selection(struct atom_wire *w, uint32_t dev,
	uint32_t source, uint32_t serial)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, source);
	atom_msg_u32(&m, serial);
	(void)atom_wire_send(w, dev, 1, &m);
}

void atom_data_source_offer(struct atom_wire *w, uint32_t source, const char *mime)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_str(&m, mime);
	(void)atom_wire_send(w, source, 0, &m);
}

void atom_data_source_destroy(struct atom_wire *w, uint32_t source)
{
	send0(w, source, 1);
	/* A send event still in flight carries a descriptor to drain. */
}

void atom_data_offer_receive(struct atom_wire *w, uint32_t offer, const char *mime,
	int fd)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_str(&m, mime);
	atom_msg_fd(&m, fd);
	(void)atom_wire_send(w, offer, 1, &m);
}

void atom_data_offer_destroy(struct atom_wire *w, uint32_t offer)
{
	send0(w, offer, 2);
	atom_wire_zombie(w, offer);
}

uint32_t atom_primary_mgr_create_source(struct atom_wire *w, uint32_t mgr,
	void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_PRIMARY_SOURCE, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, mgr, 0, &m, id);
}

uint32_t atom_primary_mgr_get_device(struct atom_wire *w, uint32_t mgr,
	uint32_t seat, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_PRIMARY_DEVICE, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, seat);
	return send_new(w, mgr, 1, &m, id);
}

void atom_primary_device_set_selection(struct atom_wire *w, uint32_t dev,
	uint32_t source, uint32_t serial)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, source);
	atom_msg_u32(&m, serial);
	(void)atom_wire_send(w, dev, 0, &m);
}

void atom_primary_source_offer(struct atom_wire *w, uint32_t source,
	const char *mime)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_str(&m, mime);
	(void)atom_wire_send(w, source, 0, &m);
}

void atom_primary_source_destroy(struct atom_wire *w, uint32_t source)
{
	send0(w, source, 1);
	/* A send event still in flight carries a descriptor to drain. */
}

void atom_primary_offer_receive(struct atom_wire *w, uint32_t offer,
	const char *mime, int fd)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_str(&m, mime);
	atom_msg_fd(&m, fd);
	(void)atom_wire_send(w, offer, 0, &m);
}

void atom_primary_offer_destroy(struct atom_wire *w, uint32_t offer)
{
	send0(w, offer, 1);
	atom_wire_zombie(w, offer);
}

void atom_wm_base_pong(struct atom_wire *w, uint32_t wm_base, uint32_t serial)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, serial);
	(void)atom_wire_send(w, wm_base, 3, &m);
}

uint32_t atom_wm_base_get_xdg_surface(struct atom_wire *w, uint32_t wm_base,
	uint32_t surface, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_XDG_SURFACE, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, surface);
	return send_new(w, wm_base, 2, &m, id);
}

void atom_xdg_surface_destroy(struct atom_wire *w, uint32_t xdg_surface)
{
	send0(w, xdg_surface, 0);
	atom_wire_zombie(w, xdg_surface);
}

uint32_t atom_xdg_surface_get_toplevel(struct atom_wire *w, uint32_t xdg_surface,
	void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_XDG_TOPLEVEL, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, xdg_surface, 1, &m, id);
}

void atom_xdg_surface_ack_configure(struct atom_wire *w, uint32_t xdg_surface,
	uint32_t serial)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, serial);
	(void)atom_wire_send(w, xdg_surface, 4, &m);
}

void atom_toplevel_destroy(struct atom_wire *w, uint32_t toplevel)
{
	send0(w, toplevel, 0);
	atom_wire_zombie(w, toplevel);
}

void atom_toplevel_set_title(struct atom_wire *w, uint32_t toplevel,
	const char *title)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_str(&m, title);
	(void)atom_wire_send(w, toplevel, 2, &m);
}

void atom_toplevel_set_app_id(struct atom_wire *w, uint32_t toplevel,
	const char *app_id)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_str(&m, app_id);
	(void)atom_wire_send(w, toplevel, 3, &m);
}

uint32_t atom_viewporter_get_viewport(struct atom_wire *w, uint32_t viewporter,
	uint32_t surface, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_VIEWPORT, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, surface);
	return send_new(w, viewporter, 1, &m, id);
}

void atom_viewport_destroy(struct atom_wire *w, uint32_t viewport)
{
	send0(w, viewport, 0);
	atom_wire_zombie(w, viewport);
}

void atom_viewport_set_destination(struct atom_wire *w, uint32_t viewport,
	int32_t width, int32_t height)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_i32(&m, width);
	atom_msg_i32(&m, height);
	(void)atom_wire_send(w, viewport, 2, &m);
}

uint32_t atom_fractional_get(struct atom_wire *w, uint32_t manager,
	uint32_t surface, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_FRACTIONAL_SCALE, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, surface);
	return send_new(w, manager, 1, &m, id);
}

void atom_fractional_destroy(struct atom_wire *w, uint32_t fractional)
{
	send0(w, fractional, 0);
	atom_wire_zombie(w, fractional);
}

uint32_t atom_text_input_mgr_get(struct atom_wire *w, uint32_t mgr,
	uint32_t seat, void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_TEXT_INPUT, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, seat);
	return send_new(w, mgr, 1, &m, id);
}

void atom_text_input_destroy(struct atom_wire *w, uint32_t ti)
{
	send0(w, ti, 0);
	atom_wire_zombie(w, ti);
}

void atom_text_input_enable(struct atom_wire *w, uint32_t ti)
{
	send0(w, ti, 1);
}

void atom_text_input_disable(struct atom_wire *w, uint32_t ti)
{
	send0(w, ti, 2);
}

void atom_text_input_set_surrounding(struct atom_wire *w, uint32_t ti,
	const char *text, int32_t cursor, int32_t anchor)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_str(&m, text);
	atom_msg_i32(&m, cursor);
	atom_msg_i32(&m, anchor);
	(void)atom_wire_send(w, ti, 3, &m);
}

void atom_text_input_set_change_cause(struct atom_wire *w, uint32_t ti, bool from_ime)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, from_ime ? 0 : 1);
	(void)atom_wire_send(w, ti, 4, &m);
}

void atom_text_input_set_content_type(struct atom_wire *w, uint32_t ti,
	uint32_t hint, uint32_t purpose)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, hint);
	atom_msg_u32(&m, purpose);
	(void)atom_wire_send(w, ti, 5, &m);
}

void atom_text_input_set_cursor_rectangle(struct atom_wire *w, uint32_t ti,
	int32_t x, int32_t y, int32_t width, int32_t height)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_i32(&m, x);
	atom_msg_i32(&m, y);
	atom_msg_i32(&m, width);
	atom_msg_i32(&m, height);
	(void)atom_wire_send(w, ti, 6, &m);
}

void atom_text_input_commit(struct atom_wire *w, uint32_t ti)
{
	send0(w, ti, 7);
}

uint32_t atom_wm_base_create_positioner(struct atom_wire *w, uint32_t wm)
{
	uint32_t id = atom_wire_new_id(w, ATOM_IF_XDG_POSITIONER, NULL);
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	return send_new(w, wm, 1, &m, id);
}

static void positioner_place(struct atom_wire *w, uint32_t id, int width, int height,
	int x, int y, int anchor_width, int anchor_height, bool layer, bool above)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_i32(&m, width);
	atom_msg_i32(&m, height);
	(void)atom_wire_send(w, id, 1, &m);
	atom_msg_init(&m);
	atom_msg_i32(&m, x);
	atom_msg_i32(&m, y);
	atom_msg_i32(&m, anchor_width);
	atom_msg_i32(&m, anchor_height);
	(void)atom_wire_send(w, id, 2, &m);
	atom_msg_init(&m);
	atom_msg_u32(&m, above ? 5 : 6); /* top-left or bottom-left */
	(void)atom_wire_send(w, id, 3, &m);
	atom_msg_init(&m);
	atom_msg_u32(&m, above ? 7 : 8); /* top-right or bottom-right */
	(void)atom_wire_send(w, id, 4, &m);
	atom_msg_init(&m);
	atom_msg_u32(&m, layer ? (1 | 16 | 32) : (1 | 2 | 8)); /* slide x, resize x/y for layers */
	(void)atom_wire_send(w, id, 5, &m);
}

void atom_positioner_place(struct atom_wire *w, uint32_t id, int width, int height,
	int x, int y, int anchor_width, int anchor_height)
{
	positioner_place(w, id, width, height, x, y, anchor_width, anchor_height,
		false, false);
}

void atom_positioner_place_layer(struct atom_wire *w, uint32_t id, int width,
	int height, int x, int y, int anchor_width, int anchor_height, bool above)
{
	positioner_place(w, id, width, height, x, y, anchor_width, anchor_height,
		true, above);
}

void atom_positioner_destroy(struct atom_wire *w, uint32_t id)
{
	send0(w, id, 0);
	atom_wire_zombie(w, id);
}

uint32_t atom_xdg_surface_get_popup(struct atom_wire *w, uint32_t surface,
	uint32_t parent, uint32_t positioner, void *data)
{
	uint32_t id = atom_wire_new_id(w, ATOM_IF_XDG_POPUP, data);
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, parent);
	atom_msg_u32(&m, positioner);
	return send_new(w, surface, 2, &m, id);
}

void atom_popup_grab(struct atom_wire *w, uint32_t id, uint32_t seat, uint32_t serial)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, seat);
	atom_msg_u32(&m, serial);
	(void)atom_wire_send(w, id, 1, &m);
}

void atom_popup_reposition(struct atom_wire *w, uint32_t id,
	uint32_t positioner, uint32_t token)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, positioner);
	atom_msg_u32(&m, token);
	(void)atom_wire_send(w, id, 2, &m);
}

void atom_popup_destroy(struct atom_wire *w, uint32_t id)
{
	send0(w, id, 0);
	atom_wire_zombie(w, id);
}

uint32_t atom_layer_shell_get_layer_surface(struct atom_wire *w, uint32_t shell,
	uint32_t surface, uint32_t output, uint32_t layer, const char *name,
	void *data)
{
	struct atom_msg m;
	uint32_t id = atom_wire_new_id(w, ATOM_IF_LAYER_SURFACE, data);
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	atom_msg_u32(&m, surface);
	atom_msg_u32(&m, output); /* 0 is the null object */
	atom_msg_u32(&m, layer);
	atom_msg_str(&m, name);
	return send_new(w, shell, 0, &m, id);
}

void atom_layer_shell_destroy(struct atom_wire *w, uint32_t shell)
{
	send0(w, shell, 1);
	atom_wire_zombie(w, shell);
}

void atom_layer_surface_set_size(struct atom_wire *w, uint32_t ls,
	uint32_t width, uint32_t height)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, width);
	atom_msg_u32(&m, height);
	(void)atom_wire_send(w, ls, 0, &m);
}

void atom_layer_surface_set_anchor(struct atom_wire *w, uint32_t ls,
	uint32_t anchor)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, anchor);
	(void)atom_wire_send(w, ls, 1, &m);
}

void atom_layer_surface_set_exclusive_zone(struct atom_wire *w, uint32_t ls,
	int32_t zone)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_i32(&m, zone);
	(void)atom_wire_send(w, ls, 2, &m);
}

void atom_layer_surface_set_margin(struct atom_wire *w, uint32_t ls,
	int32_t top, int32_t right, int32_t bottom, int32_t left)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_i32(&m, top);
	atom_msg_i32(&m, right);
	atom_msg_i32(&m, bottom);
	atom_msg_i32(&m, left);
	(void)atom_wire_send(w, ls, 3, &m);
}

void atom_layer_surface_set_keyboard_interactivity(struct atom_wire *w,
	uint32_t ls, uint32_t value)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, value);
	(void)atom_wire_send(w, ls, 4, &m);
}

bool atom_layer_surface_get_popup(struct atom_wire *w, uint32_t ls, uint32_t popup)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, popup);
	return atom_wire_send(w, ls, 5, &m) == 0;
}

void atom_layer_surface_ack_configure(struct atom_wire *w, uint32_t ls,
	uint32_t serial)
{
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, serial);
	(void)atom_wire_send(w, ls, 6, &m);
}

void atom_layer_surface_destroy(struct atom_wire *w, uint32_t ls)
{
	send0(w, ls, 7);
	atom_wire_zombie(w, ls);
}

bool atom_surface_input_empty(struct atom_wire *w, uint32_t compositor, uint32_t surface)
{
	uint32_t id = atom_wire_new_id(w, ATOM_IF_REGION, NULL);
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	if (send_new(w, compositor, 1, &m, id) == 0)
		return false;
	atom_msg_init(&m);
	atom_msg_u32(&m, id);
	int result = atom_wire_send(w, surface, 5, &m);
	send0(w, id, 0);
	atom_wire_zombie(w, id);
	return result == 0;
}
