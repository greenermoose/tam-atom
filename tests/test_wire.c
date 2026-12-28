/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Windows, input, clipboard and requests over a socket pair, with the test
 * as the compositor. libtam tests the message format itself. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <tam_wire.h>
#include <tam_wire_cursor_shape_protocol.h>
#include <tam_wire_fractional_protocol.h>
#include <tam_wire_layer_shell_protocol.h>
#include <tam_wire_panel_hover_protocol.h>
#include <tam_wire_primary_selection_protocol.h>
#include <tam_wire_protocol.h>
#include <tam_wire_shortcuts_inhibit_protocol.h>
#include <tam_wire_text_input_protocol.h>
#include <tam_wire_viewporter_protocol.h>
#include <tam_wire_xdg_protocol.h>
#include <unistd.h>

#include "check.h"
#include "atom/proto.h"
#include "atom/ui.h"
#include "atom/wl.h"
#include "peer.h"

struct ti_rec {
	char preedit[64];
	int32_t cbeg, cend;
	int preedit_calls;
	char commit[64];
	int commit_calls;
	int order[16]; /* 1 = commit, 2 = preedit */
	int order_n;
};

static void ti_on_preedit(void *ud, const char *text, int32_t cbeg,
	int32_t cend)
{
	struct ti_rec *r = ud;
	r->preedit_calls++;
	if (text != NULL)
		snprintf(r->preedit, sizeof(r->preedit), "%s", text);
	else
		r->preedit[0] = '\0';
	r->cbeg = cbeg;
	r->cend = cend;
	if (r->order_n < 16)
		r->order[r->order_n++] = 2;
}

static void ti_on_commit(void *ud, const char *text, size_t len)
{
	struct ti_rec *r = ud;
	r->commit_calls++;
	size_t n = len < sizeof(r->commit) - 1 ? len : sizeof(r->commit) - 1;
	memcpy(r->commit, text, n);
	r->commit[n] = '\0';
	if (r->order_n < 16)
		r->order[r->order_n++] = 1;
}

static void test_text_input_lifecycle(void)
{
	int sv[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	fcntl(sv[1], F_SETFL, O_NONBLOCK);

	struct peer srv;
	peer_init(&srv, sv[1]);

	struct ti_rec rec;
	memset(&rec, 0, sizeof(rec));
	struct atom_wl_window_events cbs;
	memset(&cbs, 0, sizeof(cbs));
	cbs.ime_preedit = ti_on_preedit;
	cbs.ime_commit = ti_on_commit;

	struct atom_wl_display dpy;
	memset(&dpy, 0, sizeof(dpy));
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	dpy.text_input = object(&dpy, &tam_wire_zwp_text_input_v3_interface, &dpy);

	struct atom_wl_window win;
	memset(&win, 0, sizeof(win));
	win.dpy = &dpy;
	win.ev = &cbs;
	win.ud = &rec;
	win.surface = object(&dpy, &tam_wire_surface_interface, &win);
	CHECK(atom_wl_window_has_text_input(&win));

	/* Server sends enter(surface). */
	struct peer_msg m;
	msg_init(&m);
	msg_u32(&m, win.surface);
	CHECK(peer_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_ENTER, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.ti_focus == &win && dpy.ti_enabled &&
		dpy.ti_commit_serial == 1);

	/* Client must have sent enable, set_content_type(NONE, TERMINAL), commit. */
	CHECK(atom_wl_display_flush(&dpy) == 0);
	CHECK(peer_read(&srv) > 0);
	struct peer_event ev;
	CHECK(peer_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 1); /* enable */
	CHECK(peer_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 5); /* set_content_type */
	CHECK(ev_u32(&ev) == ATOM_TEXT_INPUT_HINT_NONE);
	CHECK(ev_u32(&ev) == ATOM_TEXT_INPUT_PURPOSE_TERMINAL);
	CHECK(peer_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 7); /* commit */
	CHECK(peer_next(&srv, &ev) == 0);

	/* Server sends preedit_string("nihao", 0, 5) + done(1). */
	msg_init(&m);
	msg_str(&m, "nihao");
	msg_i32(&m, 0);
	msg_i32(&m, 5);
	CHECK(peer_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_PREEDIT_STRING, &m) == 0);
	msg_init(&m);
	msg_u32(&m, 1);
	CHECK(peer_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_DONE, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(rec.preedit_calls == 1 && strcmp(rec.preedit, "nihao") == 0);
	CHECK(rec.cbeg == 0 && rec.cend == 5);
	CHECK(rec.commit_calls == 0);

	/* Server sends delete_surrounding_text + commit_string("你好") + done(1)
	 * with no preedit_string -> commit delivered first, then preedit cleared. */
	msg_init(&m);
	msg_u32(&m, 0);
	msg_u32(&m, 0);
	CHECK(peer_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_DELETE_SURROUNDING_TEXT, &m) == 0);
	msg_init(&m);
	msg_str(&m, "\xe4\xbd\xa0\xe5\xa5\xbd");
	CHECK(peer_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_COMMIT_STRING, &m) == 0);
	msg_init(&m);
	msg_u32(&m, 1);
	CHECK(peer_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_DONE, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(rec.commit_calls == 1 && strcmp(rec.commit, "\xe4\xbd\xa0\xe5\xa5\xbd") == 0);
	CHECK(rec.preedit_calls == 2 && rec.preedit[0] == '\0');
	CHECK(rec.order_n == 3 && rec.order[1] == 1 && rec.order[2] == 2);

	/* Cursor rectangle is sent once and deduplicated when unchanged. */
	atom_wl_window_set_cursor_rect(&win, 12, 34, 8, 16);
	atom_wl_window_set_cursor_rect(&win, 12, 34, 8, 16);
	CHECK(dpy.ti_commit_serial == 2);
	CHECK(atom_wl_display_flush(&dpy) == 0);
	CHECK(peer_read(&srv) > 0);
	CHECK(peer_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 6); /* set_cursor_rectangle */
	CHECK(ev_i32(&ev) == 12 && ev_i32(&ev) == 34 &&
		ev_i32(&ev) == 8 && ev_i32(&ev) == 16);
	CHECK(peer_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 7); /* commit */
	CHECK(peer_next(&srv, &ev) == 0);

	/* Preedit set, then leave(surface) clears preedit and stops sending requests. */
	msg_init(&m);
	msg_str(&m, "abc");
	msg_i32(&m, 3);
	msg_i32(&m, 3);
	CHECK(peer_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_PREEDIT_STRING, &m) == 0);
	msg_init(&m);
	msg_u32(&m, 2);
	CHECK(peer_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_DONE, &m) == 0);
	msg_init(&m);
	msg_u32(&m, win.surface);
	CHECK(peer_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_LEAVE, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.ti_focus == NULL && !dpy.ti_enabled);
	CHECK(rec.preedit_calls == 4 && rec.preedit[0] == '\0');
	/* Cursor rect update while unfocused does not send wire traffic. */
	atom_wl_window_set_cursor_rect(&win, 20, 40, 8, 16);
	CHECK(dpy.ti_commit_serial == 2);

	atom_wl_window_close(&win);
	atom_wl_display_close(&dpy);
	peer_close(&srv);
}

struct mw_rec {
	int focus_in;
	int focus_out;
	uint32_t last_key;
	int keys;
	int closes;
};

static void mw_focus_in(void *ud, const uint32_t *codes, size_t n)
{
	(void)codes;
	(void)n;
	((struct mw_rec *)ud)->focus_in++;
}

static void mw_focus_out(void *ud)
{
	((struct mw_rec *)ud)->focus_out++;
}

static void mw_key(void *ud, uint32_t code, bool pressed)
{
	struct mw_rec *r = ud;
	if (pressed) {
		r->last_key = code;
		r->keys++;
	}
}

static void mw_close(void *ud)
{
	((struct mw_rec *)ud)->closes++;
}

static void test_multi_window_routing(void)
{
	int sv[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	fcntl(sv[1], F_SETFL, O_NONBLOCK);

	struct peer srv;
	peer_init(&srv, sv[1]);

	struct atom_wl_display dpy;
	memset(&dpy, 0, sizeof(dpy));
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	dpy.keyboard = object(&dpy, &tam_wire_keyboard_interface, &dpy);
	dpy.seat = object(&dpy, &tam_wire_seat_interface, &dpy);

	struct atom_wl_window_events cbs;
	memset(&cbs, 0, sizeof(cbs));
	cbs.focus_in = mw_focus_in;
	cbs.focus_out = mw_focus_out;
	cbs.key = mw_key;
	cbs.close = mw_close;

	struct mw_rec r1 = { 0 }, r2 = { 0 };
	struct atom_wl_window w1, w2;
	memset(&w1, 0, sizeof(w1));
	memset(&w2, 0, sizeof(w2));
	w1.dpy = w2.dpy = &dpy;
	w1.ev = w2.ev = &cbs;
	w1.ud = &r1;
	w2.ud = &r2;
	w1.surface = object(&dpy, &tam_wire_surface_interface, &w1);
	w1.toplevel = object(&dpy, &tam_wire_xdg_toplevel_interface, &w1);
	w2.surface = object(&dpy, &tam_wire_surface_interface, &w2);
	w2.toplevel = object(&dpy, &tam_wire_xdg_toplevel_interface, &w2);

	/* Keyboard enters w1, receives key 30; then switches to w2, receives key 31. */
	struct peer_msg m;
	msg_init(&m);
	msg_u32(&m, 1);
	msg_u32(&m, w1.surface);
	msg_u32(&m, 0); /* empty keys array */
	CHECK(peer_send(&srv, dpy.keyboard, ATOM_KEYBOARD_ENTER, &m) == 0);

	msg_init(&m);
	msg_u32(&m, 2);
	msg_u32(&m, 100);
	msg_u32(&m, 30);
	msg_u32(&m, 1);
	CHECK(peer_send(&srv, dpy.keyboard, ATOM_KEYBOARD_KEY, &m) == 0);

	msg_init(&m);
	msg_u32(&m, 3);
	msg_u32(&m, w2.surface);
	msg_u32(&m, 0);
	CHECK(peer_send(&srv, dpy.keyboard, ATOM_KEYBOARD_ENTER, &m) == 0);

	msg_init(&m);
	msg_u32(&m, 4);
	msg_u32(&m, 101);
	msg_u32(&m, 31);
	msg_u32(&m, 1);
	CHECK(peer_send(&srv, dpy.keyboard, ATOM_KEYBOARD_KEY, &m) == 0);

	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(r1.focus_in == 1 && r1.focus_out == 1 && r1.keys == 1 && r1.last_key == 30);
	CHECK(r2.focus_in == 1 && r2.focus_out == 0 && r2.keys == 1 && r2.last_key == 31);

	/* Closing w1 leaves w2 intact and receiving toplevel.close. */
	atom_wl_window_close(&w1);
	CHECK(dpy.kbd_focus == &w2);
	msg_init(&m);
	CHECK(peer_send(&srv, w2.toplevel, ATOM_TOPLEVEL_CLOSE, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(r1.closes == 0 && r2.closes == 1);

	msg_init(&m);
	msg_u32(&m, 25);
	msg_u32(&m, 300);
	CHECK(peer_send(&srv, dpy.keyboard, ATOM_KEYBOARD_REPEAT_INFO, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.repeat_rate == 25 && dpy.repeat_delay == 300);

	msg_init(&m);
	msg_u32(&m, 0); /* the seat lost its keyboard */
	CHECK(peer_send(&srv, dpy.seat, ATOM_SEAT_CAPABILITIES, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.kbd_focus == NULL && dpy.keyboard == 0 && r2.focus_out == 1);
	CHECK(dpy.repeat_rate == 0 && dpy.repeat_delay == 0);
	atom_wl_window_close(&w2);
	atom_wl_display_close(&dpy);
	peer_close(&srv);
}

struct managed_ime {
	unsigned before, after;
	int calls, leaves;
	char commit[20], preedit[20];
};

static void managed_focus(void *data, bool entered)
{
	struct managed_ime *m = data;
	if (!entered)
		m->leaves++;
}

static void managed_batch(void *data, unsigned before, unsigned after,
	const char *commit, const char *preedit, int32_t cursor)
{
	struct managed_ime *m = data;
	CHECK(cursor == 2);
	m->before = before;
	m->after = after;
	m->calls++;
	snprintf(m->commit, sizeof(m->commit), "%s", commit != NULL ? commit : "");
	snprintf(m->preedit, sizeof(m->preedit), "%s", preedit != NULL ? preedit : "");
}

static void send_ime_batch(struct peer *wire, uint32_t ti, unsigned serial)
{
	struct peer_msg msg;
	msg_init(&msg);
	msg_u32(&msg, 2);
	msg_u32(&msg, 1);
	CHECK(peer_send(wire, ti, ATOM_TEXT_INPUT_DELETE_SURROUNDING_TEXT, &msg) == 0);
	msg_init(&msg);
	msg_str(&msg, "ok");
	CHECK(peer_send(wire, ti, ATOM_TEXT_INPUT_COMMIT_STRING, &msg) == 0);
	msg_init(&msg);
	msg_str(&msg, "é");
	msg_i32(&msg, 2);
	msg_i32(&msg, 2);
	CHECK(peer_send(wire, ti, ATOM_TEXT_INPUT_PREEDIT_STRING, &msg) == 0);
	msg_init(&msg);
	msg_u32(&msg, serial);
	CHECK(peer_send(wire, ti, ATOM_TEXT_INPUT_DONE, &msg) == 0);
}

static void test_managed_ime(void)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		CHECK(false);
		return;
	}
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	struct peer peer;
	peer_init(&peer, sv[1]);
	struct atom_wl_display dpy = {0};
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	uint32_t ti = dpy.text_input = object(&dpy, &tam_wire_zwp_text_input_v3_interface, &dpy);
	const struct atom_wl_window_events cb = {
		.ime_focus = managed_focus, .ime_batch = managed_batch,
	};
	struct managed_ime results = {0};
	struct atom_wl_window win = {.dpy = &dpy, .ev = &cb, .ud = &results};
	win.surface = object(&dpy, &tam_wire_surface_interface, &win);
	struct peer_msg msg;
	msg_init(&msg);
	msg_u32(&msg, win.surface);
	CHECK(peer_send(&peer, ti, ATOM_TEXT_INPUT_ENTER, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!dpy.ti_enabled && !tam_wire_wants_write(dpy.wire));
	struct atom_wl_rect r = {12, 15, 1, 17};
	atom_wl_window_text_input_state(&win, "café!", 5, 3, r, false);
	CHECK(dpy.ti_enable_serial == 1);
	CHECK(atom_wl_display_flush(&dpy) == 0 && peer_read(&peer) > 0);
	struct peer_event ev;
	CHECK(peer_next(&peer, &ev) == 1 && ev.opcode == 1);
	CHECK(peer_next(&peer, &ev) == 1 && ev.opcode == 5);
	CHECK(peer_next(&peer, &ev) == 1 && ev.opcode == 3);
	CHECK(strcmp(ev_str(&ev), "café!") == 0);
	CHECK(ev_i32(&ev) == 5 && ev_i32(&ev) == 3);
	CHECK(peer_next(&peer, &ev) == 1 && ev.opcode == 4);
	CHECK(ev_u32(&ev) == 1);
	CHECK(peer_next(&peer, &ev) == 1 && ev.opcode == 6);
	CHECK(peer_next(&peer, &ev) == 1 && ev.opcode == 7);
	atom_wl_window_text_input_state(&win, "café!", 5, 3, r, false);
	CHECK(!tam_wire_wants_write(dpy.wire));
	atom_wl_window_text_input_state(&win, "café!", 5, 5, r, false);
	CHECK(dpy.ti_commit_serial == 2);

	send_ime_batch(&peer, ti, 1);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(results.calls == 1 && results.before == 2 && results.after == 1);
	CHECK(strcmp(results.commit, "ok") == 0 && strcmp(results.preedit, "é") == 0);
	CHECK(dpy.ti_wait_for_done);
	atom_wl_window_text_input_state(&win, "ok", 2, 2, r, true);
	CHECK(dpy.ti_commit_serial == 2);
	send_ime_batch(&peer, ti, 2);
	CHECK(atom_wl_display_dispatch(&dpy) == 0 && !dpy.ti_wait_for_done);
	CHECK(results.calls == 2);

	atom_wl_window_text_input_disable(&win);
	atom_wl_window_text_input_state(&win, "", 0, 0, r, false);
	send_ime_batch(&peer, ti, 2);
	CHECK(atom_wl_display_dispatch(&dpy) == 0 && results.calls == 2);
	msg_init(&msg);
	msg_u32(&msg, win.surface);
	CHECK(peer_send(&peer, ti, ATOM_TEXT_INPUT_LEAVE, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!dpy.ti_enabled && results.leaves == 1);
	atom_wl_window_close(&win);
	atom_wl_display_close(&dpy);
	peer_close(&peer);
}

static void test_selection_send(void)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		CHECK(false);
		return;
	}
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	struct peer peer;
	peer_init(&peer, sv[1]);
	struct atom_wl_display dpy = {0};
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	dpy.last_serial = 42;
	dpy.data_mgr = object(&dpy, &tam_wire_data_device_manager_interface, &dpy);
	dpy.data_device = object(&dpy, &tam_wire_data_device_interface, &dpy);
	struct atom_wl_window win = {.dpy = &dpy};
	CHECK(atom_wl_window_set_clipboard(&win, "café", 5));
	uint32_t first_source = dpy.clip_source;
	CHECK(atom_wl_window_set_clipboard(&win, "Zürich", 7));
	for (unsigned i = 0; i < 3; i++) {
		int p[2];
		if (pipe(p) != 0) {
			CHECK(false);
			break;
		}
		if (i == 2)
			close(p[0]); /* recipient disappeared before the write */
		struct peer_msg msg;
		msg_init(&msg);
		msg_str(&msg, "text/plain");
		msg_fd(&msg, p[1]);
		uint32_t source = i == 0 ? first_source : dpy.clip_source;
		CHECK(peer_send(&peer, source, ATOM_DATA_SOURCE_SEND, &msg) == 0);
		close(p[1]);
		CHECK(atom_wl_display_dispatch(&dpy) == 0);
		if (i != 2) {
			char buf[16] = {0};
			ssize_t n = read(p[0], buf, sizeof(buf));
			CHECK(i == 0 ? n == 0 : n == 7 && strcmp(buf, "Zürich") == 0);
			close(p[0]);
		}
	}
	atom_wl_display_close(&dpy);
	peer_close(&peer);
}

struct popup_wire_probe {
	struct atom_wl_window parent, popup;
	int configured, dismissed;
};

static void wire_popup_configure(void *data, int width, int height)
{
	struct popup_wire_probe *probe = data;
	CHECK(width == 112 && height == 90 && probe->popup.configured);
	probe->configured++;
}

static void wire_popup_done(void *data)
{
	struct popup_wire_probe *probe = data;
	probe->dismissed++;
	atom_wl_window_close(&probe->popup);
}

static const struct atom_wl_window_events wire_popup_events = {
	.configure = wire_popup_configure, .close = wire_popup_done,
};

static void wire_popup_open(void *data, uint32_t button, bool pressed, uint32_t time)
{
	(void)button;
	(void)time;
	struct popup_wire_probe *probe = data;
	struct atom_wl_display *dpy = probe->parent.dpy;
	CHECK(pressed && dpy->input_serial == 41);
	CHECK(atom_wl_popup_open_on(&probe->popup, &probe->parent,
		(struct atom_wl_rect){ 14, 26, 81, 30 }, 112, 90, dpy->input_serial,
		true, &wire_popup_events, probe) == 0);
}

static void test_popup_wire(void)
{
	int fd[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, fd) != 0) {
		CHECK(false);
		return;
	}
	fcntl(fd[0], F_SETFL, O_NONBLOCK);
	struct atom_wl_display dpy = {0};
	struct peer peer;
	dpy.wire = tam_wire_create(fd[0], TAM_WIRE_CLIENT, NULL);
	peer_init(&peer, fd[1]);
	struct popup_wire_probe probe = {0};
	const struct atom_wl_window_events events = { .pointer_button = wire_popup_open };
	probe.parent = (struct atom_wl_window){
		.dpy = &dpy, .ev = &events, .ud = &probe, .configured = true,
		.buffer_scale = 1,
	};
	dpy.wm_base = object(&dpy, &tam_wire_xdg_wm_base_interface, &dpy);
	dpy.seat = object(&dpy, &tam_wire_seat_interface, &dpy);
	dpy.compositor = object(&dpy, &tam_wire_compositor_interface, &dpy);
	dpy.pointer = object(&dpy, &tam_wire_pointer_interface, &dpy);
	probe.parent.xdg_surface = object(&dpy, &tam_wire_xdg_surface_interface, &probe.parent);
	probe.parent.toplevel = object(&dpy, &tam_wire_xdg_toplevel_interface, &probe.parent);
	dpy.ptr_focus = &probe.parent;

	struct peer_msg msg;
	msg_init(&msg);
	msg_u32(&msg, 41);
	msg_u32(&msg, 12);
	msg_u32(&msg, 272);
	msg_u32(&msg, 1);
	CHECK(peer_send(&peer, dpy.pointer, ATOM_POINTER_BUTTON, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.input_serial == 0 && dpy.last_serial == 41);
	CHECK(atom_wl_display_flush(&dpy) == 0 && peer_read(&peer) > 0);
	struct peer_event ev;
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == dpy.wm_base && ev.opcode == 1);
	uint32_t pos = ev_u32(&ev);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == pos && ev.opcode == 1);
	CHECK(ev_i32(&ev) == 112 && ev_i32(&ev) == 90);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == pos && ev.opcode == 2);
	CHECK(ev_i32(&ev) == 14 && ev_i32(&ev) == 26 &&
		ev_i32(&ev) == 81 && ev_i32(&ev) == 30);
	for (uint16_t op = 3; op <= 5; op++)
		CHECK(peer_next(&peer, &ev) == 1 && ev.object == pos && ev.opcode == op);
	uint32_t surface = probe.popup.surface, xs = probe.popup.xdg_surface;
	uint32_t popup = probe.popup.popup;
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == dpy.compositor && ev.opcode == 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == dpy.wm_base && ev.opcode == 2);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == xs && ev.opcode == 2);
	CHECK(ev_u32(&ev) == popup && ev_u32(&ev) == probe.parent.xdg_surface &&
		ev_u32(&ev) == pos);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == pos && ev.opcode == 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == popup && ev.opcode == 1);
	CHECK(ev_u32(&ev) == dpy.seat && ev_u32(&ev) == 41);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == surface && ev.opcode == 6);
	CHECK(peer_next(&peer, &ev) == 0);

	msg_init(&msg);
	msg_i32(&msg, 14);
	msg_i32(&msg, 56);
	msg_i32(&msg, 112);
	msg_i32(&msg, 90);
	CHECK(peer_send(&peer, popup, ATOM_POPUP_CONFIGURE, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(probe.configured == 0);
	msg_init(&msg);
	msg_u32(&msg, 57);
	CHECK(peer_send(&peer, xs, ATOM_XDG_SURFACE_CONFIGURE, &msg) == 0);
	msg_init(&msg);
	CHECK(peer_send(&peer, popup, ATOM_POPUP_DONE, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(probe.configured == 1 && probe.dismissed == 1 && probe.popup.dpy == NULL);
	CHECK(atom_wl_display_flush(&dpy) == 0 && peer_read(&peer) > 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == xs && ev.opcode == 4);
	CHECK(ev_u32(&ev) == 57);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == popup && ev.opcode == 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == xs && ev.opcode == 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == surface && ev.opcode == 0);
	peer_close(&peer);
	tam_wire_destroy(dpy.wire);
}

static void capture_changed(void *data)
{
	int *changes = data;
	(*changes)++;
}

static void test_panel_hover(void)
{
	int fd[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, fd) == 0);
	struct peer peer;
	peer_init(&peer, fd[1]);
	struct atom_wl_display dpy = {.wire = tam_wire_create(fd[0], TAM_WIRE_CLIENT, NULL)};
	struct atom_wl_window win = {.dpy = &dpy};
	win.surface = object(&dpy, &tam_wire_surface_interface, &win);
	struct atom_wl_rect a = {1, 5, 24, 25}, b = {50, 10, 75, 50};
	atom_wl_preserve_hover(&win, a, b, 150);
	dpy.panel_hover = object(&dpy, &tam_wire_tam_panel_hover_v1_interface, &dpy);
	atom_wl_preserve_hover(&win, a, b, 150);
	CHECK(!tam_wire_wants_write(dpy.wire));
	dpy.ptr_focus = &win;
	dpy.pointer_enter_serial = 42;
	atom_wl_preserve_hover(&win, a, b, 150);
	CHECK(atom_wl_display_flush(&dpy) == 0 && peer_read(&peer) > 0);
	struct peer_event ev;
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == dpy.panel_hover && ev.opcode == 1);
	CHECK(ev_u32(&ev) == win.surface && ev_u32(&ev) == 42);
	CHECK(ev_u32(&ev) == 205 && ev_u32(&ev) == 4 * 256);
	CHECK(ev_u32(&ev) == 20 * 256 - 205 && ev_u32(&ev) == 20 * 256);
	CHECK(ev_u32(&ev) == 40 * 256 && ev_u32(&ev) == 8 * 256);
	CHECK(ev_u32(&ev) == 60 * 256 && ev_u32(&ev) == 40 * 256);
	CHECK(peer_next(&peer, &ev) == 0);
	atom_wl_display_close(&dpy);
	peer_close(&peer);
}

static void test_inhibitor_and_cursor(void)
{
	int fd[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, fd) != 0) {
		CHECK(false);
		return;
	}
	fcntl(fd[0], F_SETFL, O_NONBLOCK);
	struct atom_wl_display dpy = {0};
	struct peer peer;
	dpy.wire = tam_wire_create(fd[0], TAM_WIRE_CLIENT, NULL);
	peer_init(&peer, fd[1]);
	int changes = 0;
	const struct atom_wl_window_events callbacks = {
		.shortcuts_inhibit_changed = capture_changed,
	};
	struct atom_wl_window win = { .dpy = &dpy, .ev = &callbacks, .ud = &changes };
	win.surface = object(&dpy, &tam_wire_surface_interface, &win);
	win.toplevel = object(&dpy, &tam_wire_xdg_toplevel_interface, &win);
	dpy.seat = object(&dpy, &tam_wire_seat_interface, &dpy);
	dpy.keyboard = object(&dpy, &tam_wire_keyboard_interface, &dpy);
	CHECK(!atom_wl_window_inhibit_shortcuts(&win, true));
	dpy.shortcuts_inhibit_mgr = object(&dpy, &tam_wire_zwp_keyboard_shortcuts_inhibit_manager_v1_interface, &dpy);
	CHECK(atom_wl_window_shortcuts_inhibit_available(&win));
	CHECK(atom_wl_window_inhibit_shortcuts(&win, true));
	CHECK(atom_wl_window_inhibit_shortcuts(&win, true));
	uint32_t id = win.shortcuts_inhibitor;
	struct peer_event ev;
	CHECK(atom_wl_display_flush(&dpy) == 0 && peer_read(&peer) > 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == dpy.shortcuts_inhibit_mgr && ev.opcode == 1);
	CHECK(ev_u32(&ev) == id && ev_u32(&ev) == win.surface && ev_u32(&ev) == dpy.seat);
	CHECK(peer_next(&peer, &ev) == 0);

	struct peer_msg msg;
	msg_init(&msg);
	CHECK(peer_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_ACTIVE, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 0);
	msg_u32(&msg, 55);
	msg_u32(&msg, win.surface);
	msg_u32(&msg, 0); /* empty array of held keys */
	CHECK(peer_send(&peer, dpy.keyboard, ATOM_KEYBOARD_ENTER, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(atom_wl_window_shortcuts_inhibit_active(&win) && changes == 1);

	msg_init(&msg);
	CHECK(peer_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_INACTIVE, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 2);
	CHECK(peer_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_ACTIVE, &msg) == 0);
	msg_u32(&msg, 56);
	msg_u32(&msg, win.surface);
	CHECK(peer_send(&peer, dpy.keyboard, ATOM_KEYBOARD_LEAVE, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 4);

	msg_init(&msg);
	msg_u32(&msg, 57);
	msg_u32(&msg, win.surface);
	msg_u32(&msg, 0);
	CHECK(peer_send(&peer, dpy.keyboard, ATOM_KEYBOARD_ENTER, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 4);
	msg_init(&msg);
	CHECK(peer_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_ACTIVE, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(atom_wl_window_shortcuts_inhibit_active(&win) && changes == 5);

	CHECK(atom_wl_window_inhibit_shortcuts(&win, false));
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 6);
	msg_init(&msg);
	CHECK(peer_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_ACTIVE, &msg) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(changes == 6);
	CHECK(atom_wl_display_flush(&dpy) == 0 && peer_read(&peer) > 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == id && ev.opcode == 0);
	CHECK(peer_next(&peer, &ev) == 0);

	dpy.ptr_focus = &win;
	dpy.pointer_enter_serial = 66;
	dpy.last_serial = 70;
	dpy.cursor_shape_dev = object(&dpy, &tam_wire_wp_cursor_shape_device_v1_interface, &dpy);
	atom_wl_window_set_cursor(&win, ATOM_CURSOR_SHAPE_COL_RESIZE);
	CHECK(atom_wl_display_flush(&dpy) == 0 && peer_read(&peer) > 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == dpy.cursor_shape_dev && ev.opcode == 1);
	CHECK(ev_u32(&ev) == 66 && ev_u32(&ev) == ATOM_CURSOR_SHAPE_COL_RESIZE);

	CHECK(atom_wl_window_inhibit_shortcuts(&win, true));
	id = win.shortcuts_inhibitor;
	uint32_t top = win.toplevel, surface = win.surface;
	atom_wl_window_close(&win);
	CHECK(atom_wl_display_flush(&dpy) == 0 && peer_read(&peer) > 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == dpy.shortcuts_inhibit_mgr && ev.opcode == 1);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == id && ev.opcode == 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == top && ev.opcode == 0);
	CHECK(peer_next(&peer, &ev) == 1 && ev.object == surface && ev.opcode == 0);

	tam_wire_destroy(dpy.wire);
	peer_close(&peer);
}

struct layer_rec {
	int configures, closes;
	int width, height;
};

static void layer_configure(void *ud, int width, int height)
{
	struct layer_rec *r = ud;
	r->configures++;
	r->width = width;
	r->height = height;
}

static void layer_closed(void *ud)
{
	struct layer_rec *r = ud;
	r->closes++;
}

static void test_layer_wire(void)
{
	int sv[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	fcntl(sv[1], F_SETFL, O_NONBLOCK);
	struct peer srv;
	peer_init(&srv, sv[1]);

	struct atom_wl_display dpy;
	memset(&dpy, 0, sizeof(dpy));
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	dpy.compositor = object(&dpy, &tam_wire_compositor_interface, &dpy);
	dpy.shm = object(&dpy, &tam_wire_shm_interface, &dpy);
	dpy.layer_shell = object(&dpy, &tam_wire_zwlr_layer_shell_v1_interface, &dpy);
	dpy.noutputs = 1;
	dpy.outputs[0].global = 7;
	dpy.outputs[0].id = object(&dpy, &tam_wire_output_interface, &dpy);
	dpy.outputs[0].scale = 1;

	struct layer_rec rec;
	memset(&rec, 0, sizeof(rec));
	struct atom_wl_window_events cbs;
	memset(&cbs, 0, sizeof(cbs));
	cbs.configure = layer_configure;
	cbs.close = layer_closed;
	struct atom_wl_window win;
	CHECK(atom_wl_layer_open_on(&win, &dpy, "org.tamlinux.test",
		dpy.outputs[0].id, ATOM_LAYER_TOP, ATOM_ANCHOR_TOP, 200, 32,
		&cbs, &rec) == 0);
	CHECK(win.layer_surface != 0 && win.output == dpy.outputs[0].id);

	/* The setup requests reach the compositor in order. */
	CHECK(tam_wire_flush(dpy.wire, NULL) == 0);
	CHECK(peer_read(&srv) > 0);
	struct peer_event ev;
	CHECK(peer_next(&srv, &ev) == 1);
	CHECK(ev.object == dpy.compositor && ev.opcode == 0); /* create_surface */
	CHECK(peer_next(&srv, &ev) == 1);
	CHECK(ev.object == dpy.layer_shell && ev.opcode == 0);
	uint32_t new_id = ev_u32(&ev);
	CHECK(new_id == win.layer_surface);
	CHECK(ev_u32(&ev) == win.surface); /* wl_surface */
	CHECK(ev_u32(&ev) == dpy.outputs[0].id);
	CHECK(ev_u32(&ev) == ATOM_LAYER_TOP);
	const char *ns = ev_str(&ev);
	CHECK(ns != NULL && strcmp(ns, "org.tamlinux.test") == 0);
	CHECK(!ev.bad);
	CHECK(peer_next(&srv, &ev) == 1); /* set_anchor */
	CHECK(ev.object == win.layer_surface && ev.opcode == 1);
	CHECK(ev_u32(&ev) == ATOM_ANCHOR_TOP);
	CHECK(peer_next(&srv, &ev) == 1); /* set_size */
	CHECK(ev.object == win.layer_surface && ev.opcode == 0);
	CHECK(ev_u32(&ev) == 200 && ev_u32(&ev) == 32);

	/* Settings made after opening go out before the one first commit. */
	atom_wl_layer_set_exclusive_zone(&win, -1);
	atom_wl_layer_commit(&win);
	atom_wl_layer_commit(&win);
	CHECK(tam_wire_flush(dpy.wire, NULL) == 0);
	CHECK(peer_read(&srv) > 0);
	int32_t zone = 0;
	int commits = 0;
	while (peer_next(&srv, &ev) == 1) {
		if (ev.object == win.layer_surface && ev.opcode == 2) {
			CHECK(commits == 0);
			zone = ev_i32(&ev);
		} else if (ev.object == win.surface && ev.opcode == 6) {
			commits++;
		}
	}
	CHECK(zone == -1 && commits == 1);

	/* An open surface can move to another edge. */
	atom_wl_layer_set_anchor(&win, ATOM_ANCHOR_BOTTOM);
	atom_wl_layer_set_anchor(&win, 16); /* not an edge: ignored */
	CHECK(win.layer_anchor == ATOM_ANCHOR_BOTTOM);
	CHECK(tam_wire_flush(dpy.wire, NULL) == 0);
	CHECK(peer_read(&srv) > 0);
	CHECK(peer_next(&srv, &ev) == 1);
	CHECK(ev.object == win.layer_surface && ev.opcode == 1);
	CHECK(ev_u32(&ev) == ATOM_ANCHOR_BOTTOM);
	CHECK(peer_next(&srv, &ev) == 0);
	/* A surface with no width of its own keeps both side anchors. */
	win.layer_stretch = ATOM_ANCHOR_LEFT | ATOM_ANCHOR_RIGHT;
	atom_wl_layer_set_anchor(&win, ATOM_ANCHOR_TOP);
	CHECK(tam_wire_flush(dpy.wire, NULL) == 0);
	CHECK(peer_read(&srv) > 0);
	CHECK(peer_next(&srv, &ev) == 1);
	CHECK(ev_u32(&ev) == (ATOM_ANCHOR_TOP | ATOM_ANCHOR_LEFT |
		ATOM_ANCHOR_RIGHT));
	win.layer_stretch = 0;

	/* A panel grows, and stops asking for the keyboard alone. */
	atom_wl_layer_set_size(&win, 300, 200);
	atom_wl_layer_set_size(&win, 0, 200); /* no size of its own: ignored */
	atom_wl_layer_set_keyboard(&win, true);
	atom_wl_layer_set_keyboard_on_demand(&win);
	CHECK(tam_wire_flush(dpy.wire, NULL) == 0);
	CHECK(peer_read(&srv) > 0);
	CHECK(peer_next(&srv, &ev) == 1 && ev.opcode == 0);
	CHECK(ev_u32(&ev) == 300 && ev_u32(&ev) == 200);
	CHECK(peer_next(&srv, &ev) == 1 && ev.opcode == 4 && ev_u32(&ev) == 1);
	CHECK(peer_next(&srv, &ev) == 1 && ev.opcode == 4 && ev_u32(&ev) == 2);
	CHECK(peer_next(&srv, &ev) == 0);

	/* A configure is acked and forwarded to the widget root. */
	struct peer_msg m;
	msg_init(&m);
	msg_u32(&m, 55);
	msg_u32(&m, 200);
	msg_u32(&m, 32);
	CHECK(peer_send(&srv, win.layer_surface,
		ATOM_LAYER_SURFACE_CONFIGURE, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(rec.configures == 1 && rec.width == 200 && rec.height == 32);
	CHECK(win.configured);
	CHECK(tam_wire_flush(dpy.wire, NULL) == 0);
	CHECK(peer_read(&srv) > 0);
	bool acked = false;
	while (peer_next(&srv, &ev) == 1) {
		if (ev.object == win.layer_surface && ev.opcode == 6) {
			acked = ev_u32(&ev) == 55 && !ev.bad;
		}
	}
	CHECK(acked);

	/* Output metadata fills the advertised list. */
	msg_init(&m);
	msg_i32(&m, 0); /* x */
	msg_i32(&m, 0); /* y */
	msg_i32(&m, 600); /* physical width */
	msg_i32(&m, 340); /* physical height */
	msg_u32(&m, 0); /* subpixel */
	msg_str(&m, "Tam"); /* make */
	msg_str(&m, "Headless"); /* model */
	msg_i32(&m, 0); /* transform */
	CHECK(peer_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_GEOMETRY,
		&m) == 0);
	msg_init(&m);
	msg_u32(&m, 1); /* current */
	msg_i32(&m, 1280);
	msg_i32(&m, 720);
	msg_i32(&m, 16667);
	CHECK(peer_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_MODE, &m) == 0);
	msg_init(&m);
	msg_i32(&m, 2);
	CHECK(peer_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_SCALE, &m) == 0);
	msg_init(&m);
	msg_str(&m, "DP-42");
	CHECK(peer_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_NAME, &m) == 0);
	msg_init(&m);
	msg_str(&m, "Tamlinux headless output");
	CHECK(peer_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_DESCRIPTION,
		&m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.outputs[0].width == 1280 && dpy.outputs[0].height == 720);
	CHECK(dpy.outputs[0].scale == 2);
	CHECK(strcmp(dpy.outputs[0].name, "DP-42") == 0);

	msg_init(&m);
	CHECK(peer_send(&srv, win.layer_surface,
		ATOM_LAYER_SURFACE_CLOSED, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(rec.closes == 1);

	atom_wl_window_close(&win);
	CHECK(win.layer_surface == 0 && win.surface == 0);
	tam_wire_destroy(dpy.wire);
	peer_close(&srv);
}

/* Send a keymap event whose file holds len bytes of text, and dispatch. */
static void send_keymap(struct peer *srv, struct atom_wl_display *dpy,
	uint32_t format, const char *text, size_t len, uint32_t size)
{
	FILE *f = tmpfile();
	CHECK(f != NULL);
	if (f == NULL)
		return;
	CHECK(fwrite(text, 1, len, f) == len && fflush(f) == 0);
	struct peer_msg m;
	msg_init(&m);
	msg_u32(&m, format);
	msg_fd(&m, fileno(f));
	msg_u32(&m, size);
	CHECK(peer_send(srv, dpy->keyboard, ATOM_KEYBOARD_KEYMAP, &m) == 0);
	CHECK(atom_wl_display_dispatch(dpy) == 0);
	fclose(f);
}

static void test_keymap_wire(void)
{
	int sv[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	struct peer srv;
	peer_init(&srv, sv[1]);
	struct atom_wl_display dpy;
	memset(&dpy, 0, sizeof(dpy));
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	dpy.keyboard = object(&dpy, &tam_wire_keyboard_interface, &dpy);

	struct tam_keymap km;
	const struct tam_keymap_spec spec = { .layouts = "us,de" };
	CHECK(tam_keymap_compile(&km, &spec, NULL) == TAM_KEYMAP_OK);
	static char text[TAM_KEYMAP_XKB_V1_MAX_SIZE];
	size_t len = 0;
	CHECK(tam_keymap_to_xkb_v1(&km, text, sizeof(text), &len, NULL) ==
		TAM_KEYMAP_OK);
	uint32_t size = (uint32_t)len + 1; /* the NUL, as compositors send it */

	send_keymap(&srv, &dpy, 1, text, size, size);
	CHECK(dpy.keymap.group_count == 2 && !dpy.keymap_warned);

	struct peer_msg m;
	msg_init(&m);
	msg_u32(&m, 1); /* serial */
	msg_u32(&m, 0);
	msg_u32(&m, 0);
	msg_u32(&m, 0);
	msg_u32(&m, 1); /* group */
	CHECK(peer_send(&srv, dpy.keyboard, ATOM_KEYBOARD_MODIFIERS, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.group == 1);

	static const char foreign[] = "xkb_keymap {\n};\n";
	static char big[TAM_KEYMAP_XKB_V1_MAX_SIZE + 1];
	memset(big, 'x', sizeof(big));
	const struct {
		uint32_t format;
		const char *text;
		size_t len;
		uint32_t size;
	} bad[] = {
		{ 1, foreign, sizeof(foreign), sizeof(foreign) },
		{ 1, big, sizeof(big), sizeof(big) },
		{ 1, text, size / 2, size / 2 }, /* cut short */
		{ 1, text, size / 2, size },     /* shorter than announced */
		{ 1, text, size, 0 },
		{ 0, text, size, size },         /* no_keymap */
	};
	for (size_t i = 0; i < sizeof(bad) / sizeof(*bad); i++) {
		send_keymap(&srv, &dpy, 1, text, size, size);
		CHECK(dpy.keymap.group_count == 2);
		send_keymap(&srv, &dpy, bad[i].format, bad[i].text, bad[i].len,
			bad[i].size);
		CHECK(dpy.keymap.group_count == 0 && dpy.keymap_warned);
	}
	atom_wl_display_close(&dpy);
	peer_close(&srv);
}

/* The last message the client sent. */
static bool sent(struct atom_wl_display *dpy, struct peer *p, struct peer_event *ev)
{
	return tam_wire_flush(dpy->wire, NULL) == 0 && peer_read(p) > 0 &&
		peer_next(p, ev) == 1;
}

/* Every request goes out, to the right object, with the opcode the
 * protocol gives that name. */
static void test_requests(void)
{
	int sv[2], p[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0 && pipe(p) == 0);
	struct peer srv;
	peer_init(&srv, sv[1]);
	struct atom_wl_display dpy = {0};
	struct tam_wire *w = dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
#define REQ(table, request, call)                                             \
	do {                                                                  \
		const struct tam_wire_interface *iface = &tam_wire_##table##_interface; \
		struct peer_event ev;                                         \
		uint32_t o = iface == &tam_wire_display_interface ? 1 :       \
			object(&dpy, iface, NULL);                            \
		(void)call;                                                   \
		bool ok = sent(&dpy, &srv, &ev) && ev.object == o &&          \
			ev.opcode < iface->method_count &&                    \
			strcmp(iface->methods[ev.opcode].name, request) == 0; \
		if (!ok)                                                      \
			fprintf(stderr, "  %s.%s\n", iface->name, request);   \
		CHECK(ok);                                                    \
	} while (0)
	REQ(display, "sync", atom_wl_display_sync(w, NULL));
	REQ(display, "get_registry", atom_wl_display_get_registry(w, NULL));
	REQ(registry, "bind", atom_registry_bind(w, o, 1,
		&tam_wire_shm_interface, 1, NULL));
	REQ(compositor, "create_surface", atom_compositor_create_surface(w, o,
		NULL));
	REQ(surface, "attach", atom_surface_attach(w, o, 5));
	REQ(surface, "damage_buffer", atom_surface_damage_buffer(w, o, 0, 0, 1,
		1));
	REQ(surface, "set_buffer_scale", atom_surface_set_buffer_scale(w, o, 2));
	REQ(surface, "frame", atom_surface_frame(w, o, NULL));
	REQ(surface, "commit", atom_surface_commit(w, o));
	REQ(surface, "destroy", atom_surface_destroy(w, o));
	REQ(shm, "create_pool", atom_shm_create_pool(w, o, p[0], 64));
	REQ(shm_pool, "create_buffer", atom_shm_pool_create_buffer(w, o, 0, 1,
		1, 4, 1, NULL));
	REQ(shm_pool, "destroy", atom_shm_pool_destroy(w, o));
	REQ(buffer, "destroy", atom_buffer_destroy(w, o));
	REQ(seat, "get_pointer", atom_seat_get_pointer(w, o, NULL));
	REQ(pointer, "release", atom_pointer_release(w, o));
	REQ(seat, "get_keyboard", atom_seat_get_keyboard(w, o, NULL));
	REQ(keyboard, "release", atom_keyboard_release(w, o));
	REQ(zwp_keyboard_shortcuts_inhibit_manager_v1, "inhibit_shortcuts",
		atom_shortcuts_inhibit_create(w, o, 4, 3, NULL));
	REQ(zwp_keyboard_shortcuts_inhibitor_v1, "destroy",
		atom_shortcuts_inhibit_destroy(w, o));
	REQ(zwp_keyboard_shortcuts_inhibit_manager_v1, "destroy",
		atom_shortcuts_inhibit_mgr_destroy(w, o));
	REQ(wp_cursor_shape_manager_v1, "get_pointer",
		atom_cursor_shape_get_pointer(w, o, 8, NULL));
	REQ(wp_cursor_shape_device_v1, "set_shape", atom_cursor_shape_set(w, o,
		1, ATOM_CURSOR_SHAPE_TEXT));
	REQ(wp_cursor_shape_device_v1, "destroy", atom_cursor_shape_destroy(w, o));
	REQ(data_device_manager, "create_data_source",
		atom_data_mgr_create_source(w, o, NULL));
	REQ(data_device_manager, "get_data_device", atom_data_mgr_get_device(w,
		o, 3, NULL));
	REQ(data_device, "set_selection", atom_data_device_set_selection(w, o,
		18, 1));
	REQ(data_source, "offer", atom_data_source_offer(w, o, "text/plain"));
	REQ(data_source, "destroy", atom_data_source_destroy(w, o));
	REQ(data_offer, "receive", atom_data_offer_receive(w, o, "text/plain",
		p[0]));
	REQ(data_offer, "destroy", atom_data_offer_destroy(w, o));
	REQ(zwp_primary_selection_device_manager_v1, "create_source",
		atom_primary_mgr_create_source(w, o, NULL));
	REQ(zwp_primary_selection_device_manager_v1, "get_device",
		atom_primary_mgr_get_device(w, o, 3, NULL));
	REQ(zwp_primary_selection_device_v1, "set_selection",
		atom_primary_device_set_selection(w, o, 22, 1));
	REQ(zwp_primary_selection_source_v1, "offer",
		atom_primary_source_offer(w, o, "text/plain"));
	REQ(zwp_primary_selection_source_v1, "destroy",
		atom_primary_source_destroy(w, o));
	REQ(zwp_primary_selection_offer_v1, "receive",
		atom_primary_offer_receive(w, o, "text/plain", p[0]));
	REQ(zwp_primary_selection_offer_v1, "destroy",
		atom_primary_offer_destroy(w, o));
	REQ(xdg_wm_base, "pong", atom_wm_base_pong(w, o, 1));
	REQ(xdg_wm_base, "get_xdg_surface", atom_wm_base_get_xdg_surface(w, o,
		4, NULL));
	REQ(xdg_surface, "get_toplevel", atom_xdg_surface_get_toplevel(w, o,
		NULL));
	REQ(xdg_surface, "ack_configure", atom_xdg_surface_ack_configure(w, o, 1));
	REQ(xdg_surface, "destroy", atom_xdg_surface_destroy(w, o));
	REQ(xdg_toplevel, "set_title", atom_toplevel_set_title(w, o, "t"));
	REQ(xdg_toplevel, "set_app_id", atom_toplevel_set_app_id(w, o, "a"));
	REQ(xdg_toplevel, "destroy", atom_toplevel_destroy(w, o));
	REQ(wp_viewporter, "get_viewport", atom_viewporter_get_viewport(w, o, 4,
		NULL));
	REQ(wp_viewport, "set_destination", atom_viewport_set_destination(w, o,
		640, 480));
	REQ(wp_viewport, "destroy", atom_viewport_destroy(w, o));
	REQ(wp_fractional_scale_manager_v1, "get_fractional_scale",
		atom_fractional_get(w, o, 4, NULL));
	REQ(wp_fractional_scale_v1, "destroy", atom_fractional_destroy(w, o));
	REQ(zwp_text_input_manager_v3, "get_text_input",
		atom_text_input_mgr_get(w, o, 3, NULL));
	REQ(zwp_text_input_v3, "enable", atom_text_input_enable(w, o));
	REQ(zwp_text_input_v3, "disable", atom_text_input_disable(w, o));
	REQ(zwp_text_input_v3, "set_content_type",
		atom_text_input_set_content_type(w, o, ATOM_TEXT_INPUT_HINT_NONE, ATOM_TEXT_INPUT_PURPOSE_TERMINAL));
	REQ(zwp_text_input_v3, "set_cursor_rectangle",
		atom_text_input_set_cursor_rectangle(w, o, 10, 20, 8, 16));
	REQ(zwp_text_input_v3, "commit", atom_text_input_commit(w, o));
	REQ(zwp_text_input_v3, "destroy", atom_text_input_destroy(w, o));
	REQ(zwlr_layer_shell_v1, "get_layer_surface",
		atom_layer_shell_get_layer_surface(w, o, 4, 0, 2, "test", NULL));
	REQ(zwlr_layer_shell_v1, "destroy", atom_layer_shell_destroy(w, o));
	REQ(zwlr_layer_surface_v1, "set_size", atom_layer_surface_set_size(w, o,
		100, 30));
	REQ(zwlr_layer_surface_v1, "set_anchor",
		atom_layer_surface_set_anchor(w, o, ATOM_ANCHOR_TOP));
	REQ(zwlr_layer_surface_v1, "set_exclusive_zone",
		atom_layer_surface_set_exclusive_zone(w, o, 32));
	REQ(zwlr_layer_surface_v1, "set_margin",
		atom_layer_surface_set_margin(w, o, 1, 2, 3, 4));
	REQ(zwlr_layer_surface_v1, "set_keyboard_interactivity",
		atom_layer_surface_set_keyboard_interactivity(w, o, 0));
	REQ(zwlr_layer_surface_v1, "ack_configure",
		atom_layer_surface_ack_configure(w, o, 7));
	REQ(zwlr_layer_surface_v1, "destroy", atom_layer_surface_destroy(w, o));
#undef REQ
	/* A bind names its interface and version before the new id. */
	struct peer_event ev;
	uint32_t registry = object(&dpy, &tam_wire_registry_interface, NULL);
	uint32_t id = atom_registry_bind(w, registry, 7, &tam_wire_seat_interface, 5,
		NULL);
	CHECK(id != 0 && sent(&dpy, &srv, &ev));
	CHECK(ev_u32(&ev) == 7 && strcmp(ev_str(&ev), "wl_seat") == 0);
	CHECK(ev_u32(&ev) == 5 && ev_u32(&ev) == id && !ev.bad && ev.len == 0);
	/* What an object creates has its version. */
	uint32_t pointer = atom_seat_get_pointer(w, id, NULL);
	CHECK(tam_wire_object_get(w, pointer)->version == 5);

	/* A request too long to send creates nothing and keeps its id free. */
	static char name[5000];
	memset(name, 'x', sizeof(name) - 1);
	uint32_t shell = object(&dpy, &tam_wire_zwlr_layer_shell_v1_interface, NULL);
	CHECK(atom_layer_shell_get_layer_surface(w, shell, registry, 0, 2, name,
		NULL) == 0);
	CHECK(object(&dpy, &tam_wire_callback_interface, NULL) == shell + 1);
	CHECK(!tam_wire_failed(w));

	close(p[0]);
	close(p[1]);
	tam_wire_destroy(w);
	peer_close(&srv);
}

/* The event numbers we handle are the protocol's. */
static void test_event_numbers(void)
{
#define EVT(table, event, value) \
	CHECK(strcmp(tam_wire_##table##_interface.events[value].name, event) == 0)
	EVT(display, "error", ATOM_DISPLAY_ERROR);
	EVT(display, "delete_id", ATOM_DISPLAY_DELETE_ID);
	EVT(registry, "global", ATOM_REGISTRY_GLOBAL);
	EVT(callback, "done", ATOM_CALLBACK_DONE);
	EVT(surface, "preferred_buffer_scale",
		ATOM_SURFACE_PREFERRED_BUFFER_SCALE);
	EVT(output, "geometry", ATOM_OUTPUT_GEOMETRY);
	EVT(output, "mode", ATOM_OUTPUT_MODE);
	EVT(output, "done", ATOM_OUTPUT_DONE);
	EVT(output, "scale", ATOM_OUTPUT_SCALE);
	EVT(output, "name", ATOM_OUTPUT_NAME);
	EVT(output, "description", ATOM_OUTPUT_DESCRIPTION);
	EVT(zwlr_layer_surface_v1, "configure", ATOM_LAYER_SURFACE_CONFIGURE);
	EVT(zwlr_layer_surface_v1, "closed", ATOM_LAYER_SURFACE_CLOSED);
	EVT(buffer, "release", ATOM_BUFFER_RELEASE);
	EVT(seat, "capabilities", ATOM_SEAT_CAPABILITIES);
	EVT(keyboard, "keymap", ATOM_KEYBOARD_KEYMAP);
	EVT(keyboard, "enter", ATOM_KEYBOARD_ENTER);
	EVT(keyboard, "leave", ATOM_KEYBOARD_LEAVE);
	EVT(keyboard, "key", ATOM_KEYBOARD_KEY);
	EVT(keyboard, "modifiers", ATOM_KEYBOARD_MODIFIERS);
	EVT(keyboard, "repeat_info", ATOM_KEYBOARD_REPEAT_INFO);
	EVT(pointer, "enter", ATOM_POINTER_ENTER);
	EVT(pointer, "leave", ATOM_POINTER_LEAVE);
	EVT(pointer, "motion", ATOM_POINTER_MOTION);
	EVT(pointer, "button", ATOM_POINTER_BUTTON);
	EVT(pointer, "axis", ATOM_POINTER_AXIS);
	EVT(pointer, "frame", ATOM_POINTER_FRAME);
	EVT(pointer, "axis_discrete", ATOM_POINTER_AXIS_DISCRETE);
	EVT(pointer, "axis_value120", ATOM_POINTER_AXIS_VALUE120);
	EVT(data_offer, "offer", ATOM_DATA_OFFER_OFFER);
	EVT(data_source, "send", ATOM_DATA_SOURCE_SEND);
	EVT(data_source, "cancelled", ATOM_DATA_SOURCE_CANCELLED);
	EVT(data_device, "data_offer", ATOM_DATA_DEVICE_DATA_OFFER);
	EVT(data_device, "selection", ATOM_DATA_DEVICE_SELECTION);
	EVT(zwp_primary_selection_offer_v1, "offer", ATOM_PRIMARY_OFFER_OFFER);
	EVT(zwp_primary_selection_source_v1, "send", ATOM_PRIMARY_SOURCE_SEND);
	EVT(zwp_primary_selection_source_v1, "cancelled",
		ATOM_PRIMARY_SOURCE_CANCELLED);
	EVT(zwp_primary_selection_device_v1, "data_offer",
		ATOM_PRIMARY_DEVICE_DATA_OFFER);
	EVT(zwp_primary_selection_device_v1, "selection",
		ATOM_PRIMARY_DEVICE_SELECTION);
	EVT(xdg_wm_base, "ping", ATOM_WM_BASE_PING);
	EVT(xdg_surface, "configure", ATOM_XDG_SURFACE_CONFIGURE);
	EVT(xdg_toplevel, "configure", ATOM_TOPLEVEL_CONFIGURE);
	EVT(xdg_toplevel, "close", ATOM_TOPLEVEL_CLOSE);
	EVT(xdg_popup, "configure", ATOM_POPUP_CONFIGURE);
	EVT(xdg_popup, "popup_done", ATOM_POPUP_DONE);
	EVT(wp_fractional_scale_v1, "preferred_scale",
		ATOM_FRACTIONAL_PREFERRED_SCALE);
	EVT(zwp_text_input_v3, "enter", ATOM_TEXT_INPUT_ENTER);
	EVT(zwp_text_input_v3, "leave", ATOM_TEXT_INPUT_LEAVE);
	EVT(zwp_text_input_v3, "preedit_string", ATOM_TEXT_INPUT_PREEDIT_STRING);
	EVT(zwp_text_input_v3, "commit_string", ATOM_TEXT_INPUT_COMMIT_STRING);
	EVT(zwp_text_input_v3, "delete_surrounding_text",
		ATOM_TEXT_INPUT_DELETE_SURROUNDING_TEXT);
	EVT(zwp_text_input_v3, "done", ATOM_TEXT_INPUT_DONE);
#undef EVT
}

struct removed {
	struct atom_wl_window wins[3];
	int closes[3];
};

static struct removed gone;

/* Closing one window frees the next one too, as an app may. */
static void close_two(void *data)
{
	int *closes = data;
	size_t i = (size_t)(closes - gone.closes);
	(*closes)++;
	atom_wl_window_close(&gone.wins[i]);
	if (i > 0)
		atom_wl_window_close(&gone.wins[i - 1]);
}

/* A monitor goes away: its layers hear of it, the others do not. */
static void test_output_removed(void)
{
	int sv[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	struct peer srv;
	peer_init(&srv, sv[1]);
	struct atom_wl_display dpy = {0};
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	dpy.registry = object(&dpy, &tam_wire_registry_interface, &dpy);

	/* Bind what the compositor lists, each at a version we know. */
	static const struct { const char *name; uint32_t version; } listed[] = {
		{ "wl_compositor", 9 }, { "wl_shm", 2 }, { "wl_output", 3 },
		{ "wl_output", 9 }, { "zwlr_layer_shell_v1", 5 }, { "unknown", 1 },
	};
	struct peer_msg m;
	for (uint32_t i = 0; i < 6; i++) {
		msg_init(&m);
		msg_u32(&m, 10 + i);
		msg_str(&m, listed[i].name);
		msg_u32(&m, listed[i].version);
		CHECK(peer_send(&srv, dpy.registry, ATOM_REGISTRY_GLOBAL, &m) == 0);
	}
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.compositor != 0 && dpy.compositor_version == 6);
	CHECK(dpy.shm != 0 && dpy.layer_shell != 0 && dpy.noutputs == 2);
	CHECK(tam_wire_object_get(dpy.wire, dpy.outputs[0].id)->version == 3);
	CHECK(tam_wire_object_get(dpy.wire, dpy.outputs[1].id)->version == 4);

	const struct atom_wl_window_events events = { .close = close_two };
	uint32_t first = dpy.outputs[0].id, second = dpy.outputs[1].id;
	for (int i = 0; i < 3; i++)
		CHECK(atom_wl_layer_open_on(&gone.wins[i], &dpy, "test",
			i == 2 ? second : first, 2, 1, 100, 30, &events,
			&gone.closes[i]) == 0);
	msg_init(&m);
	msg_u32(&m, 12);
	CHECK(peer_send(&srv, dpy.registry, ATOM_REGISTRY_GLOBAL_REMOVE, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	/* The newest is told first, and it closed the other. */
	CHECK(gone.closes[1] == 1 && gone.closes[0] == 0 && gone.closes[2] == 0);
	CHECK(gone.wins[0].dpy == NULL && gone.wins[1].dpy == NULL);
	CHECK(gone.wins[2].dpy == &dpy && dpy.layers == &gone.wins[2]);
	CHECK(dpy.noutputs == 1 && dpy.outputs[0].id == second);
	atom_wl_window_close(&gone.wins[2]);
	CHECK(dpy.layers == NULL);
	atom_wl_display_close(&dpy);
	CHECK(dpy.wire == NULL && atom_wl_display_fd(&dpy) == -1);
	peer_close(&srv);
}

/* A compositor that refuses something says why and hangs up. The reason is
 * shown even if we were writing when it left, and is not a plain close. */
static void test_compositor_error(void)
{
	int sv[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	struct peer srv;
	peer_init(&srv, sv[1]);
	struct atom_wl_display dpy = {0};
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	uint32_t surface = object(&dpy, &tam_wire_surface_interface, NULL);
	struct peer_msg m;
	msg_init(&m);
	msg_u32(&m, surface);
	msg_u32(&m, 3);
	msg_str(&m, "bad size");
	CHECK(peer_send(&srv, 1, ATOM_DISPLAY_ERROR, &m) == 0);
	peer_close(&srv);
	atom_surface_commit(dpy.wire, surface);
	CHECK(atom_wl_display_flush(&dpy) == -1);
	CHECK(atom_wl_display_dispatch(&dpy) == -1);
	CHECK(strstr(dpy.err, "error 3") != NULL && strstr(dpy.err, "bad size") != NULL);
	CHECK(!dpy.closed);
	atom_wl_display_close(&dpy);
}

struct wait_rec {
	int frames, buffers;
	double ms;
};

static void on_waited(void *ud, double ms, bool for_buffer)
{
	struct wait_rec *r = ud;
	r->ms = ms;
	if (for_buffer)
		r->buffers++;
	else
		r->frames++;
}

/* A long wait for the compositor is reported, but only the part of it that
 * the window was on a monitor. */
static void test_waited(void)
{
	int sv[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	struct peer srv;
	peer_init(&srv, sv[1]);
	struct atom_wl_display dpy = {0};
	dpy.wire = tam_wire_create(sv[0], TAM_WIRE_CLIENT, NULL);
	dpy.compositor = object(&dpy, &tam_wire_compositor_interface, &dpy);
	dpy.shm = object(&dpy, &tam_wire_shm_interface, &dpy);
	dpy.wm_base = object(&dpy, &tam_wire_xdg_wm_base_interface, &dpy);
	uint32_t output = object(&dpy, &tam_wire_output_interface, &dpy);
	const struct atom_wl_window_events events = { .waited = on_waited };
	struct wait_rec rec = {0};
	struct atom_wl_window win;
	CHECK(atom_wl_window_open_on(&win, &dpy, "t", "t", &events, &rec) == 0);
	struct peer_msg m;

	/* Each round asks for a frame, pretends 5 s went by, and answers. */
	static const struct { bool enter, leave, late; int frames; } rounds[] = {
		{ false, false, false, 0 }, /* on no monitor */
		{ true, false, true, 0 },   /* shown only just now */
		{ false, false, false, 1 },
		{ false, true, false, 0 },  /* hidden again */
	};
	for (int i = 0; i < 4; i++) {
		struct atom_buffer *b = atom_wl_window_buffer(&win, 8, 8);
		CHECK(b != NULL);
		atom_wl_window_present(&win, b, 8, 8);
		b->busy = false;
		win.frame_req_ms -= 5000.0;
		if (rounds[i].enter || rounds[i].leave) {
			msg_init(&m);
			msg_u32(&m, output);
			CHECK(peer_send(&srv, win.surface, rounds[i].enter ?
				ATOM_SURFACE_ENTER : ATOM_SURFACE_LEAVE, &m) == 0);
		}
		msg_init(&m);
		msg_u32(&m, 0);
		CHECK(peer_send(&srv, win.frame_cb, 0, &m) == 0);
		CHECK(atom_wl_display_dispatch(&dpy) == 0);
		CHECK(win.frame_cb == 0 && rec.frames == rounds[i].frames);
		if (rec.frames > 0)
			CHECK(rec.ms >= 5000.0 && rec.ms < 60000.0);
		rec.frames = 0;
		win.visible_ms -= rounds[i].late ? 60000.0 : 0.0;
	}

	/* The same for buffers, while both are held. */
	msg_init(&m);
	msg_u32(&m, output);
	CHECK(peer_send(&srv, win.surface, ATOM_SURFACE_ENTER, &m) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	win.visible_ms -= 60000.0;
	for (int i = 0; i < 2; i++) {
		struct atom_buffer *b = atom_wl_window_buffer(&win, 8, 8);
		CHECK(b != NULL);
		b->busy = true;
	}
	CHECK(atom_wl_window_buffer(&win, 8, 8) == NULL && rec.buffers == 0);
	win.starved_ms -= 5000.0;
	CHECK(atom_wl_window_buffer(&win, 8, 8) == NULL && rec.buffers == 0);
	win.bufs[0].busy = false;
	CHECK(atom_wl_window_buffer(&win, 8, 8) == &win.bufs[0]);
	CHECK(rec.buffers == 1 && rec.frames == 0 && rec.ms >= 5000.0);
	CHECK(atom_wl_window_buffer(&win, 8, 8) != NULL && rec.buffers == 1);
	atom_wl_window_close(&win);
	atom_wl_display_close(&dpy);
	peer_close(&srv);
}

int main(void)
{
	test_waited();
	test_requests();
	test_event_numbers();
	test_output_removed();
	test_compositor_error();
	test_text_input_lifecycle();
	test_managed_ime();
	test_popup_wire();
	test_inhibitor_and_cursor();
	test_panel_hover();
	test_selection_send();
	test_multi_window_routing();
	test_layer_wire();
	test_keymap_wire();
	CHECK_DONE("test_wire");
}
