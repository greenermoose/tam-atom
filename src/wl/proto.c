/* Wayland requests by name. libtam-wire writes the messages and checks
 * their arguments against its protocol tables; the opcodes here are
 * checked against the same tables by tests/test_wire.c. */
#include "atom/proto.h"

#include <stddef.h>
#include <string.h>
#include <tam_wire.h>
#include <tam_wire_cursor_shape_protocol.h>
#include <tam_wire_fractional_protocol.h>
#include <tam_wire_layer_shell_protocol.h>
#include <tam_wire_primary_selection_protocol.h>
#include <tam_wire_protocol.h>
#include <tam_wire_shortcuts_inhibit_protocol.h>
#include <tam_wire_text_input_protocol.h>
#include <tam_wire_viewporter_protocol.h>
#include <tam_wire_xdg_protocol.h>

/* The arguments of a request, and how many there are. */
#define ARGS(...) (const union tam_wire_arg[]){ __VA_ARGS__ }, \
	sizeof((const union tam_wire_arg[]){ __VA_ARGS__ }) / sizeof(union tam_wire_arg)
#define NO_ARGS NULL, 0
#define I(v) { .i = (v) }
#define U(v) { .u = (v) }
#define O(v) { .o = (v) }
#define S(v) { .s = (v) }
#define H(v) { .h = (v) }

/* A request that cannot be queued is dropped. If the connection failed,
 * the next flush or read reports it. */
static void send(struct tam_wire *w, uint32_t object, uint16_t op,
	const union tam_wire_arg *args, size_t n)
{
	(void)tam_wire_send(w, object, op, args, n, NULL);
}

/* A request whose first argument is the object it creates, which gets its
 * parent's version. Returns the new id, or 0. */
static uint32_t create(struct tam_wire *w, uint32_t parent, uint16_t op,
	const struct tam_wire_interface *iface, void *data,
	const union tam_wire_arg *args, size_t n)
{
	const struct tam_wire_object *from = tam_wire_object_get(w, parent);
	union tam_wire_arg all[8];
	if (from == NULL || n >= sizeof(all) / sizeof(all[0]))
		return 0;
	uint32_t id = tam_wire_object_new(w, iface, from->version, data, NULL);
	if (id == 0)
		return 0;
	all[0].n = id;
	if (n > 0)
		memcpy(&all[1], args, n * sizeof(*args));
	if (tam_wire_send(w, parent, op, all, n + 1, NULL) != 0) {
		/* The compositor never saw the id: free it at once. */
		tam_wire_object_ack_delete(w, id);
		return 0;
	}
	return id;
}

/* A request that destroys its object. Later events for it are dropped. */
static void destroy(struct tam_wire *w, uint32_t object, uint16_t op)
{
	send(w, object, op, NO_ARGS);
	tam_wire_object_remove(w, object);
}

uint32_t atom_registry_bind(struct tam_wire *w, uint32_t registry,
	uint32_t name, const struct tam_wire_interface *iface, uint32_t version,
	void *data)
{
	uint32_t id = tam_wire_object_new(w, iface, version, data, NULL);
	if (id == 0)
		return 0;
	/* bind's new id has no fixed interface, so the interface name and
	 * version go before it. */
	if (tam_wire_send(w, registry, 0, ARGS(U(name), S(iface->name),
			U(version), { .n = id }), NULL) != 0) {
		tam_wire_object_ack_delete(w, id);
		return 0;
	}
	return id;
}

uint32_t atom_wl_display_sync(struct tam_wire *w, void *data)
{
	return create(w, 1, 0, &tam_wire_callback_interface, data, NO_ARGS);
}

uint32_t atom_wl_display_get_registry(struct tam_wire *w, void *data)
{
	return create(w, 1, 1, &tam_wire_registry_interface, data, NO_ARGS);
}

uint32_t atom_compositor_create_surface(struct tam_wire *w, uint32_t comp,
	void *data)
{
	return create(w, comp, 0, &tam_wire_surface_interface, data,
		NO_ARGS);
}

void atom_surface_destroy(struct tam_wire *w, uint32_t surface)
{
	destroy(w, surface, 0);
}

void atom_surface_attach(struct tam_wire *w, uint32_t surface, uint32_t buffer)
{
	send(w, surface, 1, ARGS(O(buffer), I(0), I(0)));
}

void atom_surface_damage_buffer(struct tam_wire *w, uint32_t surface,
	int32_t x, int32_t y, int32_t width, int32_t height)
{
	send(w, surface, 9, ARGS(I(x), I(y), I(width), I(height)));
}

void atom_surface_set_buffer_scale(struct tam_wire *w, uint32_t surface,
	int32_t scale)
{
	send(w, surface, 8, ARGS(I(scale)));
}

uint32_t atom_surface_frame(struct tam_wire *w, uint32_t surface, void *data)
{
	return create(w, surface, 3, &tam_wire_callback_interface, data,
		NO_ARGS);
}

void atom_surface_commit(struct tam_wire *w, uint32_t surface)
{
	send(w, surface, 6, NO_ARGS);
}

uint32_t atom_shm_create_pool(struct tam_wire *w, uint32_t shm, int fd,
	int32_t size)
{
	return create(w, shm, 0, &tam_wire_shm_pool_interface, NULL,
		ARGS(H(fd), I(size)));
}

uint32_t atom_shm_pool_create_buffer(struct tam_wire *w, uint32_t pool,
	int32_t offset, int32_t width, int32_t height, int32_t stride,
	uint32_t format, void *data)
{
	return create(w, pool, 0, &tam_wire_buffer_interface, data,
		ARGS(I(offset), I(width), I(height), I(stride), U(format)));
}

void atom_shm_pool_destroy(struct tam_wire *w, uint32_t pool)
{
	destroy(w, pool, 1);
}

void atom_buffer_destroy(struct tam_wire *w, uint32_t buffer)
{
	destroy(w, buffer, 0);
}

uint32_t atom_seat_get_pointer(struct tam_wire *w, uint32_t seat, void *data)
{
	return create(w, seat, 0, &tam_wire_pointer_interface, data,
		NO_ARGS);
}

void atom_pointer_release(struct tam_wire *w, uint32_t pointer)
{
	destroy(w, pointer, 1);
}

uint32_t atom_seat_get_keyboard(struct tam_wire *w, uint32_t seat, void *data)
{
	return create(w, seat, 1, &tam_wire_keyboard_interface, data,
		NO_ARGS);
}

void atom_keyboard_release(struct tam_wire *w, uint32_t keyboard)
{
	destroy(w, keyboard, 0);
}

uint32_t atom_shortcuts_inhibit_create(struct tam_wire *w, uint32_t mgr,
	uint32_t surface, uint32_t seat, void *data)
{
	return create(w, mgr, 1, &tam_wire_zwp_keyboard_shortcuts_inhibitor_v1_interface, data,
		ARGS(O(surface), O(seat)));
}

void atom_shortcuts_inhibit_destroy(struct tam_wire *w, uint32_t inhibitor)
{
	destroy(w, inhibitor, 0);
}

void atom_shortcuts_inhibit_mgr_destroy(struct tam_wire *w, uint32_t mgr)
{
	destroy(w, mgr, 0);
}

uint32_t atom_cursor_shape_get_pointer(struct tam_wire *w, uint32_t mgr,
	uint32_t pointer, void *data)
{
	return create(w, mgr, 1, &tam_wire_wp_cursor_shape_device_v1_interface, data,
		ARGS(O(pointer)));
}

void atom_cursor_shape_set(struct tam_wire *w, uint32_t dev, uint32_t serial,
	uint32_t shape)
{
	send(w, dev, 1, ARGS(U(serial), U(shape)));
}

void atom_cursor_shape_destroy(struct tam_wire *w, uint32_t dev)
{
	destroy(w, dev, 0);
}

uint32_t atom_data_mgr_create_source(struct tam_wire *w, uint32_t mgr,
	void *data)
{
	return create(w, mgr, 0, &tam_wire_data_source_interface, data,
		NO_ARGS);
}

uint32_t atom_data_mgr_get_device(struct tam_wire *w, uint32_t mgr,
	uint32_t seat, void *data)
{
	return create(w, mgr, 1, &tam_wire_data_device_interface, data,
		ARGS(O(seat)));
}

void atom_data_device_set_selection(struct tam_wire *w, uint32_t dev,
	uint32_t source, uint32_t serial)
{
	send(w, dev, 1, ARGS(O(source), U(serial)));
}

void atom_data_source_offer(struct tam_wire *w, uint32_t source,
	const char *mime)
{
	send(w, source, 0, ARGS(S(mime)));
}

void atom_data_source_destroy(struct tam_wire *w, uint32_t source)
{
	destroy(w, source, 1);
}

void atom_data_offer_receive(struct tam_wire *w, uint32_t offer,
	const char *mime, int fd)
{
	send(w, offer, 1, ARGS(S(mime), H(fd)));
}

void atom_data_offer_destroy(struct tam_wire *w, uint32_t offer)
{
	destroy(w, offer, 2);
}

uint32_t atom_primary_mgr_create_source(struct tam_wire *w, uint32_t mgr,
	void *data)
{
	return create(w, mgr, 0, &tam_wire_zwp_primary_selection_source_v1_interface, data,
		NO_ARGS);
}

uint32_t atom_primary_mgr_get_device(struct tam_wire *w, uint32_t mgr,
	uint32_t seat, void *data)
{
	return create(w, mgr, 1, &tam_wire_zwp_primary_selection_device_v1_interface, data,
		ARGS(O(seat)));
}

void atom_primary_device_set_selection(struct tam_wire *w, uint32_t dev,
	uint32_t source, uint32_t serial)
{
	send(w, dev, 0, ARGS(O(source), U(serial)));
}

void atom_primary_source_offer(struct tam_wire *w, uint32_t source,
	const char *mime)
{
	send(w, source, 0, ARGS(S(mime)));
}

void atom_primary_source_destroy(struct tam_wire *w, uint32_t source)
{
	destroy(w, source, 1);
}

void atom_primary_offer_receive(struct tam_wire *w, uint32_t offer,
	const char *mime, int fd)
{
	send(w, offer, 0, ARGS(S(mime), H(fd)));
}

void atom_primary_offer_destroy(struct tam_wire *w, uint32_t offer)
{
	destroy(w, offer, 1);
}

void atom_wm_base_pong(struct tam_wire *w, uint32_t wm_base, uint32_t serial)
{
	send(w, wm_base, 3, ARGS(U(serial)));
}

uint32_t atom_wm_base_get_xdg_surface(struct tam_wire *w, uint32_t wm_base,
	uint32_t surface, void *data)
{
	return create(w, wm_base, 2, &tam_wire_xdg_surface_interface, data,
		ARGS(O(surface)));
}

void atom_xdg_surface_destroy(struct tam_wire *w, uint32_t xdg_surface)
{
	destroy(w, xdg_surface, 0);
}

uint32_t atom_xdg_surface_get_toplevel(struct tam_wire *w,
	uint32_t xdg_surface, void *data)
{
	return create(w, xdg_surface, 1, &tam_wire_xdg_toplevel_interface, data,
		NO_ARGS);
}

void atom_xdg_surface_ack_configure(struct tam_wire *w, uint32_t xdg_surface,
	uint32_t serial)
{
	send(w, xdg_surface, 4, ARGS(U(serial)));
}

void atom_toplevel_destroy(struct tam_wire *w, uint32_t toplevel)
{
	destroy(w, toplevel, 0);
}

void atom_toplevel_set_title(struct tam_wire *w, uint32_t toplevel,
	const char *title)
{
	send(w, toplevel, 2, ARGS(S(title)));
}

void atom_toplevel_set_app_id(struct tam_wire *w, uint32_t toplevel,
	const char *app_id)
{
	send(w, toplevel, 3, ARGS(S(app_id)));
}

uint32_t atom_viewporter_get_viewport(struct tam_wire *w, uint32_t viewporter,
	uint32_t surface, void *data)
{
	return create(w, viewporter, 1, &tam_wire_wp_viewport_interface, data,
		ARGS(O(surface)));
}

void atom_viewport_destroy(struct tam_wire *w, uint32_t viewport)
{
	destroy(w, viewport, 0);
}

void atom_viewport_set_destination(struct tam_wire *w, uint32_t viewport,
	int32_t width, int32_t height)
{
	send(w, viewport, 2, ARGS(I(width), I(height)));
}

uint32_t atom_fractional_get(struct tam_wire *w, uint32_t manager,
	uint32_t surface, void *data)
{
	return create(w, manager, 1, &tam_wire_wp_fractional_scale_v1_interface, data,
		ARGS(O(surface)));
}

void atom_fractional_destroy(struct tam_wire *w, uint32_t fractional)
{
	destroy(w, fractional, 0);
}

uint32_t atom_text_input_mgr_get(struct tam_wire *w, uint32_t mgr,
	uint32_t seat, void *data)
{
	return create(w, mgr, 1, &tam_wire_zwp_text_input_v3_interface, data,
		ARGS(O(seat)));
}

void atom_text_input_destroy(struct tam_wire *w, uint32_t ti)
{
	destroy(w, ti, 0);
}

void atom_text_input_enable(struct tam_wire *w, uint32_t ti)
{
	send(w, ti, 1, NO_ARGS);
}

void atom_text_input_disable(struct tam_wire *w, uint32_t ti)
{
	send(w, ti, 2, NO_ARGS);
}

void atom_text_input_set_surrounding(struct tam_wire *w, uint32_t ti,
	const char *text, int32_t cursor, int32_t anchor)
{
	send(w, ti, 3, ARGS(S(text), I(cursor), I(anchor)));
}

void atom_text_input_set_change_cause(struct tam_wire *w, uint32_t ti,
	bool from_ime)
{
	send(w, ti, 4, ARGS(U(from_ime ? 0 : 1)));
}

void atom_text_input_set_content_type(struct tam_wire *w, uint32_t ti,
	uint32_t hint, uint32_t purpose)
{
	send(w, ti, 5, ARGS(U(hint), U(purpose)));
}

void atom_text_input_set_cursor_rectangle(struct tam_wire *w, uint32_t ti,
	int32_t x, int32_t y, int32_t width, int32_t height)
{
	send(w, ti, 6, ARGS(I(x), I(y), I(width), I(height)));
}

void atom_text_input_commit(struct tam_wire *w, uint32_t ti)
{
	send(w, ti, 7, NO_ARGS);
}

uint32_t atom_wm_base_create_positioner(struct tam_wire *w, uint32_t wm)
{
	return create(w, wm, 1, &tam_wire_xdg_positioner_interface, NULL, NO_ARGS);
}

static void positioner_place(struct tam_wire *w, uint32_t id, int width, int height,
	int x, int y, int anchor_width, int anchor_height, bool layer, bool above)
{
	send(w, id, 1, ARGS(I(width), I(height)));
	send(w, id, 2, ARGS(I(x), I(y), I(anchor_width), I(anchor_height)));
	send(w, id, 3, ARGS(U(above ? 5 : 6))); /* top-left or bottom-left */
	send(w, id, 4, ARGS(U(above ? 7 : 8))); /* top-right or bottom-right */
	/* Slide x, and resize x and y for layers. */
	send(w, id, 5, ARGS(U(layer ? (1 | 16 | 32) : (1 | 2 | 8))));
}

void atom_positioner_place(struct tam_wire *w, uint32_t id, int width, int height,
	int x, int y, int anchor_width, int anchor_height)
{
	positioner_place(w, id, width, height, x, y, anchor_width, anchor_height,
		false, false);
}

void atom_positioner_place_layer(struct tam_wire *w, uint32_t id, int width,
	int height, int x, int y, int anchor_width, int anchor_height, bool above)
{
	positioner_place(w, id, width, height, x, y, anchor_width, anchor_height,
		true, above);
}

void atom_positioner_destroy(struct tam_wire *w, uint32_t id)
{
	destroy(w, id, 0);
}

uint32_t atom_xdg_surface_get_popup(struct tam_wire *w, uint32_t surface,
	uint32_t parent, uint32_t positioner, void *data)
{
	return create(w, surface, 2, &tam_wire_xdg_popup_interface, data,
		ARGS(O(parent), O(positioner)));
}

void atom_popup_grab(struct tam_wire *w, uint32_t id, uint32_t seat,
	uint32_t serial)
{
	send(w, id, 1, ARGS(O(seat), U(serial)));
}

void atom_popup_reposition(struct tam_wire *w, uint32_t id,
	uint32_t positioner, uint32_t token)
{
	send(w, id, 2, ARGS(O(positioner), U(token)));
}

void atom_popup_destroy(struct tam_wire *w, uint32_t id)
{
	destroy(w, id, 0);
}

uint32_t atom_layer_shell_get_layer_surface(struct tam_wire *w,
	uint32_t shell, uint32_t surface, uint32_t output, uint32_t layer,
	const char *name, void *data)
{
	return create(w, shell, 0, &tam_wire_zwlr_layer_surface_v1_interface, data,
		ARGS(O(surface), O(output), U(layer), S(name)));
}

void atom_layer_shell_destroy(struct tam_wire *w, uint32_t shell)
{
	destroy(w, shell, 1);
}

void atom_layer_surface_set_size(struct tam_wire *w, uint32_t ls,
	uint32_t width, uint32_t height)
{
	send(w, ls, 0, ARGS(U(width), U(height)));
}

void atom_layer_surface_set_anchor(struct tam_wire *w, uint32_t ls,
	uint32_t anchor)
{
	send(w, ls, 1, ARGS(U(anchor)));
}

void atom_layer_surface_set_exclusive_zone(struct tam_wire *w, uint32_t ls,
	int32_t zone)
{
	send(w, ls, 2, ARGS(I(zone)));
}

void atom_layer_surface_set_margin(struct tam_wire *w, uint32_t ls,
	int32_t top, int32_t right, int32_t bottom, int32_t left)
{
	send(w, ls, 3, ARGS(I(top), I(right), I(bottom), I(left)));
}

void atom_layer_surface_set_keyboard_interactivity(struct tam_wire *w,
	uint32_t ls, uint32_t value)
{
	send(w, ls, 4, ARGS(U(value)));
}

bool atom_layer_surface_get_popup(struct tam_wire *w, uint32_t ls,
	uint32_t popup)
{
	return tam_wire_send(w, ls, 5, ARGS(O(popup)), NULL) == 0;
}

void atom_layer_surface_ack_configure(struct tam_wire *w, uint32_t ls,
	uint32_t serial)
{
	send(w, ls, 6, ARGS(U(serial)));
}

void atom_layer_surface_destroy(struct tam_wire *w, uint32_t ls)
{
	destroy(w, ls, 7);
}

bool atom_surface_input_empty(struct tam_wire *w, uint32_t compositor, uint32_t surface)
{
	uint32_t id = create(w, compositor, 1, &tam_wire_region_interface, NULL,
		NO_ARGS);
	if (id == 0)
		return false;
	bool sent = tam_wire_send(w, surface, 5, ARGS(O(id)), NULL) == 0;
	destroy(w, id, 0);
	return sent;
}
