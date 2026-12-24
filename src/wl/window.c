/* Shared Wayland display connection and per-window xdg-shell toplevels:
 * registry, seat focus routing, clipboard/primary, IME, and frame pacing. */
#include "atom/wl.h"

#include <signal.h>
#include <stdbool.h>
#include <tam.h>
#include <sys/wait.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "atom/proto.h"

static uint32_t min_u32(uint32_t a, uint32_t b)
{
	return a < b ? a : b;
}

/* Common to toplevels, popups and layer surfaces. */
static void init_window(struct atom_wl_window *win, struct atom_wl_display *dpy,
	const struct atom_wl_window_events *ev, void *ud)
{
	memset(win, 0, sizeof(*win));
	win->dpy = dpy;
	win->buffer_scale = 1;
	win->sent_buffer_scale = 1;
	win->cursor_shape = ATOM_CURSOR_SHAPE_DEFAULT;
	win->ev = ev;
	win->ud = ud;
}

static struct atom_wl_window *surface_window(const struct atom_wl_display *dpy,
	uint32_t surface_id)
{
	const struct atom_object *obj = atom_wire_object(&dpy->wire, surface_id);
	if (obj == NULL || obj->iface != ATOM_IF_SURFACE)
		return NULL;
	return obj->data;
}

static void on_global(struct atom_wl_display *dpy, struct atom_wire_event *ev)
{
	uint32_t name = atom_ev_u32(ev);
	const char *iface = atom_ev_str(ev);
	uint32_t version = atom_ev_u32(ev);
	struct atom_wire *w = &dpy->wire;

	if (ev->bad || iface == NULL)
		return;
	if (strcmp(iface, "wl_compositor") == 0 && dpy->compositor == 0) {
		if (version >= 4) {
			dpy->compositor_version = min_u32(version, 6);
			dpy->compositor = atom_registry_bind(w, dpy->registry,
				name, iface, dpy->compositor_version,
				ATOM_IF_COMPOSITOR, dpy);
		}
	} else if (strcmp(iface, "wl_shm") == 0 && dpy->shm == 0) {
		dpy->shm = atom_registry_bind(w, dpy->registry, name, iface, 1,
			ATOM_IF_SHM, dpy);
	} else if (strcmp(iface, "wl_seat") == 0 && dpy->seat == 0) {
		dpy->seat_version = min_u32(version, 8);
		dpy->seat = atom_registry_bind(w, dpy->registry, name, iface,
			dpy->seat_version, ATOM_IF_SEAT, dpy);
	} else if (strcmp(iface, "xdg_wm_base") == 0 && dpy->wm_base == 0) {
		dpy->wm_base_version = min_u32(version, 3);
		dpy->wm_base = atom_registry_bind(w, dpy->registry, name, iface,
			dpy->wm_base_version, ATOM_IF_WM_BASE, dpy);
	} else if (strcmp(iface, "zwlr_layer_shell_v1") == 0 &&
		   dpy->layer_shell == 0) {
		dpy->layer_shell = atom_registry_bind(w, dpy->registry, name,
			iface, min_u32(version, 4), ATOM_IF_LAYER_SHELL, dpy);
	} else if (strcmp(iface, "wl_output") == 0 &&
		   dpy->noutputs < ATOM_WL_OUTPUTS) {
		uint32_t id = atom_registry_bind(w, dpy->registry, name, iface,
			min_u32(version, 4), ATOM_IF_OUTPUT, dpy);
		if (id != 0) {
			struct atom_wl_output *o =
				&dpy->outputs[dpy->noutputs++];
			memset(o, 0, sizeof(*o));
			o->global = name;
			o->id = id;
			o->scale = 1;
		}
	} else if (strcmp(iface, "wp_viewporter") == 0 && dpy->viewporter == 0) {
		dpy->viewporter = atom_registry_bind(w, dpy->registry, name,
			iface, 1, ATOM_IF_VIEWPORTER, dpy);
	} else if (strcmp(iface, "wp_fractional_scale_manager_v1") == 0 &&
		   dpy->fractional_manager == 0) {
		dpy->fractional_manager = atom_registry_bind(w, dpy->registry,
			name, iface, 1, ATOM_IF_FRACTIONAL_MANAGER, dpy);
	} else if (strcmp(iface, "wp_cursor_shape_manager_v1") == 0 &&
		   dpy->cursor_shape_mgr == 0) {
		dpy->cursor_shape_mgr = atom_registry_bind(w, dpy->registry, name,
			iface, 1, ATOM_IF_CURSOR_SHAPE_MGR, dpy);
	} else if (strcmp(iface, "zwp_keyboard_shortcuts_inhibit_manager_v1") == 0 &&
		   dpy->shortcuts_inhibit_mgr == 0) {
		dpy->shortcuts_inhibit_mgr = atom_registry_bind(w, dpy->registry,
			name, iface, 1, ATOM_IF_SHORTCUTS_INHIBIT_MGR, dpy);
	} else if (strcmp(iface, "wl_data_device_manager") == 0 &&
		   dpy->data_mgr == 0) {
		dpy->data_mgr = atom_registry_bind(w, dpy->registry, name, iface,
			min_u32(version, 3), ATOM_IF_DATA_DEVICE_MGR, dpy);
	} else if (strcmp(iface, "zwp_primary_selection_device_manager_v1") == 0 &&
		   dpy->primary_mgr == 0) {
		dpy->primary_mgr = atom_registry_bind(w, dpy->registry, name,
			iface, 1, ATOM_IF_PRIMARY_MGR, dpy);
	} else if (strcmp(iface, "zwp_text_input_manager_v3") == 0 &&
		   dpy->text_input_mgr == 0) {
		dpy->text_input_mgr = atom_registry_bind(w, dpy->registry, name,
			iface, 1, ATOM_IF_TEXT_INPUT_MGR, dpy);
	}
}

static int on_display(struct atom_wl_display *dpy, struct atom_wire_event *ev)
{
	if (ev->opcode == ATOM_DISPLAY_ERROR) {
		uint32_t object = atom_ev_u32(ev);
		uint32_t code = atom_ev_u32(ev);
		const char *msg = atom_ev_str(ev);
		snprintf(dpy->err, sizeof(dpy->err),
			"compositor reported error %u on object %u: %s", code,
			object, msg != NULL ? msg : "(no message)");
		return -1;
	}
	if (ev->opcode == ATOM_DISPLAY_DELETE_ID) {
		uint32_t id = atom_ev_u32(ev);
		if (!ev->bad)
			atom_wire_free_id(&dpy->wire, id);
	}
	return 0;
}

static void update_shortcuts_active(struct atom_wl_window *win)
{
	bool active = win->shortcuts_confirmed && win->dpy->kbd_focus == win;
	if (win->shortcuts_active == active)
		return;
	win->shortcuts_active = active;
	if (win->ev != NULL && win->ev->shortcuts_inhibit_changed != NULL)
		win->ev->shortcuts_inhibit_changed(win->ud);
}

static void lose_keyboard_focus(struct atom_wl_display *dpy)
{
	struct atom_wl_window *win = dpy->kbd_focus;
	dpy->kbd_focus = NULL;
	if (win == NULL)
		return;
	uint32_t surface = win->surface;
	win->shortcuts_confirmed = false;
	if (win->ev->focus_out != NULL)
		win->ev->focus_out(win->ud);
	win = surface_window(dpy, surface);
	if (win != NULL)
		update_shortcuts_active(win);
}

/* Read the keymap the compositor sent. The text is untrusted: its size is
 * bounded and libtam accepts only maps it wrote itself. pread rather than
 * mmap, so a file that shrinks cannot fault us. */
static void take_keymap(struct atom_wl_display *dpy, uint32_t format, int fd,
	uint32_t size)
{
	struct tam_keymap km = {0};
	struct tam_keymap_error err = { .message = "no readable XKB text" };
	bool ok = false;
	char *text = NULL;
	if (format == 1 && fd >= 0 && size > 0 && size <= TAM_KEYMAP_XKB_V1_MAX_SIZE)
		text = malloc(size);
	if (text != NULL) {
		size_t got = 0;
		while (got < size) {
			ssize_t n = pread(fd, text + got, size - got, (off_t)got);
			if (n < 0 && errno == EINTR)
				continue;
			if (n <= 0)
				break;
			got += (size_t)n;
		}
		ok = got == size &&
			tam_keymap_from_xkb_v1(&km, text, size, &err) == TAM_KEYMAP_OK;
		free(text);
	}
	if (!ok) {
		memset(&km, 0, sizeof(km));
		if (!dpy->keymap_warned)
			tam_log_warn("unknown keymap, typing US: %s", err.message);
		dpy->keymap_warned = true;
	}
	dpy->keymap = km;
}

static void on_keyboard(struct atom_wl_display *dpy, struct atom_wire_event *ev)
{
	switch (ev->opcode) {
	case ATOM_KEYBOARD_KEYMAP: {
		uint32_t format = atom_ev_u32(ev);
		int fd = atom_ev_fd(ev);
		uint32_t size = atom_ev_u32(ev);
		if (!ev->bad)
			take_keymap(dpy, format, fd, size);
		if (fd >= 0)
			close(fd);
		break;
	}
	case ATOM_KEYBOARD_ENTER: {
		size_t len;
		(void)atom_ev_u32(ev); /* serial */
		uint32_t surf = atom_ev_u32(ev);
		const void *keys = atom_ev_array(ev, &len);
		if (ev->bad)
			break;
		struct atom_wl_window *win = surface_window(dpy, surf);
		if (dpy->kbd_focus != win)
			lose_keyboard_focus(dpy);
		win = surface_window(dpy, surf);
		dpy->kbd_focus = win;
		if (win == NULL)
			break;
		uint32_t codes[64];
		size_t n = len / 4 < 64 ? len / 4 : 64;
		memcpy(codes, keys, n * 4);
		if (win->ev->focus_in != NULL)
			win->ev->focus_in(win->ud, codes, n);
		win = surface_window(dpy, surf);
		if (win != NULL)
			update_shortcuts_active(win);
		break;
	}
	case ATOM_KEYBOARD_LEAVE: {
		(void)atom_ev_u32(ev); /* serial */
		(void)atom_ev_u32(ev); /* surface */
		if (!ev->bad)
			lose_keyboard_focus(dpy);
		break;
	}
	case ATOM_KEYBOARD_KEY: {
		uint32_t serial = atom_ev_u32(ev);
		(void)atom_ev_u32(ev); /* time */
		uint32_t code = atom_ev_u32(ev);
		uint32_t state = atom_ev_u32(ev);
		/* state 2 is "repeated" (wl_seat v10); we repeat ourselves. */
		if (!ev->bad && state != 2) {
			if (state == 1)
				dpy->last_serial = serial;
			struct atom_wl_window *win = dpy->kbd_focus;
			if (win != NULL && win->ev->key != NULL) {
				dpy->input_serial = state == 1 ? serial : 0;
				win->ev->key(win->ud, code, state == 1);
				dpy->input_serial = 0;
			}
		}
		break;
	}
	case ATOM_KEYBOARD_MODIFIERS: {
		(void)atom_ev_u32(ev);
		uint32_t depressed = atom_ev_u32(ev);
		(void)atom_ev_u32(ev); /* latched */
		uint32_t locked = atom_ev_u32(ev);
		uint32_t group = atom_ev_u32(ev);
		if (!ev->bad)
			dpy->group = group;
		struct atom_wl_window *win = dpy->kbd_focus;
		if (!ev->bad && win != NULL && win->ev->modifiers != NULL)
			win->ev->modifiers(win->ud, depressed, locked);
		break;
	}
	case ATOM_KEYBOARD_REPEAT_INFO: {
		int32_t rate = atom_ev_i32(ev);
		int32_t delay = atom_ev_i32(ev);
		if (!ev->bad) {
			dpy->repeat_rate = rate > 1000 ? 1000 : rate;
			dpy->repeat_delay = delay < 0 ? 0 : delay;
			struct atom_wl_window *win = dpy->kbd_focus;
			if (win != NULL && win->ev->repeat_info != NULL)
				win->ev->repeat_info(win->ud, dpy->repeat_rate,
					dpy->repeat_delay);
		}
		break;
	}
	}
}

static void on_pointer(struct atom_wl_display *dpy, struct atom_wire_event *ev)
{
	switch (ev->opcode) {
	case ATOM_POINTER_ENTER: {
		uint32_t serial = atom_ev_u32(ev);
		uint32_t surf = atom_ev_u32(ev);
		double x = (double)atom_ev_i32(ev) / 256.0;
		double y = (double)atom_ev_i32(ev) / 256.0;
		if (ev->bad)
			break;
		struct atom_wl_window *win = surface_window(dpy, surf);
		if (dpy->ptr_focus != NULL && dpy->ptr_focus != win &&
		    dpy->ptr_focus->ev->pointer_leave != NULL)
			dpy->ptr_focus->ev->pointer_leave(dpy->ptr_focus->ud);
		dpy->ptr_focus = win;
		dpy->pointer_enter_serial = serial;
		if (win == NULL)
			break;
		if (dpy->cursor_shape_dev != 0 && win->cursor_shape != 0)
			atom_cursor_shape_set(&dpy->wire, dpy->cursor_shape_dev,
				serial, win->cursor_shape);
		if (win->ev->pointer_enter != NULL)
			win->ev->pointer_enter(win->ud, x, y);
		break;
	}
	case ATOM_POINTER_LEAVE: {
		(void)atom_ev_u32(ev); /* serial */
		(void)atom_ev_u32(ev); /* surface */
		struct atom_wl_window *win = dpy->ptr_focus;
		dpy->ptr_focus = NULL;
		dpy->pointer_enter_serial = 0;
		dpy->axis_pending[0] = dpy->axis_pending[1] = false;
		dpy->axis_val[0] = dpy->axis_val[1] = 0;
		dpy->axis_v120[0] = dpy->axis_v120[1] = 0;
		if (!ev->bad && win != NULL && win->ev->pointer_leave != NULL)
			win->ev->pointer_leave(win->ud);
		break;
	}
	case ATOM_POINTER_MOTION: {
		(void)atom_ev_u32(ev); /* time */
		double x = (double)atom_ev_i32(ev) / 256.0;
		double y = (double)atom_ev_i32(ev) / 256.0;
		struct atom_wl_window *win = dpy->ptr_focus;
		if (!ev->bad && win != NULL && win->ev->pointer_motion != NULL)
			win->ev->pointer_motion(win->ud, x, y);
		break;
	}
	case ATOM_POINTER_BUTTON: {
		uint32_t serial = atom_ev_u32(ev);
		uint32_t time = atom_ev_u32(ev);
		uint32_t button = atom_ev_u32(ev);
		uint32_t state = atom_ev_u32(ev);
		if (!ev->bad) {
			if (state == 1)
				dpy->last_serial = serial;
			struct atom_wl_window *win = dpy->ptr_focus;
			if (win != NULL && win->ev->pointer_button != NULL) {
				dpy->input_serial = state == 1 ? serial : 0;
				win->ev->pointer_button(win->ud, button,
					state == 1, time);
				dpy->input_serial = 0;
			}
		}
		break;
	}
	case ATOM_POINTER_AXIS: {
		(void)atom_ev_u32(ev); /* time */
		uint32_t axis = atom_ev_u32(ev);
		double val = (double)atom_ev_i32(ev) / 256.0;
		if (!ev->bad && axis < 2) {
			struct atom_wl_window *win = dpy->ptr_focus;
			if (dpy->seat_version < 5) {
				if (win != NULL && win->ev->pointer_axis != NULL)
					win->ev->pointer_axis(win->ud, axis, val, 0);
			} else {
				dpy->axis_pending[axis] = true;
				dpy->axis_val[axis] += val;
			}
		}
		break;
	}
	case ATOM_POINTER_AXIS_DISCRETE: {
		uint32_t axis = atom_ev_u32(ev);
		int32_t disc = atom_ev_i32(ev);
		if (!ev->bad && axis < 2 && dpy->seat_version < 8) {
			dpy->axis_pending[axis] = true;
			dpy->axis_v120[axis] += disc * 120;
		}
		break;
	}
	case ATOM_POINTER_AXIS_VALUE120: {
		uint32_t axis = atom_ev_u32(ev);
		int32_t v120 = atom_ev_i32(ev);
		if (!ev->bad && axis < 2) {
			dpy->axis_pending[axis] = true;
			dpy->axis_v120[axis] += v120;
		}
		break;
	}
	case ATOM_POINTER_FRAME: {
		struct atom_wl_window *win = dpy->ptr_focus;
		for (uint32_t i = 0; i < 2; i++) {
			if (!dpy->axis_pending[i])
				continue;
			if (win != NULL && win->ev->pointer_axis != NULL)
				win->ev->pointer_axis(win->ud, i,
					dpy->axis_val[i], dpy->axis_v120[i]);
			dpy->axis_pending[i] = false;
			dpy->axis_val[i] = 0;
			dpy->axis_v120[i] = 0;
		}
		break;
	}
	default:
		break;
	}
}

static void pick_mime(char dst[64], const char *mime)
{
	if (mime == NULL)
		return;
	if (strcmp(mime, "text/plain;charset=utf-8") == 0)
		snprintf(dst, 64, "%s", mime);
	else if (strcmp(mime, "text/plain") == 0 &&
		 strcmp(dst, "text/plain;charset=utf-8") != 0)
		snprintf(dst, 64, "%s", mime);
	else if (strcmp(mime, "UTF8_STRING") == 0 && dst[0] == '\0')
		snprintf(dst, 64, "%s", mime);
}

/* Send a selection to the program that asked for it, never blocking the
 * terminal: write what the pipe takes now, and leave the rest to a
 * short-lived helper (double-forked, so init reaps it) that holds only this
 * descriptor and gives up after 30 seconds. */
static ssize_t selection_write(int fd, const char *data, size_t len)
{
	sigset_t mask, old, pending;
	sigemptyset(&mask);
	sigaddset(&mask, SIGPIPE);
	if (sigprocmask(SIG_BLOCK, &mask, &old) < 0)
		return -1;
	bool already_pending = sigpending(&pending) == 0 &&
		sigismember(&pending, SIGPIPE) == 1;
	ssize_t result = write(fd, data, len);
	int error = errno;
	if (result < 0 && error == EPIPE && !already_pending) {
		struct timespec now = { 0, 0 };
		while (sigtimedwait(&mask, NULL, &now) < 0 && errno == EINTR)
			;
	}
	(void)sigprocmask(SIG_SETMASK, &old, NULL);
	errno = error;
	return result;
}

static void write_selection_fd(int fd, const char *data, size_t len)
{
	int fl = fcntl(fd, F_GETFL);
	if (fl < 0 || fcntl(fd, F_SETFL, fl | O_NONBLOCK) < 0) {
		close(fd);
		return;
	}
	size_t off = 0;
	bool would_block = false;
	while (off < len) {
		ssize_t n = selection_write(fd, data + off, len - off);
		if (n > 0) {
			off += (size_t)n;
			continue;
		}
		if (n < 0 && errno == EINTR)
			continue;
		would_block = n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK);
		break;
	}
	if (would_block) {
		pid_t pid = fork();
		if (pid == 0) {
			if (fork() != 0)
				_exit(0);
			long maxfd = sysconf(_SC_OPEN_MAX);
			if (maxfd < 0 || maxfd > 65536)
				maxfd = 65536;
			for (int i = 3; i < (int)maxfd; i++)
				if (i != fd)
					(void)close(i);
			sigset_t none;
			sigemptyset(&none);
			(void)sigprocmask(SIG_SETMASK, &none, NULL);
			signal(SIGALRM, SIG_DFL);
			alarm(30);
			if (fl >= 0)
				(void)fcntl(fd, F_SETFL, fl & ~O_NONBLOCK);
			while (off < len) {
				ssize_t n = write(fd, data + off, len - off);
				if (n > 0)
					off += (size_t)n;
				else if (n < 0 && errno == EINTR)
					continue;
				else
					break;
			}
			_exit(0);
		}
		if (pid > 0)
			while (waitpid(pid, NULL, 0) < 0 && errno == EINTR)
				;
	}
	close(fd);
}

static char *dup_text(const char *text, size_t len)
{
	char *p = malloc(len + 1);
	if (p == NULL)
		return NULL;
	if (len > 0)
		memcpy(p, text, len);
	p[len] = '\0';
	return p;
}

static void ti_reset_pending(struct atom_wl_display *dpy)
{
	free(dpy->ti_pending_preedit);
	dpy->ti_pending_preedit = NULL;
	dpy->ti_pending_cursor_begin = 0;
	dpy->ti_pending_cursor_end = 0;
	dpy->ti_has_pending_preedit = false;
	free(dpy->ti_pending_commit);
	dpy->ti_pending_commit = NULL;
	dpy->ti_has_pending_commit = false;
	dpy->ti_before = dpy->ti_after = 0;
}

static void on_text_input(struct atom_wl_display *dpy, struct atom_wire_event *ev)
{
	struct atom_wire *w = &dpy->wire;

	switch (ev->opcode) {
	case ATOM_TEXT_INPUT_ENTER: {
		uint32_t surf = atom_ev_u32(ev);
		if (ev->bad)
			break;
		struct atom_wl_window *win = surface_window(dpy, surf);
		ti_reset_pending(dpy);
		struct atom_wl_window *old = dpy->ti_focus;
		if (old != NULL && old != win) {
			if (old->ev->ime_focus != NULL)
				old->ev->ime_focus(old->ud, false);
			else if (old->ev->ime_preedit != NULL)
				old->ev->ime_preedit(old->ud, NULL, 0, 0);
		}
		dpy->ti_focus = win;
		if (win == NULL) {
			dpy->ti_enabled = false;
			break;
		}
		if (win->ev->ime_focus != NULL) {
			dpy->ti_enabled = false;
			dpy->ti_wait_for_done = false;
			win->ev->ime_focus(win->ud, true);
			break;
		}
		atom_text_input_enable(w, dpy->text_input);
		atom_text_input_set_content_type(w, dpy->text_input,
			ATOM_TEXT_INPUT_HINT_NONE, ATOM_TEXT_INPUT_PURPOSE_TERMINAL);
		if (win->ti_rect_valid) {
			atom_text_input_set_cursor_rectangle(w, dpy->text_input,
				win->ti_rect_x, win->ti_rect_y,
				win->ti_rect_w, win->ti_rect_h);
			win->ti_rect_sent = true;
		} else {
			win->ti_rect_sent = false;
		}
		atom_text_input_commit(w, dpy->text_input);
		dpy->ti_commit_serial++;
		dpy->ti_enabled = true;
		break;
	}
	case ATOM_TEXT_INPUT_LEAVE: {
		(void)atom_ev_u32(ev); /* surface */
		if (ev->bad)
			break;
		ti_reset_pending(dpy);
		struct atom_wl_window *win = dpy->ti_focus;
		dpy->ti_focus = NULL;
		dpy->ti_enabled = false;
		if (win != NULL) {
			win->ti_rect_sent = false;
			if (win->ev->ime_focus != NULL)
				win->ev->ime_focus(win->ud, false);
			else if (win->ev->ime_preedit != NULL)
				win->ev->ime_preedit(win->ud, NULL, 0, 0);
		}
		break;
	}
	case ATOM_TEXT_INPUT_PREEDIT_STRING: {
		const char *text = atom_ev_str(ev);
		int32_t cbeg = atom_ev_i32(ev);
		int32_t cend = atom_ev_i32(ev);
		if (ev->bad)
			break;
		free(dpy->ti_pending_preedit);
		dpy->ti_pending_preedit = (text != NULL && text[0] != '\0') ?
			dup_text(text, strlen(text)) : NULL;
		dpy->ti_pending_cursor_begin = cbeg;
		dpy->ti_pending_cursor_end = cend;
		dpy->ti_has_pending_preedit = true;
		break;
	}
	case ATOM_TEXT_INPUT_COMMIT_STRING: {
		const char *text = atom_ev_str(ev);
		if (ev->bad)
			break;
		free(dpy->ti_pending_commit);
		dpy->ti_pending_commit = (text != NULL && text[0] != '\0') ?
			dup_text(text, strlen(text)) : NULL;
		dpy->ti_has_pending_commit = true;
		break;
	}
	case ATOM_TEXT_INPUT_DELETE_SURROUNDING_TEXT: {
		unsigned before = atom_ev_u32(ev), after = atom_ev_u32(ev);
		if (!ev->bad) {
			dpy->ti_before = before;
			dpy->ti_after = after;
		}
		break;
	}
	case ATOM_TEXT_INPUT_DONE: {
		uint32_t serial = atom_ev_u32(ev);
		if (ev->bad)
			break;
		char *commit = dpy->ti_pending_commit;
		bool has_commit = dpy->ti_has_pending_commit;
		char *preedit = dpy->ti_pending_preedit;
		bool has_preedit = dpy->ti_has_pending_preedit;
		int32_t cbeg = dpy->ti_pending_cursor_begin;
		int32_t cend = dpy->ti_pending_cursor_end;
		unsigned before = dpy->ti_before, after = dpy->ti_after;
		dpy->ti_before = dpy->ti_after = 0;
		dpy->ti_pending_commit = NULL;
		dpy->ti_has_pending_commit = false;
		dpy->ti_pending_preedit = NULL;
		dpy->ti_has_pending_preedit = false;
		dpy->ti_pending_cursor_begin = 0;
		dpy->ti_pending_cursor_end = 0;

		struct atom_wl_window *win = dpy->ti_focus;
		if (win != NULL && win->ev->ime_batch != NULL) {
			/* Older state for this field still applies. An earlier field's
			 * enable serial cannot edit the new field. */
			if (dpy->ti_enabled &&
			    (uint32_t)(serial - dpy->ti_enable_serial) < UINT32_C(0x80000000)) {
				dpy->ti_wait_for_done = serial != dpy->ti_commit_serial;
				win->ev->ime_batch(win->ud, before, after, commit, preedit, cend);
				if (!dpy->ti_wait_for_done && win->ev->ime_sync != NULL)
					win->ev->ime_sync(win->ud);
			}
		} else if (win != NULL) {
			if (has_commit && commit != NULL && commit[0] != '\0' &&
			    win->ev->ime_commit != NULL)
				win->ev->ime_commit(win->ud, commit,
					strlen(commit));
			if (win->ev->ime_preedit != NULL) {
				if (has_preedit && preedit != NULL)
					win->ev->ime_preedit(win->ud, preedit,
						cbeg, cend);
				else
					win->ev->ime_preedit(win->ud, NULL, 0, 0);
			}
			if (serial == dpy->ti_commit_serial && dpy->ti_enabled &&
			    win->ti_rect_valid && !win->ti_rect_sent) {
				atom_text_input_set_cursor_rectangle(w,
					dpy->text_input, win->ti_rect_x,
					win->ti_rect_y, win->ti_rect_w,
					win->ti_rect_h);
				atom_text_input_commit(w, dpy->text_input);
				dpy->ti_commit_serial++;
				win->ti_rect_sent = true;
			}
		}
		free(commit);
		free(preedit);
		break;
	}
	default:
		break;
	}
}

/* wl_output state is informational: layer surfaces bind to the object id. */
static void on_output(struct atom_wl_display *dpy, struct atom_wire_event *ev)
{
	struct atom_wl_output *o = NULL;
	for (size_t i = 0; i < dpy->noutputs; i++) {
		if (dpy->outputs[i].id == ev->object) {
			o = &dpy->outputs[i];
			break;
		}
	}
	if (o == NULL)
		return;
	switch (ev->opcode) {
	case ATOM_OUTPUT_GEOMETRY:
		(void)atom_ev_i32(ev); /* x */
		(void)atom_ev_i32(ev); /* y */
		(void)atom_ev_i32(ev); /* physical width */
		(void)atom_ev_i32(ev); /* physical height */
		(void)atom_ev_u32(ev); /* subpixel */
		(void)atom_ev_str(ev); /* make */
		(void)atom_ev_str(ev); /* model */
		int32_t transform = atom_ev_i32(ev);
		if (!ev->bad)
			o->transform = transform;
		break;
	case ATOM_OUTPUT_MODE: {
		uint32_t flags = atom_ev_u32(ev);
		int32_t width = atom_ev_i32(ev), height = atom_ev_i32(ev);
		(void)atom_ev_i32(ev); /* refresh */
		if (!ev->bad && width > 0 && height > 0 &&
		    ((flags & 1) || o->width == 0)) {
			o->width = width;
			o->height = height;
		}
		break;
	}
	case ATOM_OUTPUT_SCALE: {
		int32_t scale = atom_ev_i32(ev);
		if (!ev->bad && scale >= 1 && scale <= 8)
			o->scale = scale;
		break;
	}
	case ATOM_OUTPUT_NAME: {
		const char *name = atom_ev_str(ev);
		if (!ev->bad && name != NULL)
			snprintf(o->name, sizeof(o->name), "%s", name);
		break;
	}
	case ATOM_OUTPUT_DESCRIPTION:
		(void)atom_ev_str(ev);
		break;
	default:
		break;
	}
}

/* The compositor removed a monitor. Tell layers bound to it to go away,
 * then drop it from the advertised list. */
static void remove_output(struct atom_wl_display *dpy, uint32_t global)
{
	struct atom_wire *w = &dpy->wire;
	for (size_t i = 0; i < dpy->noutputs; i++) {
		if (dpy->outputs[i].global != global)
			continue;
		uint32_t id = dpy->outputs[i].id;
		for (uint32_t oid = 2; oid < ATOM_WIRE_OBJECTS; oid++) {
			const struct atom_object *obj = atom_wire_object(w, oid);
			if (obj == NULL || obj->iface != ATOM_IF_LAYER_SURFACE ||
			    obj->data == NULL)
				continue;
			struct atom_wl_window *win = obj->data;
			if (win->output == id && win->ev != NULL &&
			    win->ev->close != NULL)
				win->ev->close(win->ud);
		}
		atom_wire_zombie(w, id);
		memmove(&dpy->outputs[i], &dpy->outputs[i + 1],
			(dpy->noutputs - i - 1) * sizeof(dpy->outputs[0]));
		dpy->noutputs--;
		return;
	}
}

static int dispatch_one(struct atom_wl_display *dpy, struct atom_wire_event *ev)
{
	const struct atom_object *obj = atom_wire_object(&dpy->wire, ev->object);
	struct atom_wire *w = &dpy->wire;

	if (obj == NULL)
		return 0;
	switch (obj->iface) {
	case ATOM_IF_DISPLAY:
		return on_display(dpy, ev);
	case ATOM_IF_REGISTRY:
		if (ev->opcode == ATOM_REGISTRY_GLOBAL)
			on_global(dpy, ev);
		else if (ev->opcode == 1) { /* global_remove */
			uint32_t name = atom_ev_u32(ev);
			if (!ev->bad)
				remove_output(dpy, name);
		}
		break;
	case ATOM_IF_OUTPUT:
		on_output(dpy, ev);
		break;
	case ATOM_IF_CALLBACK:
		if (ev->object == dpy->sync_cb) {
			dpy->sync_cb = 0;
			dpy->synced = true;
		} else if (obj->data != NULL) {
			struct atom_wl_window *win = obj->data;
			if (ev->object == win->frame_cb) {
				win->frame_cb = 0;
				if (win->ev->frame != NULL)
					win->ev->frame(win->ud);
			}
		}
		break;
	case ATOM_IF_BUFFER:
		if (ev->opcode == ATOM_BUFFER_RELEASE && obj->data != NULL) {
			struct atom_buffer *buffer = obj->data;
			buffer->busy = false;
			if (buffer->released != NULL)
				buffer->released(buffer->release_data);
		}
		break;
	case ATOM_IF_SEAT:
		if (ev->opcode == ATOM_SEAT_CAPABILITIES) {
			uint32_t caps = atom_ev_u32(ev);
			if (ev->bad)
				break;
			if ((caps & ATOM_SEAT_CAP_POINTER) && dpy->pointer == 0) {
				dpy->pointer = atom_seat_get_pointer(w, dpy->seat,
					dpy);
				if (dpy->pointer != 0 &&
				    dpy->cursor_shape_mgr != 0)
					dpy->cursor_shape_dev =
						atom_cursor_shape_get_pointer(w,
							dpy->cursor_shape_mgr,
							dpy->pointer, dpy);
			} else if (!(caps & ATOM_SEAT_CAP_POINTER) &&
				   dpy->pointer != 0) {
				if (dpy->cursor_shape_dev != 0) {
					atom_cursor_shape_destroy(w,
						dpy->cursor_shape_dev);
					dpy->cursor_shape_dev = 0;
				}
				if (dpy->seat_version >= 3)
					atom_pointer_release(w, dpy->pointer);
				dpy->pointer = 0;
				dpy->ptr_focus = NULL;
			}
			if ((caps & ATOM_SEAT_CAP_KEYBOARD) && dpy->keyboard == 0) {
				dpy->keyboard = atom_seat_get_keyboard(w,
					dpy->seat, dpy);
			} else if (!(caps & ATOM_SEAT_CAP_KEYBOARD) &&
				   dpy->keyboard != 0) {
				if (dpy->seat_version >= 3)
					atom_keyboard_release(w, dpy->keyboard);
				dpy->keyboard = 0;
				dpy->repeat_rate = 0;
				dpy->repeat_delay = 0;
				lose_keyboard_focus(dpy);
			}
		}
		break;
	case ATOM_IF_SHORTCUTS_INHIBITOR: {
		struct atom_wl_window *win = obj->data;
		if (win != NULL && ev->object == win->shortcuts_inhibitor &&
		    (ev->opcode == ATOM_SHORTCUTS_INHIBITOR_ACTIVE ||
		     ev->opcode == ATOM_SHORTCUTS_INHIBITOR_INACTIVE)) {
			win->shortcuts_confirmed = ev->opcode == ATOM_SHORTCUTS_INHIBITOR_ACTIVE &&
				dpy->keyboard != 0;
			update_shortcuts_active(win);
		}
		break;
	}
	case ATOM_IF_POINTER:
		if (ev->object == dpy->pointer)
			on_pointer(dpy, ev);
		break;
	case ATOM_IF_DATA_DEVICE:
		if (ev->opcode == ATOM_DATA_DEVICE_DATA_OFFER) {
			uint32_t id = atom_ev_u32(ev);
			if (!ev->bad && id != 0) {
				if (dpy->pending_clip_offer != 0)
					atom_data_offer_destroy(w,
						dpy->pending_clip_offer);
				atom_wire_server_id(w, id, ATOM_IF_DATA_OFFER, dpy);
				dpy->pending_clip_offer = id;
				dpy->pending_clip_mime[0] = '\0';
			}
		} else if (ev->opcode == ATOM_DATA_DEVICE_SELECTION) {
			uint32_t id = atom_ev_u32(ev);
			if (ev->bad)
				break;
			if (dpy->clip_offer != 0 && dpy->clip_offer != id)
				atom_data_offer_destroy(w, dpy->clip_offer);
			if (id != 0 && id == dpy->pending_clip_offer) {
				dpy->clip_offer = id;
				memcpy(dpy->clip_mime, dpy->pending_clip_mime,
					sizeof(dpy->clip_mime));
				dpy->pending_clip_offer = 0;
			} else {
				dpy->clip_offer = 0;
				dpy->clip_mime[0] = '\0';
				if (id != 0)
					atom_data_offer_destroy(w, id);
			}
		}
		break;
	case ATOM_IF_DATA_OFFER:
		if (ev->opcode == ATOM_DATA_OFFER_OFFER) {
			const char *mime = atom_ev_str(ev);
			if (!ev->bad && ev->object == dpy->pending_clip_offer)
				pick_mime(dpy->pending_clip_mime, mime);
		}
		break;
	case ATOM_IF_DATA_SOURCE:
		if (ev->opcode == ATOM_DATA_SOURCE_SEND) {
			(void)atom_ev_str(ev);
			int fd = atom_ev_fd(ev);
			if (fd >= 0) {
				if (!ev->bad && ev->object == dpy->clip_source &&
				    dpy->clip_text != NULL)
					write_selection_fd(fd, dpy->clip_text,
						dpy->clip_len);
				else
					close(fd);
			}
		} else if (ev->opcode == ATOM_DATA_SOURCE_CANCELLED) {
			if (ev->object == dpy->clip_source) {
				atom_data_source_destroy(w, dpy->clip_source);
				dpy->clip_source = 0;
				free(dpy->clip_text);
				dpy->clip_text = NULL;
				dpy->clip_len = 0;
			}
		}
		break;
	case ATOM_IF_PRIMARY_DEVICE:
		if (ev->opcode == ATOM_PRIMARY_DEVICE_DATA_OFFER) {
			uint32_t id = atom_ev_u32(ev);
			if (!ev->bad && id != 0) {
				if (dpy->pending_prim_offer != 0)
					atom_primary_offer_destroy(w,
						dpy->pending_prim_offer);
				atom_wire_server_id(w, id, ATOM_IF_PRIMARY_OFFER,
					dpy);
				dpy->pending_prim_offer = id;
				dpy->pending_prim_mime[0] = '\0';
			}
		} else if (ev->opcode == ATOM_PRIMARY_DEVICE_SELECTION) {
			uint32_t id = atom_ev_u32(ev);
			if (ev->bad)
				break;
			if (dpy->prim_offer != 0 && dpy->prim_offer != id)
				atom_primary_offer_destroy(w, dpy->prim_offer);
			if (id != 0 && id == dpy->pending_prim_offer) {
				dpy->prim_offer = id;
				memcpy(dpy->prim_mime, dpy->pending_prim_mime,
					sizeof(dpy->prim_mime));
				dpy->pending_prim_offer = 0;
			} else {
				dpy->prim_offer = 0;
				dpy->prim_mime[0] = '\0';
				if (id != 0)
					atom_primary_offer_destroy(w, id);
			}
		}
		break;
	case ATOM_IF_PRIMARY_OFFER:
		if (ev->opcode == ATOM_PRIMARY_OFFER_OFFER) {
			const char *mime = atom_ev_str(ev);
			if (!ev->bad && ev->object == dpy->pending_prim_offer)
				pick_mime(dpy->pending_prim_mime, mime);
		}
		break;
	case ATOM_IF_PRIMARY_SOURCE:
		if (ev->opcode == ATOM_PRIMARY_SOURCE_SEND) {
			(void)atom_ev_str(ev);
			int fd = atom_ev_fd(ev);
			if (fd >= 0) {
				if (!ev->bad && ev->object == dpy->prim_source &&
				    dpy->prim_text != NULL)
					write_selection_fd(fd, dpy->prim_text,
						dpy->prim_len);
				else
					close(fd);
			}
		} else if (ev->opcode == ATOM_PRIMARY_SOURCE_CANCELLED) {
			if (ev->object == dpy->prim_source) {
				atom_primary_source_destroy(w, dpy->prim_source);
				dpy->prim_source = 0;
				free(dpy->prim_text);
				dpy->prim_text = NULL;
				dpy->prim_len = 0;
			}
		}
		break;
	case ATOM_IF_KEYBOARD:
		if (ev->object == dpy->keyboard)
			on_keyboard(dpy, ev);
		else if (ev->opcode == ATOM_KEYBOARD_KEYMAP) {
			/* An old keyboard's keymap still carries an fd. */
			(void)atom_ev_u32(ev);
			int fd = atom_ev_fd(ev);
			if (fd >= 0)
				close(fd);
		}
		break;
	case ATOM_IF_TEXT_INPUT:
		if (ev->object == dpy->text_input)
			on_text_input(dpy, ev);
		break;
	case ATOM_IF_WM_BASE:
		if (ev->opcode == ATOM_WM_BASE_PING) {
			uint32_t serial = atom_ev_u32(ev);
			if (!ev->bad)
				atom_wm_base_pong(w, dpy->wm_base, serial);
		}
		break;
	case ATOM_IF_XDG_SURFACE:
		if (ev->opcode == ATOM_XDG_SURFACE_CONFIGURE &&
		    obj->data != NULL) {
			struct atom_wl_window *win = obj->data;
			uint32_t serial = atom_ev_u32(ev);
			if (ev->bad)
				break;
			atom_xdg_surface_ack_configure(w, win->xdg_surface,
				serial);
			win->configured = true;
			if (win->ev->configure != NULL)
				win->ev->configure(win->ud, win->pending_w,
					win->pending_h);
		}
		break;
	case ATOM_IF_SURFACE:
		if (ev->opcode == ATOM_SURFACE_PREFERRED_BUFFER_SCALE &&
		    obj->data != NULL) {
			struct atom_wl_window *win = obj->data;
			int32_t factor = atom_ev_i32(ev);
			if (!ev->bad && factor >= 1 && factor <= 8 &&
			    (win->viewport == 0 || win->fractional == 0)) {
				win->buffer_scale = factor;
				if (win->ev->scale != NULL)
					win->ev->scale(win->ud,
						(uint32_t)factor * 120u);
			}
		}
		break;
	case ATOM_IF_FRACTIONAL_SCALE:
		if (ev->opcode == ATOM_FRACTIONAL_PREFERRED_SCALE &&
		    obj->data != NULL) {
			struct atom_wl_window *win = obj->data;
			uint32_t scale = atom_ev_u32(ev);
			if (!ev->bad && scale >= 120 && scale <= 120 * 8 &&
			    win->ev->scale != NULL)
				win->ev->scale(win->ud, scale);
		}
		break;
	case ATOM_IF_XDG_POPUP: {
		struct atom_wl_window *win = obj->data;
		if (win == NULL)
			break;
		if (ev->opcode == ATOM_POPUP_CONFIGURE) {
			(void)atom_ev_i32(ev); /* x and y are relative to the parent */
			(void)atom_ev_i32(ev);
			int width = atom_ev_i32(ev), height = atom_ev_i32(ev);
			if (!ev->bad && width > 0 && height > 0) {
				win->pending_w = width;
				win->pending_h = height;
			}
		} else if (ev->opcode == ATOM_POPUP_DONE && win->ev->close != NULL) {
			win->ev->close(win->ud);
		}
		break;
	}
	case ATOM_IF_XDG_TOPLEVEL:
		if (obj->data == NULL)
			break;
		if (ev->opcode == ATOM_TOPLEVEL_CONFIGURE) {
			struct atom_wl_window *win = obj->data;
			int32_t width = atom_ev_i32(ev);
			int32_t height = atom_ev_i32(ev);
			size_t len;
			(void)atom_ev_array(ev, &len); /* states */
			if (!ev->bad && width >= 0 && height >= 0) {
				win->pending_w = width;
				win->pending_h = height;
			}
		} else if (ev->opcode == ATOM_TOPLEVEL_CLOSE) {
			struct atom_wl_window *win = obj->data;
			if (win->ev->close != NULL)
				win->ev->close(win->ud);
		}
		break;
	case ATOM_IF_LAYER_SURFACE: {
		struct atom_wl_window *win = obj->data;
		if (win == NULL)
			break;
		if (ev->opcode == ATOM_LAYER_SURFACE_CONFIGURE) {
			uint32_t serial = atom_ev_u32(ev);
			uint32_t width = atom_ev_u32(ev), height = atom_ev_u32(ev);
			if (!ev->bad) {
				atom_layer_surface_ack_configure(w, win->layer_surface,
					serial);
				win->configured = true;
				win->pending_w = width > INT_MAX ? 0 : (int)width;
				win->pending_h = height > INT_MAX ? 0 : (int)height;
				if (win->ev->configure != NULL)
					win->ev->configure(win->ud, win->pending_w,
						win->pending_h);
			}
		} else if (ev->opcode == ATOM_LAYER_SURFACE_CLOSED &&
			   win->ev->close != NULL) {
			win->ev->close(win->ud);
		}
		break;
	}
	default:
		/* Surfaces, shm formats, zombies: nothing to do. */
		break;
	}
	if (ev->bad) {
		snprintf(dpy->err, sizeof(dpy->err),
			"malformed message from the compositor (object %u, "
			"opcode %u)", ev->object, ev->opcode);
		return -1;
	}
	return 0;
}

int atom_wl_display_dispatch(struct atom_wl_display *dpy)
{
	for (;;) {
		long got = atom_wire_read(&dpy->wire);
		/* A close with our requests still unread arrives as a reset. */
		if (got == 0 || (got < 0 && errno == ECONNRESET)) {
			dpy->closed = true;
			snprintf(dpy->err, sizeof(dpy->err),
				"the compositor closed the connection");
			return -1;
		}
		if (got < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				break;
			snprintf(dpy->err, sizeof(dpy->err),
				"reading from the compositor: %s",
				strerror(errno));
			return -1;
		}
		struct atom_wire_event ev;
		int r;
		while ((r = atom_wire_next(&dpy->wire, &ev)) == 1) {
			if (dispatch_one(dpy, &ev) != 0)
				return -1;
		}
		if (r < 0 || dpy->wire.failed) {
			snprintf(dpy->err, sizeof(dpy->err),
				"broken message stream from the compositor");
			return -1;
		}
	}
	return 0;
}

int atom_wl_display_flush(struct atom_wl_display *dpy)
{
	int r = atom_wire_flush(&dpy->wire);
	if (r < 0)
		snprintf(dpy->err, sizeof(dpy->err),
			"writing to the compositor: %s", strerror(errno));
	return r;
}

/* Block until the server has answered everything sent so far. */
static int roundtrip(struct atom_wl_display *dpy)
{
	dpy->synced = false;
	dpy->sync_cb = atom_wl_display_sync(&dpy->wire, NULL);
	if (dpy->sync_cb == 0)
		return -1;
	while (!dpy->synced) {
		int f = atom_wl_display_flush(dpy);
		if (f < 0)
			return -1;
		struct pollfd p = { dpy->wire.fd, POLLIN, 0 };
		if (f > 0)
			p.events |= POLLOUT;
		if (poll(&p, 1, 5000) <= 0) {
			if (errno == EINTR)
				continue;
			snprintf(dpy->err, sizeof(dpy->err),
				"the compositor did not answer");
			return -1;
		}
		if ((p.revents & POLLIN) && atom_wl_display_dispatch(dpy) != 0)
			return -1;
		if (p.revents & (POLLERR | POLLHUP)) {
			snprintf(dpy->err, sizeof(dpy->err),
				"the compositor closed the connection");
			return -1;
		}
	}
	return 0;
}

int atom_wl_display_open(struct atom_wl_display *dpy)
{
	memset(dpy, 0, sizeof(*dpy));
	dpy->wire.fd = -1;
	if (atom_wire_connect(&dpy->wire, dpy->err, sizeof(dpy->err)) != 0)
		return -1;

	struct atom_wire *w = &dpy->wire;
	dpy->registry = atom_wl_display_get_registry(w, dpy);
	if (dpy->registry == 0 || roundtrip(dpy) != 0) {
		atom_wl_display_close(dpy);
		return -1;
	}
	if (dpy->compositor == 0 || dpy->shm == 0) {
		snprintf(dpy->err, sizeof(dpy->err),
			"the compositor lacks %s",
			dpy->compositor == 0 ? "wl_compositor version 4" :
			"wl_shm");
		atom_wl_display_close(dpy);
		return -1;
	}
	/* xdg_wm_base is needed by toplevels, not by layer-only apps. */
	if (dpy->seat != 0 && dpy->data_mgr != 0)
		dpy->data_device = atom_data_mgr_get_device(w, dpy->data_mgr,
			dpy->seat, dpy);
	if (dpy->seat != 0 && dpy->primary_mgr != 0)
		dpy->primary_device = atom_primary_mgr_get_device(w,
			dpy->primary_mgr, dpy->seat, dpy);
	if (dpy->seat != 0 && dpy->text_input_mgr != 0)
		dpy->text_input = atom_text_input_mgr_get(w, dpy->text_input_mgr,
			dpy->seat, dpy);
	if (roundtrip(dpy) != 0) {
		atom_wl_display_close(dpy);
		return -1;
	}
	return 0;
}

void atom_wl_display_close(struct atom_wl_display *dpy)
{
	ti_reset_pending(dpy);
	if (dpy->text_input != 0 && dpy->wire.fd >= 0) {
		atom_text_input_destroy(&dpy->wire, dpy->text_input);
		dpy->text_input = 0;
	}
	free(dpy->clip_text);
	free(dpy->prim_text);
	dpy->clip_text = dpy->prim_text = NULL;
	if (dpy->wire.fd >= 0) {
		if (dpy->shortcuts_inhibit_mgr != 0)
			atom_shortcuts_inhibit_mgr_destroy(&dpy->wire, dpy->shortcuts_inhibit_mgr);
		(void)atom_wire_flush(&dpy->wire);
		atom_wire_close(&dpy->wire);
	}
}

int atom_wl_display_fd(const struct atom_wl_display *dpy)
{
	return dpy->wire.fd;
}

void atom_wl_display_repeat_info(const struct atom_wl_display *dpy, int32_t *rate,
	int32_t *delay)
{
	if (rate != NULL)
		*rate = dpy->repeat_rate;
	if (delay != NULL)
		*delay = dpy->repeat_delay;
}

int atom_wl_window_open_on(struct atom_wl_window *win, struct atom_wl_display *dpy,
	const char *title, const char *app_id,
	const struct atom_wl_window_events *ev, void *ud)
{
	init_window(win, dpy, ev, ud);
	if (dpy == NULL || dpy->wm_base == 0) {
		if (dpy != NULL)
			snprintf(dpy->err, sizeof(dpy->err),
				"the compositor lacks xdg_wm_base");
		return -1;
	}

	struct atom_wire *w = &dpy->wire;
	win->surface = atom_compositor_create_surface(w, dpy->compositor, win);
	if (win->surface == 0) {
		snprintf(dpy->err, sizeof(dpy->err), "cannot create surface");
		return -1;
	}
	win->xdg_surface = atom_wm_base_get_xdg_surface(w, dpy->wm_base,
		win->surface, win);
	if (win->xdg_surface == 0) {
		atom_surface_destroy(w, win->surface);
		win->surface = 0;
		snprintf(dpy->err, sizeof(dpy->err), "cannot create xdg_surface");
		return -1;
	}
	win->toplevel = atom_xdg_surface_get_toplevel(w, win->xdg_surface, win);
	if (win->toplevel == 0) {
		atom_xdg_surface_destroy(w, win->xdg_surface);
		atom_surface_destroy(w, win->surface);
		win->xdg_surface = win->surface = 0;
		snprintf(dpy->err, sizeof(dpy->err), "cannot create toplevel");
		return -1;
	}
	if (dpy->viewporter != 0 && dpy->fractional_manager != 0) {
		win->viewport = atom_viewporter_get_viewport(w, dpy->viewporter,
			win->surface, win);
		win->fractional = atom_fractional_get(w, dpy->fractional_manager,
			win->surface, win);
	}
	atom_toplevel_set_title(w, win->toplevel, title);
	atom_toplevel_set_app_id(w, win->toplevel, app_id);
	/* The first commit, with no buffer, asks for the first configure. */
	atom_surface_commit(w, win->surface);
	return 0;
}

int atom_wl_popup_open_on(struct atom_wl_window *win, struct atom_wl_window *parent,
	struct atom_wl_rect anchor, int width, int height, uint32_t serial,
	bool interactive, const struct atom_wl_window_events *ev, void *ud)
{
	struct atom_wl_display *dpy = parent->dpy;
	bool layer = parent->layer_surface != 0;
	/* A press serial is valid during its callback; a pointer-enter serial
	 * stays valid while the pointer is over one of our surfaces, so hover
	 * can open a grabbing popup without a press. */
	if (dpy == NULL || !dpy->wm_base || !parent->configured ||
	    (!layer && parent->toplevel == 0) ||
	    width <= 0 || height <= 0 || anchor.w <= 0 || anchor.h <= 0 ||
	    (serial != 0 && (dpy->seat == 0 || (serial != dpy->input_serial &&
	    serial != dpy->pointer_enter_serial))))
		return -1;
	struct atom_wire *w = &dpy->wire;
	uint32_t pos = atom_wm_base_create_positioner(w, dpy->wm_base);
	if (pos == 0)
		return -1;
	if (layer)
		atom_positioner_place_layer(w, pos, width, height, anchor.x, anchor.y,
			anchor.w, anchor.h, (parent->layer_anchor & 2) != 0);
	else
		atom_positioner_place(w, pos, width, height, anchor.x, anchor.y,
			anchor.w, anchor.h);
	init_window(win, dpy, ev, ud);
	win->buffer_scale = parent->buffer_scale;
	win->surface = atom_compositor_create_surface(w, dpy->compositor, win);
	if (win->surface != 0)
		win->xdg_surface = atom_wm_base_get_xdg_surface(w, dpy->wm_base,
			win->surface, win);
	if (win->xdg_surface != 0)
		win->popup = atom_xdg_surface_get_popup(w, win->xdg_surface,
			layer ? 0 : parent->xdg_surface, pos, win);
	atom_positioner_destroy(w, pos);
	if (win->popup == 0 || (!interactive &&
	    !atom_surface_input_empty(w, dpy->compositor, win->surface))) {
		atom_wl_window_close(win);
		return -1;
	}
	if (parent->viewport != 0) {
		win->viewport = atom_viewporter_get_viewport(w, dpy->viewporter,
			win->surface, win);
		if (layer)
			win->fractional = atom_fractional_get(w, dpy->fractional_manager,
				win->surface, win);
	}
	if (serial != 0)
		atom_popup_grab(w, win->popup, dpy->seat, serial);
	if (layer && !atom_layer_surface_get_popup(w, parent->layer_surface, win->popup)) {
		atom_wl_window_close(win);
		return -1;
	}
	atom_surface_commit(w, win->surface);
	return 0;
}

int atom_wl_popup_reposition(struct atom_wl_window *win,
	struct atom_wl_window *parent, struct atom_wl_rect anchor,
	int width, int height)
{
	if (win == NULL || parent == NULL || win->dpy == NULL ||
	    win->popup == 0 || win->dpy->wm_base == 0 ||
	    win->dpy->wm_base_version < 3 || width <= 0 || height <= 0 ||
	    anchor.w <= 0 || anchor.h <= 0)
		return -1;
	struct atom_wire *w = &win->dpy->wire;
	uint32_t pos = atom_wm_base_create_positioner(w, win->dpy->wm_base);
	if (pos == 0)
		return -1;
	if (parent->layer_surface != 0)
		atom_positioner_place_layer(w, pos, width, height, anchor.x,
			anchor.y, anchor.w, anchor.h,
			(parent->layer_anchor & 2) != 0);
	else
		atom_positioner_place(w, pos, width, height, anchor.x, anchor.y,
			anchor.w, anchor.h);
	static uint32_t token;
	atom_popup_reposition(w, win->popup, pos, ++token);
	atom_positioner_destroy(w, pos);
	return 0;
}

int atom_wl_layer_open_on(struct atom_wl_window *win, struct atom_wl_display *dpy,
	const char *namespace, uint32_t output, uint32_t layer, uint32_t anchor,
	int width, int height, const struct atom_wl_window_events *ev, void *ud)
{
	if (dpy == NULL || dpy->layer_shell == 0 || dpy->compositor == 0 ||
	    dpy->shm == 0) {
		if (dpy != NULL)
			snprintf(dpy->err, sizeof(dpy->err),
				"the compositor lacks zwlr_layer_shell_v1");
		return -1;
	}
	if (layer > 3 || anchor > 15 || width < 0 || height < 0) {
		snprintf(dpy->err, sizeof(dpy->err), "invalid layer surface");
		return -1;
	}
	bool found = output == 0;
	for (size_t i = 0; i < dpy->noutputs && !found; i++)
		found = dpy->outputs[i].id == output;
	if (!found) {
		snprintf(dpy->err, sizeof(dpy->err), "unknown output %u", output);
		return -1;
	}

	init_window(win, dpy, ev, ud);
	/* An omitted dimension must be anchored to both opposite edges. */
	if (width <= 0)
		anchor |= 4 | 8;
	if (height <= 0)
		anchor |= 1 | 2;
	win->output = output;
	win->layer_anchor = anchor;

	struct atom_wire *w = &dpy->wire;
	win->surface = atom_compositor_create_surface(w, dpy->compositor, win);
	if (win->surface == 0) {
		snprintf(dpy->err, sizeof(dpy->err), "cannot create surface");
		return -1;
	}
	win->layer_surface = atom_layer_shell_get_layer_surface(w,
		dpy->layer_shell, win->surface, output, layer,
		namespace != NULL ? namespace : "tam-atom", win);
	if (win->layer_surface == 0) {
		atom_surface_destroy(w, win->surface);
		win->surface = 0;
		snprintf(dpy->err, sizeof(dpy->err), "cannot create layer surface");
		return -1;
	}
	atom_layer_surface_set_anchor(w, win->layer_surface, anchor);
	atom_layer_surface_set_size(w, win->layer_surface,
		width > 0 ? (uint32_t)width : 0, height > 0 ? (uint32_t)height : 0);
	atom_layer_surface_set_exclusive_zone(w, win->layer_surface, 0);
	/* A bar never takes the keyboard unless 0.4.1 asks for it. */
	atom_layer_surface_set_keyboard_interactivity(w, win->layer_surface, 0);
	if (dpy->viewporter != 0 && dpy->fractional_manager != 0) {
		win->viewport = atom_viewporter_get_viewport(w, dpy->viewporter,
			win->surface, win);
		win->fractional = atom_fractional_get(w, dpy->fractional_manager,
			win->surface, win);
	}
	win->layer_unsent = true;
	return 0;
}

void atom_wl_layer_commit(struct atom_wl_window *win)
{
	if (win == NULL || win->dpy == NULL || !win->layer_unsent)
		return;
	/* The first commit, with no buffer, asks for the first configure. */
	win->layer_unsent = false;
	atom_surface_commit(&win->dpy->wire, win->surface);
}

void atom_wl_layer_set_exclusive_zone(struct atom_wl_window *win, int zone)
{
	if (win == NULL || win->dpy == NULL || win->layer_surface == 0)
		return;
	atom_layer_surface_set_exclusive_zone(&win->dpy->wire,
		win->layer_surface, zone);
}

void atom_wl_layer_set_keyboard(struct atom_wl_window *win, bool exclusive)
{
	if (win == NULL || win->dpy == NULL || win->layer_surface == 0)
		return;
	atom_layer_surface_set_keyboard_interactivity(&win->dpy->wire,
		win->layer_surface, exclusive ? 1 : 0);
}

void atom_wl_layer_set_margin(struct atom_wl_window *win, int top, int right,
	int bottom, int left)
{
	if (win == NULL || win->dpy == NULL || win->layer_surface == 0)
		return;
	atom_layer_surface_set_margin(&win->dpy->wire, win->layer_surface,
		top, right, bottom, left);
}

void atom_wl_window_close(struct atom_wl_window *win)
{
	struct atom_wl_display *dpy = win->dpy;
	if (dpy == NULL)
		return;
	struct atom_wire *w = &dpy->wire;

	if (dpy->kbd_focus == win)
		dpy->kbd_focus = NULL;
	if (dpy->ptr_focus == win) {
		dpy->ptr_focus = NULL;
		dpy->pointer_enter_serial = 0;
	}
	if (dpy->ti_focus == win) {
		ti_reset_pending(dpy);
		if (dpy->text_input != 0 && dpy->ti_enabled && w->fd >= 0) {
			atom_text_input_disable(w, dpy->text_input);
			atom_text_input_commit(w, dpy->text_input);
			dpy->ti_commit_serial++;
		}
		dpy->ti_focus = NULL;
		dpy->ti_enabled = false;
	}
	for (int i = 0; i < 2; i++)
		atom_buffer_free(&win->bufs[i], w);
	if (win->frame_cb != 0) {
		atom_wire_zombie(w, win->frame_cb);
		win->frame_cb = 0;
	}
	if (w->fd >= 0) {
		if (win->shortcuts_inhibitor != 0)
			atom_shortcuts_inhibit_destroy(w, win->shortcuts_inhibitor);
		if (win->fractional != 0)
			atom_fractional_destroy(w, win->fractional);
		if (win->viewport != 0)
			atom_viewport_destroy(w, win->viewport);
		if (win->popup != 0)
			atom_popup_destroy(w, win->popup);
		if (win->layer_surface != 0)
			atom_layer_surface_destroy(w, win->layer_surface);
		if (win->toplevel != 0)
			atom_toplevel_destroy(w, win->toplevel);
		if (win->xdg_surface != 0)
			atom_xdg_surface_destroy(w, win->xdg_surface);
		if (win->surface != 0)
			atom_surface_destroy(w, win->surface);
	}
	memset(win, 0, sizeof(*win));
}

struct atom_buffer *atom_wl_window_buffer(struct atom_wl_window *win, int width,
	int height)
{
	struct atom_wl_display *dpy = win->dpy;
	/* A free buffer of the right size first. */
	for (int i = 0; i < 2; i++) {
		struct atom_buffer *b = &win->bufs[i];
		if (b->id != 0 && !b->busy && b->width == width &&
		    b->height == height)
			return b;
	}
	/* Otherwise replace one that is free or the wrong size. */
	for (int i = 0; i < 2; i++) {
		struct atom_buffer *b = &win->bufs[i];
		if (b->id == 0 || !b->busy || b->width != width ||
		    b->height != height) {
			atom_buffer_free(b, &dpy->wire);
			int (*create)(struct atom_buffer *, struct atom_wire *, uint32_t, int, int) =
				win->argb ? atom_buffer_create_argb : atom_buffer_create;
			if (create(b, &dpy->wire, dpy->shm, width, height) != 0)
				return NULL;
			return b;
		}
	}
	return NULL;
}

bool atom_wl_window_can_scale(const struct atom_wl_window *win)
{
	return (win->viewport != 0 && win->fractional != 0) ||
		(win->dpy != NULL && win->dpy->compositor_version >= 6);
}

void atom_wl_window_present_damage(struct atom_wl_window *win, struct atom_buffer *b,
	int width, int height, const struct atom_wl_rect *rects, size_t nrects)
{
	struct atom_wire *w = &win->dpy->wire;
	if (win->viewport != 0) {
		if (width != win->dest_w || height != win->dest_h) {
			atom_viewport_set_destination(w, win->viewport, width,
				height);
			win->dest_w = width;
			win->dest_h = height;
		}
	} else if (win->buffer_scale != win->sent_buffer_scale) {
		atom_surface_set_buffer_scale(w, win->surface, win->buffer_scale);
		win->sent_buffer_scale = win->buffer_scale;
	}
	atom_surface_attach(w, win->surface, b->id);
	if (nrects == 0) {
		atom_surface_damage_buffer(w, win->surface, 0, 0, b->width,
			b->height);
	} else {
		for (size_t i = 0; i < nrects; i++)
			atom_surface_damage_buffer(w, win->surface, rects[i].x,
				rects[i].y, rects[i].w, rects[i].h);
	}
	if (win->frame_cb == 0)
		win->frame_cb = atom_surface_frame(w, win->surface, win);
	atom_surface_commit(w, win->surface);
	b->busy = true;
}

void atom_wl_window_present(struct atom_wl_window *win, struct atom_buffer *b,
	int width, int height)
{
	atom_wl_window_present_damage(win, b, width, height, NULL, 0);
}

bool atom_wl_window_frame_pending(const struct atom_wl_window *win)
{
	return win->frame_cb != 0;
}

void atom_wl_window_set_title(struct atom_wl_window *win, const char *title)
{
	if (win->dpy == NULL || win->toplevel == 0 || title == NULL)
		return;
	atom_toplevel_set_title(&win->dpy->wire, win->toplevel, title);
}

void atom_wl_window_set_cursor(struct atom_wl_window *win, uint32_t shape)
{
	if (win->cursor_shape == shape)
		return;
	win->cursor_shape = shape;
	struct atom_wl_display *dpy = win->dpy;
	if (dpy != NULL && dpy->ptr_focus == win &&
	    dpy->cursor_shape_dev != 0 && dpy->pointer_enter_serial != 0)
		atom_cursor_shape_set(&dpy->wire, dpy->cursor_shape_dev,
			dpy->pointer_enter_serial, shape);
}

bool atom_wl_window_shortcuts_inhibit_available(const struct atom_wl_window *win)
{
	const struct atom_wl_display *dpy = win->dpy;
	return dpy != NULL && dpy->wire.fd >= 0 && dpy->seat != 0 &&
		dpy->shortcuts_inhibit_mgr != 0 && win->toplevel != 0;
}

bool atom_wl_window_shortcuts_inhibit_active(const struct atom_wl_window *win)
{
	return win->shortcuts_active && win->dpy->kbd_focus == win;
}

bool atom_wl_window_inhibit_shortcuts(struct atom_wl_window *win, bool enabled)
{
	struct atom_wl_display *dpy = win->dpy;
	if (enabled) {
		if (!atom_wl_window_shortcuts_inhibit_available(win))
			return false;
		if (win->shortcuts_inhibitor == 0)
			win->shortcuts_inhibitor = atom_shortcuts_inhibit_create(&dpy->wire,
				dpy->shortcuts_inhibit_mgr, win->surface, dpy->seat, win);
		return win->shortcuts_inhibitor != 0;
	}
	if (win->shortcuts_inhibitor != 0) {
		atom_shortcuts_inhibit_destroy(&dpy->wire, win->shortcuts_inhibitor);
		win->shortcuts_inhibitor = 0;
		win->shortcuts_confirmed = false;
		update_shortcuts_active(win);
	}
	return true;
}

bool atom_wl_window_set_clipboard(struct atom_wl_window *win, const char *text,
	size_t len)
{
	struct atom_wl_display *dpy = win->dpy;
	if (dpy == NULL || dpy->data_mgr == 0 || dpy->data_device == 0 ||
	    dpy->last_serial == 0 || text == NULL)
		return false;
	char *copy = dup_text(text, len);
	if (copy == NULL)
		return false;
	uint32_t source = atom_data_mgr_create_source(&dpy->wire, dpy->data_mgr, dpy);
	if (source == 0) {
		free(copy);
		return false;
	}
	if (dpy->clip_source != 0)
		atom_data_source_destroy(&dpy->wire, dpy->clip_source);
	free(dpy->clip_text);
	dpy->clip_text = copy;
	dpy->clip_len = len;
	dpy->clip_source = source;
	atom_data_source_offer(&dpy->wire, source, "text/plain;charset=utf-8");
	atom_data_source_offer(&dpy->wire, source, "text/plain");
	atom_data_source_offer(&dpy->wire, source, "UTF8_STRING");
	atom_data_device_set_selection(&dpy->wire, dpy->data_device,
		source, dpy->last_serial);
	return !dpy->wire.failed;
}

void atom_wl_window_set_primary(struct atom_wl_window *win, const char *text, size_t len)
{
	struct atom_wl_display *dpy = win->dpy;
	if (dpy == NULL || dpy->primary_mgr == 0 || dpy->primary_device == 0 ||
	    dpy->last_serial == 0 || text == NULL)
		return;
	char *copy = dup_text(text, len);
	if (copy == NULL)
		return;
	uint32_t source = atom_primary_mgr_create_source(&dpy->wire, dpy->primary_mgr, dpy);
	if (source == 0) {
		free(copy);
		return;
	}
	if (dpy->prim_source != 0) {
		atom_primary_source_destroy(&dpy->wire, dpy->prim_source);
		dpy->prim_source = 0;
	}
	free(dpy->prim_text);
	dpy->prim_text = copy;
	dpy->prim_len = len;
	dpy->prim_source = source;
	atom_primary_source_offer(&dpy->wire, dpy->prim_source,
		"text/plain;charset=utf-8");
	atom_primary_source_offer(&dpy->wire, dpy->prim_source, "text/plain");
	atom_primary_source_offer(&dpy->wire, dpy->prim_source, "UTF8_STRING");
	atom_primary_device_set_selection(&dpy->wire, dpy->primary_device,
		dpy->prim_source, dpy->last_serial);
}

int atom_wl_window_paste(struct atom_wl_window *win, bool primary)
{
	struct atom_wl_display *dpy = win->dpy;
	if (dpy == NULL)
		return -1;
	uint32_t offer = primary ? dpy->prim_offer : dpy->clip_offer;
	const char *mime = primary ? dpy->prim_mime : dpy->clip_mime;
	if (offer == 0 || mime[0] == '\0')
		return -1;
	int p[2];
	if (pipe(p) != 0)
		return -1;
	if (fcntl(p[0], F_SETFD, FD_CLOEXEC) < 0 ||
	    fcntl(p[1], F_SETFD, FD_CLOEXEC) < 0 ||
	    fcntl(p[0], F_SETFL, O_NONBLOCK) < 0) {
		close(p[0]);
		close(p[1]);
		return -1;
	}
	if (primary)
		atom_primary_offer_receive(&dpy->wire, offer, mime, p[1]);
	else
		atom_data_offer_receive(&dpy->wire, offer, mime, p[1]);
	close(p[1]);
	return p[0];
}

void atom_wl_window_set_cursor_rect(struct atom_wl_window *win, int32_t x, int32_t y,
	int32_t width, int32_t height)
{
	struct atom_wl_display *dpy = win->dpy;
	if (dpy == NULL)
		return;
	if (width < 0)
		width = 0;
	if (height < 0)
		height = 0;
	if (win->ti_rect_valid && win->ti_rect_sent &&
	    win->ti_rect_x == x && win->ti_rect_y == y &&
	    win->ti_rect_w == width && win->ti_rect_h == height)
		return;
	win->ti_rect_x = x;
	win->ti_rect_y = y;
	win->ti_rect_w = width;
	win->ti_rect_h = height;
	win->ti_rect_valid = true;
	win->ti_rect_sent = false;
	if (dpy->text_input != 0 && dpy->ti_focus == win && dpy->ti_enabled) {
		atom_text_input_set_cursor_rectangle(&dpy->wire, dpy->text_input,
			x, y, width, height);
		atom_text_input_commit(&dpy->wire, dpy->text_input);
		dpy->ti_commit_serial++;
		win->ti_rect_sent = true;
	}
}

void atom_wl_window_text_input_disable(struct atom_wl_window *win)
{
	struct atom_wl_display *dpy = win->dpy;
	if (dpy == NULL || dpy->ti_focus != win || !dpy->ti_enabled)
		return;
	ti_reset_pending(dpy);
	atom_text_input_disable(&dpy->wire, dpy->text_input);
	atom_text_input_commit(&dpy->wire, dpy->text_input);
	dpy->ti_commit_serial++;
	dpy->ti_enabled = dpy->ti_wait_for_done = false;
	win->ti_rect_sent = win->ti_surrounding_sent = false;
}

void atom_wl_window_text_input_state(struct atom_wl_window *win, const char *text,
	int32_t cursor, int32_t anchor, struct atom_wl_rect rect, bool from_ime)
{
	struct atom_wl_display *dpy = win->dpy;
	if (dpy == NULL || dpy->ti_focus != win || dpy->ti_wait_for_done ||
	    strlen(text) > 4000)
		return;
	struct atom_wire *wire = &dpy->wire;
	uint32_t ti = dpy->text_input;
	bool enable = !dpy->ti_enabled;
	bool surrounding = enable || !win->ti_surrounding_sent ||
		cursor != win->ti_cursor || anchor != win->ti_anchor ||
		strcmp(text, win->ti_surrounding) != 0;
	bool geometry = enable || !win->ti_rect_sent || rect.x != win->ti_rect_x ||
		rect.y != win->ti_rect_y || rect.w != win->ti_rect_w || rect.h != win->ti_rect_h;
	if (!surrounding && !geometry)
		return;
	if (enable) {
		atom_text_input_enable(wire, ti);
		atom_text_input_set_content_type(wire, ti, ATOM_TEXT_INPUT_HINT_NONE, 0);
		dpy->ti_enable_serial = dpy->ti_commit_serial + 1;
		dpy->ti_enabled = true;
	}
	if (surrounding) {
		atom_text_input_set_surrounding(wire, ti, text, cursor, anchor);
		atom_text_input_set_change_cause(wire, ti, from_ime);
		strcpy(win->ti_surrounding, text);
		win->ti_cursor = cursor;
		win->ti_anchor = anchor;
		win->ti_surrounding_sent = true;
	}
	if (geometry) {
		atom_text_input_set_cursor_rectangle(wire, ti, rect.x, rect.y, rect.w, rect.h);
		win->ti_rect_x = rect.x;
		win->ti_rect_y = rect.y;
		win->ti_rect_w = rect.w;
		win->ti_rect_h = rect.h;
		win->ti_rect_sent = true;
	}
	atom_text_input_commit(wire, ti);
	dpy->ti_commit_serial++;
}

bool atom_wl_window_has_text_input(const struct atom_wl_window *win)
{
	return win->dpy != NULL && win->dpy->text_input != 0;
}
