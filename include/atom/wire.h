/* The Wayland wire protocol, client side: one socket, message framing,
 * object ids and file-descriptor passing. No libwayland. */
#ifndef ATOM_WIRE_H
#define ATOM_WIRE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* libwayland's own limit on one message, header included. */
#define ATOM_WIRE_MSG_MAX 4096
#define ATOM_WIRE_BUF 16384
#define ATOM_WIRE_FDS 28
/* Object ids are reused after delete_id, so they stay small and an array
 * indexed by id is enough. Server-allocated ids (>= 0xff000000) live in
 * a small table. */
#define ATOM_WIRE_OBJECTS 1024
#define ATOM_WIRE_SERVER_ID_START 0xff000000u
#define ATOM_WIRE_SERVER_OBJECTS 64

/* The interfaces tam-atom speaks. ATOM_IF_NONE marks a free id. */
enum atom_iface {
	ATOM_IF_NONE = 0,
	ATOM_IF_DISPLAY,
	ATOM_IF_REGISTRY,
	ATOM_IF_CALLBACK,
	ATOM_IF_COMPOSITOR,
	ATOM_IF_SURFACE,
	ATOM_IF_SHM,
	ATOM_IF_SHM_POOL,
	ATOM_IF_BUFFER,
	ATOM_IF_SEAT,
	ATOM_IF_KEYBOARD,
	ATOM_IF_POINTER,
	ATOM_IF_WM_BASE,
	ATOM_IF_XDG_SURFACE,
	ATOM_IF_XDG_TOPLEVEL,
	ATOM_IF_REGION,
	ATOM_IF_XDG_POSITIONER,
	ATOM_IF_XDG_POPUP,
	ATOM_IF_VIEWPORTER,
	ATOM_IF_VIEWPORT,
	ATOM_IF_FRACTIONAL_MANAGER,
	ATOM_IF_FRACTIONAL_SCALE,
	ATOM_IF_CURSOR_SHAPE_MGR,
	ATOM_IF_CURSOR_SHAPE_DEV,
	ATOM_IF_DATA_DEVICE_MGR,
	ATOM_IF_DATA_DEVICE,
	ATOM_IF_DATA_SOURCE,
	ATOM_IF_DATA_OFFER,
	ATOM_IF_PRIMARY_MGR,
	ATOM_IF_PRIMARY_DEVICE,
	ATOM_IF_PRIMARY_SOURCE,
	ATOM_IF_PRIMARY_OFFER,
	ATOM_IF_TEXT_INPUT_MGR,
	ATOM_IF_TEXT_INPUT,
	ATOM_IF_OUTPUT,
	ATOM_IF_LAYER_SHELL,
	ATOM_IF_LAYER_SURFACE,
	/* Destroyed by us, waiting for the server's delete_id. */
	ATOM_IF_SHORTCUTS_INHIBIT_MGR,
	ATOM_IF_SHORTCUTS_INHIBITOR,
	ATOM_IF_ZOMBIE
};

struct atom_object {
	enum atom_iface iface;
	void *data;
};

struct atom_wire {
	int fd;
	unsigned char in[ATOM_WIRE_BUF];
	size_t in_off; /* start of the first message not yet taken */
	size_t in_len;
	int in_fds[ATOM_WIRE_FDS];
	size_t in_nfds;
	unsigned char out[ATOM_WIRE_BUF];
	size_t out_len;
	int out_fds[ATOM_WIRE_FDS];
	size_t out_nfds;
	struct atom_object objects[ATOM_WIRE_OBJECTS];
	struct {
		uint32_t id;
		struct atom_object obj;
	} server_objects[ATOM_WIRE_SERVER_OBJECTS];
	uint32_t next_id;
	bool failed;
};

/* One message being built. Arguments are 32-bit words. */
struct atom_msg {
	uint32_t words[ATOM_WIRE_MSG_MAX / 4];
	size_t nwords;
	int fds[4];
	size_t nfds;
	bool overflow;
};

/* One received message being decoded. Any read past the end, or any
 * malformed string, sets bad; the caller checks it once at the end. */
struct atom_wire_event {
	uint32_t object;
	uint16_t opcode;
	const unsigned char *args;
	size_t len;
	size_t pos;
	struct atom_wire *wire;
	bool bad;
};

/* Initialise on an already connected socket (used by the tests). */
void atom_wire_init(struct atom_wire *w, int fd);
/* Connect to $XDG_RUNTIME_DIR/$WAYLAND_DISPLAY (default wayland-0), or an
 * absolute $WAYLAND_DISPLAY. Returns 0, or -1 with a message in err. */
int atom_wire_connect(struct atom_wire *w, char *err, size_t errlen);
void atom_wire_close(struct atom_wire *w);

/* Allocate a client object id for iface. Returns 0 when none are left. */
uint32_t atom_wire_new_id(struct atom_wire *w, enum atom_iface iface, void *data);
/* Register a server-created object id (>= ATOM_WIRE_SERVER_ID_START). */
void atom_wire_server_id(struct atom_wire *w, uint32_t id, enum atom_iface iface,
	void *data);
/* The server confirmed the id is gone (wl_display.delete_id). */
void atom_wire_free_id(struct atom_wire *w, uint32_t id);
/* We destroyed the object; ignore its events until delete_id. */
void atom_wire_zombie(struct atom_wire *w, uint32_t id);
const struct atom_object *atom_wire_object(const struct atom_wire *w, uint32_t id);

void atom_msg_init(struct atom_msg *m);
void atom_msg_u32(struct atom_msg *m, uint32_t v);
void atom_msg_i32(struct atom_msg *m, int32_t v);
void atom_msg_str(struct atom_msg *m, const char *s);
void atom_msg_fd(struct atom_msg *m, int fd);
/* Queue a request. The fds in m are duplicated, so the caller keeps its
 * own. Returns 0, or -1 when the queue is full even after a flush. */
int atom_wire_send(struct atom_wire *w, uint32_t object, uint16_t opcode,
	const struct atom_msg *m);
/* Write queued requests. Returns 0 when all are written, 1 when the
 * socket is full (poll for POLLOUT), -1 on error. */
int atom_wire_flush(struct atom_wire *w);
bool atom_wire_pending(const struct atom_wire *w);

/* Read what the socket has. Returns bytes read (0 at EOF), or -1 on error
 * (errno EAGAIN when nothing was ready). */
long atom_wire_read(struct atom_wire *w);
/* Take the next complete message. Returns 1 with ev filled, 0 when no
 * complete message is buffered, -1 on a malformed header. ev points into
 * the buffer and is valid until the next call. */
int atom_wire_next(struct atom_wire *w, struct atom_wire_event *ev);

uint32_t atom_ev_u32(struct atom_wire_event *ev);
int32_t atom_ev_i32(struct atom_wire_event *ev);
/* NULL for a null string. A string without its NUL marks ev bad. */
const char *atom_ev_str(struct atom_wire_event *ev);
const void *atom_ev_array(struct atom_wire_event *ev, size_t *len);
/* The next received descriptor, or -1 (and bad) when none arrived. The
 * caller owns it. */
int atom_ev_fd(struct atom_wire_event *ev);

#endif
