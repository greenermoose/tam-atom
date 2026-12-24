/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The wire format, over a socketpair: framing, strings, fd passing,
 * malformed input, id reuse, and request opcodes checked against the
 * protocol XML files. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "check.h"
#include "atom/proto.h"
#include "atom/ui.h"
#include "atom/wl.h"
#include "atom/wire.h"

static struct atom_wire client, server;

/* Index of request (or event) name within interface iface in the XML,
 * or -1. A plain text scan: the files are well formed and ours. */
static int xml_opcode(const char *file, const char *iface, const char *kind,
	const char *name)
{
	static char buf[1 << 20];
	FILE *f = fopen(file, "r");
	if (f == NULL)
		return -2;
	size_t n = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	buf[n] = '\0';
	char want[128];
	snprintf(want, sizeof(want), "<interface name=\"%s\"", iface);
	char *p = strstr(buf, want);
	if (p == NULL)
		return -1;
	char *end = strstr(p, "</interface>");
	char tag[32];
	snprintf(tag, sizeof(tag), "<%s name=\"", kind);
	int i = 0;
	for (char *q = strstr(p, tag); q != NULL && q < end; q = strstr(q + 1, tag), i++) {
		const char *nm = q + strlen(tag);
		if (strncmp(nm, name, strlen(name)) == 0 && nm[strlen(name)] == '"')
			return i;
	}
	return -1;
}

static int pump(struct atom_wire_event *ev)
{
	(void)atom_wire_flush(&client);
	(void)atom_wire_read(&server);
	return atom_wire_next(&server, ev);
}

static void check_request(const char *file, const char *iface,
	const char *name, uint16_t got)
{
	int want = xml_opcode(file, iface, "request", name);
	if (want != (int)got)
		fprintf(stderr, "  %s.%s: XML says %d, we send %u\n", iface, name,
			want, got);
	CHECK(want == (int)got);
}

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

	struct atom_wire srv;
	atom_wire_init(&srv, sv[1]);

	struct ti_rec rec;
	memset(&rec, 0, sizeof(rec));
	struct atom_wl_window_events cbs;
	memset(&cbs, 0, sizeof(cbs));
	cbs.ime_preedit = ti_on_preedit;
	cbs.ime_commit = ti_on_commit;

	struct atom_wl_display dpy;
	memset(&dpy, 0, sizeof(dpy));
	atom_wire_init(&dpy.wire, sv[0]);
	dpy.text_input = atom_wire_new_id(&dpy.wire, ATOM_IF_TEXT_INPUT, &dpy);

	struct atom_wl_window win;
	memset(&win, 0, sizeof(win));
	win.dpy = &dpy;
	win.ev = &cbs;
	win.ud = &rec;
	win.surface = atom_wire_new_id(&dpy.wire, ATOM_IF_SURFACE, &win);
	CHECK(atom_wl_window_has_text_input(&win));

	/* Server sends enter(surface). */
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, win.surface);
	CHECK(atom_wire_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_ENTER, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.ti_focus == &win && dpy.ti_enabled &&
		dpy.ti_commit_serial == 1);

	/* Client must have sent enable, set_content_type(NONE, TERMINAL), commit. */
	CHECK(atom_wl_display_flush(&dpy) == 0);
	CHECK(atom_wire_read(&srv) > 0);
	struct atom_wire_event ev;
	CHECK(atom_wire_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 1); /* enable */
	CHECK(atom_wire_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 5); /* set_content_type */
	CHECK(atom_ev_u32(&ev) == ATOM_TEXT_INPUT_HINT_NONE);
	CHECK(atom_ev_u32(&ev) == ATOM_TEXT_INPUT_PURPOSE_TERMINAL);
	CHECK(atom_wire_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 7); /* commit */
	CHECK(atom_wire_next(&srv, &ev) == 0);

	/* Server sends preedit_string("nihao", 0, 5) + done(1). */
	atom_msg_init(&m);
	atom_msg_str(&m, "nihao");
	atom_msg_i32(&m, 0);
	atom_msg_i32(&m, 5);
	CHECK(atom_wire_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_PREEDIT_STRING, &m) == 0);
	atom_msg_init(&m);
	atom_msg_u32(&m, 1);
	CHECK(atom_wire_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_DONE, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(rec.preedit_calls == 1 && strcmp(rec.preedit, "nihao") == 0);
	CHECK(rec.cbeg == 0 && rec.cend == 5);
	CHECK(rec.commit_calls == 0);

	/* Server sends delete_surrounding_text + commit_string("你好") + done(1)
	 * with no preedit_string -> commit delivered first, then preedit cleared. */
	atom_msg_init(&m);
	atom_msg_u32(&m, 0);
	atom_msg_u32(&m, 0);
	CHECK(atom_wire_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_DELETE_SURROUNDING_TEXT, &m) == 0);
	atom_msg_init(&m);
	atom_msg_str(&m, "\xe4\xbd\xa0\xe5\xa5\xbd");
	CHECK(atom_wire_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_COMMIT_STRING, &m) == 0);
	atom_msg_init(&m);
	atom_msg_u32(&m, 1);
	CHECK(atom_wire_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_DONE, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(rec.commit_calls == 1 && strcmp(rec.commit, "\xe4\xbd\xa0\xe5\xa5\xbd") == 0);
	CHECK(rec.preedit_calls == 2 && rec.preedit[0] == '\0');
	CHECK(rec.order_n == 3 && rec.order[1] == 1 && rec.order[2] == 2);

	/* Cursor rectangle is sent once and deduplicated when unchanged. */
	atom_wl_window_set_cursor_rect(&win, 12, 34, 8, 16);
	atom_wl_window_set_cursor_rect(&win, 12, 34, 8, 16);
	CHECK(dpy.ti_commit_serial == 2);
	CHECK(atom_wl_display_flush(&dpy) == 0);
	CHECK(atom_wire_read(&srv) > 0);
	CHECK(atom_wire_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 6); /* set_cursor_rectangle */
	CHECK(atom_ev_i32(&ev) == 12 && atom_ev_i32(&ev) == 34 &&
		atom_ev_i32(&ev) == 8 && atom_ev_i32(&ev) == 16);
	CHECK(atom_wire_next(&srv, &ev) == 1 && ev.object == dpy.text_input && ev.opcode == 7); /* commit */
	CHECK(atom_wire_next(&srv, &ev) == 0);

	/* Preedit set, then leave(surface) clears preedit and stops sending requests. */
	atom_msg_init(&m);
	atom_msg_str(&m, "abc");
	atom_msg_i32(&m, 3);
	atom_msg_i32(&m, 3);
	CHECK(atom_wire_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_PREEDIT_STRING, &m) == 0);
	atom_msg_init(&m);
	atom_msg_u32(&m, 2);
	CHECK(atom_wire_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_DONE, &m) == 0);
	atom_msg_init(&m);
	atom_msg_u32(&m, win.surface);
	CHECK(atom_wire_send(&srv, dpy.text_input, ATOM_TEXT_INPUT_LEAVE, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.ti_focus == NULL && !dpy.ti_enabled);
	CHECK(rec.preedit_calls == 4 && rec.preedit[0] == '\0');
	/* Cursor rect update while unfocused does not send wire traffic. */
	atom_wl_window_set_cursor_rect(&win, 20, 40, 8, 16);
	CHECK(dpy.ti_commit_serial == 2);

	atom_wl_window_close(&win);
	atom_wl_display_close(&dpy);
	atom_wire_close(&srv);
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

	struct atom_wire srv;
	atom_wire_init(&srv, sv[1]);

	struct atom_wl_display dpy;
	memset(&dpy, 0, sizeof(dpy));
	atom_wire_init(&dpy.wire, sv[0]);
	dpy.keyboard = atom_wire_new_id(&dpy.wire, ATOM_IF_KEYBOARD, &dpy);
	dpy.seat = atom_wire_new_id(&dpy.wire, ATOM_IF_SEAT, &dpy);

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
	w1.surface = atom_wire_new_id(&dpy.wire, ATOM_IF_SURFACE, &w1);
	w1.toplevel = atom_wire_new_id(&dpy.wire, ATOM_IF_XDG_TOPLEVEL, &w1);
	w2.surface = atom_wire_new_id(&dpy.wire, ATOM_IF_SURFACE, &w2);
	w2.toplevel = atom_wire_new_id(&dpy.wire, ATOM_IF_XDG_TOPLEVEL, &w2);

	/* Keyboard enters w1, receives key 30; then switches to w2, receives key 31. */
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, 1);
	atom_msg_u32(&m, w1.surface);
	atom_msg_u32(&m, 0); /* empty keys array */
	CHECK(atom_wire_send(&srv, dpy.keyboard, ATOM_KEYBOARD_ENTER, &m) == 0);

	atom_msg_init(&m);
	atom_msg_u32(&m, 2);
	atom_msg_u32(&m, 100);
	atom_msg_u32(&m, 30);
	atom_msg_u32(&m, 1);
	CHECK(atom_wire_send(&srv, dpy.keyboard, ATOM_KEYBOARD_KEY, &m) == 0);

	atom_msg_init(&m);
	atom_msg_u32(&m, 3);
	atom_msg_u32(&m, w2.surface);
	atom_msg_u32(&m, 0);
	CHECK(atom_wire_send(&srv, dpy.keyboard, ATOM_KEYBOARD_ENTER, &m) == 0);

	atom_msg_init(&m);
	atom_msg_u32(&m, 4);
	atom_msg_u32(&m, 101);
	atom_msg_u32(&m, 31);
	atom_msg_u32(&m, 1);
	CHECK(atom_wire_send(&srv, dpy.keyboard, ATOM_KEYBOARD_KEY, &m) == 0);

	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(r1.focus_in == 1 && r1.focus_out == 1 && r1.keys == 1 && r1.last_key == 30);
	CHECK(r2.focus_in == 1 && r2.focus_out == 0 && r2.keys == 1 && r2.last_key == 31);

	/* Closing w1 leaves w2 intact and receiving toplevel.close. */
	atom_wl_window_close(&w1);
	CHECK(dpy.kbd_focus == &w2);
	atom_msg_init(&m);
	CHECK(atom_wire_send(&srv, w2.toplevel, ATOM_TOPLEVEL_CLOSE, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(r1.closes == 0 && r2.closes == 1);

	atom_msg_init(&m);
	atom_msg_u32(&m, 25);
	atom_msg_u32(&m, 300);
	CHECK(atom_wire_send(&srv, dpy.keyboard, ATOM_KEYBOARD_REPEAT_INFO, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.repeat_rate == 25 && dpy.repeat_delay == 300);

	atom_msg_init(&m);
	atom_msg_u32(&m, 0); /* the seat lost its keyboard */
	CHECK(atom_wire_send(&srv, dpy.seat, ATOM_SEAT_CAPABILITIES, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.kbd_focus == NULL && dpy.keyboard == 0 && r2.focus_out == 1);
	CHECK(dpy.repeat_rate == 0 && dpy.repeat_delay == 0);
	atom_wl_window_close(&w2);
	atom_wl_display_close(&dpy);
	atom_wire_close(&srv);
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

static void send_ime_batch(struct atom_wire *wire, uint32_t ti, unsigned serial)
{
	struct atom_msg msg;
	atom_msg_init(&msg);
	atom_msg_u32(&msg, 2);
	atom_msg_u32(&msg, 1);
	CHECK(atom_wire_send(wire, ti, ATOM_TEXT_INPUT_DELETE_SURROUNDING_TEXT, &msg) == 0);
	atom_msg_init(&msg);
	atom_msg_str(&msg, "ok");
	CHECK(atom_wire_send(wire, ti, ATOM_TEXT_INPUT_COMMIT_STRING, &msg) == 0);
	atom_msg_init(&msg);
	atom_msg_str(&msg, "é");
	atom_msg_i32(&msg, 2);
	atom_msg_i32(&msg, 2);
	CHECK(atom_wire_send(wire, ti, ATOM_TEXT_INPUT_PREEDIT_STRING, &msg) == 0);
	atom_msg_init(&msg);
	atom_msg_u32(&msg, serial);
	CHECK(atom_wire_send(wire, ti, ATOM_TEXT_INPUT_DONE, &msg) == 0);
	CHECK(atom_wire_flush(wire) == 0);
}

static void test_managed_ime(void)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		CHECK(false);
		return;
	}
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	struct atom_wire peer;
	atom_wire_init(&peer, sv[1]);
	struct atom_wl_display dpy = {0};
	atom_wire_init(&dpy.wire, sv[0]);
	uint32_t ti = dpy.text_input = atom_wire_new_id(&dpy.wire, ATOM_IF_TEXT_INPUT, &dpy);
	const struct atom_wl_window_events cb = {
		.ime_focus = managed_focus, .ime_batch = managed_batch,
	};
	struct managed_ime results = {0};
	struct atom_wl_window win = {.dpy = &dpy, .ev = &cb, .ud = &results};
	win.surface = atom_wire_new_id(&dpy.wire, ATOM_IF_SURFACE, &win);
	struct atom_msg msg;
	atom_msg_init(&msg);
	atom_msg_u32(&msg, win.surface);
	CHECK(atom_wire_send(&peer, ti, ATOM_TEXT_INPUT_ENTER, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!dpy.ti_enabled && !atom_wire_pending(&dpy.wire));
	struct atom_wl_rect r = {12, 15, 1, 17};
	atom_wl_window_text_input_state(&win, "café!", 5, 3, r, false);
	CHECK(dpy.ti_enable_serial == 1);
	CHECK(atom_wl_display_flush(&dpy) == 0 && atom_wire_read(&peer) > 0);
	struct atom_wire_event ev;
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.opcode == 1);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.opcode == 5);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.opcode == 3);
	CHECK(strcmp(atom_ev_str(&ev), "café!") == 0);
	CHECK(atom_ev_i32(&ev) == 5 && atom_ev_i32(&ev) == 3);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.opcode == 4);
	CHECK(atom_ev_u32(&ev) == 1);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.opcode == 6);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.opcode == 7);
	atom_wl_window_text_input_state(&win, "café!", 5, 3, r, false);
	CHECK(!atom_wire_pending(&dpy.wire));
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
	atom_msg_init(&msg);
	atom_msg_u32(&msg, win.surface);
	CHECK(atom_wire_send(&peer, ti, ATOM_TEXT_INPUT_LEAVE, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!dpy.ti_enabled && results.leaves == 1);
	atom_wl_window_close(&win);
	atom_wl_display_close(&dpy);
	atom_wire_close(&peer);
}

static void test_selection_send(void)
{
	int sv[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
		CHECK(false);
		return;
	}
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	struct atom_wire peer;
	atom_wire_init(&peer, sv[1]);
	struct atom_wl_display dpy = {0};
	atom_wire_init(&dpy.wire, sv[0]);
	dpy.last_serial = 42;
	dpy.data_mgr = atom_wire_new_id(&dpy.wire, ATOM_IF_DATA_DEVICE_MGR, &dpy);
	dpy.data_device = atom_wire_new_id(&dpy.wire, ATOM_IF_DATA_DEVICE, &dpy);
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
		struct atom_msg msg;
		atom_msg_init(&msg);
		atom_msg_str(&msg, "text/plain");
		atom_msg_fd(&msg, p[1]);
		uint32_t source = i == 0 ? first_source : dpy.clip_source;
		CHECK(atom_wire_send(&peer, source, ATOM_DATA_SOURCE_SEND, &msg) == 0);
		close(p[1]);
		CHECK(atom_wire_flush(&peer) == 0);
		CHECK(atom_wl_display_dispatch(&dpy) == 0);
		if (i != 2) {
			char buf[16] = {0};
			ssize_t n = read(p[0], buf, sizeof(buf));
			CHECK(i == 0 ? n == 0 : n == 7 && strcmp(buf, "Zürich") == 0);
			close(p[0]);
		}
	}
	atom_wl_display_close(&dpy);
	atom_wire_close(&peer);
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
	struct atom_wire peer;
	atom_wire_init(&dpy.wire, fd[0]);
	atom_wire_init(&peer, fd[1]);
	struct popup_wire_probe probe = {0};
	const struct atom_wl_window_events events = { .pointer_button = wire_popup_open };
	probe.parent = (struct atom_wl_window){
		.dpy = &dpy, .ev = &events, .ud = &probe, .configured = true,
		.buffer_scale = 1,
	};
	dpy.wm_base = atom_wire_new_id(&dpy.wire, ATOM_IF_WM_BASE, &dpy);
	dpy.seat = atom_wire_new_id(&dpy.wire, ATOM_IF_SEAT, &dpy);
	dpy.compositor = atom_wire_new_id(&dpy.wire, ATOM_IF_COMPOSITOR, &dpy);
	dpy.pointer = atom_wire_new_id(&dpy.wire, ATOM_IF_POINTER, &dpy);
	probe.parent.xdg_surface = atom_wire_new_id(&dpy.wire, ATOM_IF_XDG_SURFACE, &probe.parent);
	probe.parent.toplevel = atom_wire_new_id(&dpy.wire, ATOM_IF_XDG_TOPLEVEL, &probe.parent);
	dpy.ptr_focus = &probe.parent;

	struct atom_msg msg;
	atom_msg_init(&msg);
	atom_msg_u32(&msg, 41);
	atom_msg_u32(&msg, 12);
	atom_msg_u32(&msg, 272);
	atom_msg_u32(&msg, 1);
	CHECK(atom_wire_send(&peer, dpy.pointer, ATOM_POINTER_BUTTON, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.input_serial == 0 && dpy.last_serial == 41);
	CHECK(atom_wl_display_flush(&dpy) == 0 && atom_wire_read(&peer) > 0);
	struct atom_wire_event ev;
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == dpy.wm_base && ev.opcode == 1);
	uint32_t pos = atom_ev_u32(&ev);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == pos && ev.opcode == 1);
	CHECK(atom_ev_i32(&ev) == 112 && atom_ev_i32(&ev) == 90);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == pos && ev.opcode == 2);
	CHECK(atom_ev_i32(&ev) == 14 && atom_ev_i32(&ev) == 26 &&
		atom_ev_i32(&ev) == 81 && atom_ev_i32(&ev) == 30);
	for (uint16_t op = 3; op <= 5; op++)
		CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == pos && ev.opcode == op);
	uint32_t surface = probe.popup.surface, xs = probe.popup.xdg_surface;
	uint32_t popup = probe.popup.popup;
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == dpy.compositor && ev.opcode == 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == dpy.wm_base && ev.opcode == 2);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == xs && ev.opcode == 2);
	CHECK(atom_ev_u32(&ev) == popup && atom_ev_u32(&ev) == probe.parent.xdg_surface &&
		atom_ev_u32(&ev) == pos);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == pos && ev.opcode == 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == popup && ev.opcode == 1);
	CHECK(atom_ev_u32(&ev) == dpy.seat && atom_ev_u32(&ev) == 41);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == surface && ev.opcode == 6);
	CHECK(atom_wire_next(&peer, &ev) == 0);

	atom_msg_init(&msg);
	atom_msg_i32(&msg, 14);
	atom_msg_i32(&msg, 56);
	atom_msg_i32(&msg, 112);
	atom_msg_i32(&msg, 90);
	CHECK(atom_wire_send(&peer, popup, ATOM_POPUP_CONFIGURE, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(probe.configured == 0);
	atom_msg_init(&msg);
	atom_msg_u32(&msg, 57);
	CHECK(atom_wire_send(&peer, xs, ATOM_XDG_SURFACE_CONFIGURE, &msg) == 0);
	atom_msg_init(&msg);
	CHECK(atom_wire_send(&peer, popup, ATOM_POPUP_DONE, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(probe.configured == 1 && probe.dismissed == 1 && probe.popup.dpy == NULL);
	CHECK(atom_wl_display_flush(&dpy) == 0 && atom_wire_read(&peer) > 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == xs && ev.opcode == 4);
	CHECK(atom_ev_u32(&ev) == 57);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == popup && ev.opcode == 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == xs && ev.opcode == 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == surface && ev.opcode == 0);
	atom_wire_close(&peer);
	atom_wire_close(&dpy.wire);
}

static void capture_changed(void *data)
{
	int *changes = data;
	(*changes)++;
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
	struct atom_wire peer;
	atom_wire_init(&dpy.wire, fd[0]);
	atom_wire_init(&peer, fd[1]);
	int changes = 0;
	const struct atom_wl_window_events callbacks = {
		.shortcuts_inhibit_changed = capture_changed,
	};
	struct atom_wl_window win = { .dpy = &dpy, .ev = &callbacks, .ud = &changes };
	win.surface = atom_wire_new_id(&dpy.wire, ATOM_IF_SURFACE, &win);
	win.toplevel = atom_wire_new_id(&dpy.wire, ATOM_IF_XDG_TOPLEVEL, &win);
	dpy.seat = atom_wire_new_id(&dpy.wire, ATOM_IF_SEAT, &dpy);
	dpy.keyboard = atom_wire_new_id(&dpy.wire, ATOM_IF_KEYBOARD, &dpy);
	CHECK(!atom_wl_window_inhibit_shortcuts(&win, true));
	dpy.shortcuts_inhibit_mgr = atom_wire_new_id(&dpy.wire, ATOM_IF_SHORTCUTS_INHIBIT_MGR, &dpy);
	CHECK(atom_wl_window_shortcuts_inhibit_available(&win));
	CHECK(atom_wl_window_inhibit_shortcuts(&win, true));
	CHECK(atom_wl_window_inhibit_shortcuts(&win, true));
	uint32_t id = win.shortcuts_inhibitor;
	struct atom_wire_event ev;
	CHECK(atom_wl_display_flush(&dpy) == 0 && atom_wire_read(&peer) > 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == dpy.shortcuts_inhibit_mgr && ev.opcode == 1);
	CHECK(atom_ev_u32(&ev) == id && atom_ev_u32(&ev) == win.surface && atom_ev_u32(&ev) == dpy.seat);
	CHECK(atom_wire_next(&peer, &ev) == 0);

	struct atom_msg msg;
	atom_msg_init(&msg);
	CHECK(atom_wire_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_ACTIVE, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 0);
	atom_msg_u32(&msg, 55);
	atom_msg_u32(&msg, win.surface);
	atom_msg_u32(&msg, 0); /* empty array of held keys */
	CHECK(atom_wire_send(&peer, dpy.keyboard, ATOM_KEYBOARD_ENTER, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(atom_wl_window_shortcuts_inhibit_active(&win) && changes == 1);

	atom_msg_init(&msg);
	CHECK(atom_wire_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_INACTIVE, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 2);
	CHECK(atom_wire_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_ACTIVE, &msg) == 0);
	atom_msg_u32(&msg, 56);
	atom_msg_u32(&msg, win.surface);
	CHECK(atom_wire_send(&peer, dpy.keyboard, ATOM_KEYBOARD_LEAVE, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 4);

	atom_msg_init(&msg);
	atom_msg_u32(&msg, 57);
	atom_msg_u32(&msg, win.surface);
	atom_msg_u32(&msg, 0);
	CHECK(atom_wire_send(&peer, dpy.keyboard, ATOM_KEYBOARD_ENTER, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 4);
	atom_msg_init(&msg);
	CHECK(atom_wire_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_ACTIVE, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(atom_wl_window_shortcuts_inhibit_active(&win) && changes == 5);

	CHECK(atom_wl_window_inhibit_shortcuts(&win, false));
	CHECK(!atom_wl_window_shortcuts_inhibit_active(&win) && changes == 6);
	atom_msg_init(&msg);
	CHECK(atom_wire_send(&peer, id, ATOM_SHORTCUTS_INHIBITOR_ACTIVE, &msg) == 0);
	CHECK(atom_wire_flush(&peer) == 0 && atom_wl_display_dispatch(&dpy) == 0);
	CHECK(changes == 6);
	CHECK(atom_wl_display_flush(&dpy) == 0 && atom_wire_read(&peer) > 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == id && ev.opcode == 0);
	CHECK(atom_wire_next(&peer, &ev) == 0);

	dpy.ptr_focus = &win;
	dpy.pointer_enter_serial = 66;
	dpy.last_serial = 70;
	dpy.cursor_shape_dev = atom_wire_new_id(&dpy.wire, ATOM_IF_CURSOR_SHAPE_DEV, &dpy);
	atom_wl_window_set_cursor(&win, ATOM_CURSOR_SHAPE_COL_RESIZE);
	CHECK(atom_wl_display_flush(&dpy) == 0 && atom_wire_read(&peer) > 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == dpy.cursor_shape_dev && ev.opcode == 1);
	CHECK(atom_ev_u32(&ev) == 66 && atom_ev_u32(&ev) == ATOM_CURSOR_SHAPE_COL_RESIZE);

	CHECK(atom_wl_window_inhibit_shortcuts(&win, true));
	id = win.shortcuts_inhibitor;
	uint32_t top = win.toplevel, surface = win.surface;
	atom_wl_window_close(&win);
	CHECK(atom_wl_display_flush(&dpy) == 0 && atom_wire_read(&peer) > 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == dpy.shortcuts_inhibit_mgr && ev.opcode == 1);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == id && ev.opcode == 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == top && ev.opcode == 0);
	CHECK(atom_wire_next(&peer, &ev) == 1 && ev.object == surface && ev.opcode == 0);

	atom_wire_close(&dpy.wire);
	atom_wire_close(&peer);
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
	struct atom_wire srv;
	atom_wire_init(&srv, sv[1]);

	struct atom_wl_display dpy;
	memset(&dpy, 0, sizeof(dpy));
	atom_wire_init(&dpy.wire, sv[0]);
	dpy.compositor = atom_wire_new_id(&dpy.wire, ATOM_IF_COMPOSITOR, &dpy);
	dpy.shm = atom_wire_new_id(&dpy.wire, ATOM_IF_SHM, &dpy);
	dpy.layer_shell = atom_wire_new_id(&dpy.wire, ATOM_IF_LAYER_SHELL, &dpy);
	dpy.noutputs = 1;
	dpy.outputs[0].global = 7;
	dpy.outputs[0].id = atom_wire_new_id(&dpy.wire, ATOM_IF_OUTPUT, &dpy);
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
	CHECK(atom_wire_flush(&dpy.wire) == 0);
	CHECK(atom_wire_read(&srv) > 0);
	struct atom_wire_event ev;
	CHECK(atom_wire_next(&srv, &ev) == 1);
	CHECK(ev.object == dpy.compositor && ev.opcode == 0); /* create_surface */
	CHECK(atom_wire_next(&srv, &ev) == 1);
	CHECK(ev.object == dpy.layer_shell && ev.opcode == 0);
	uint32_t new_id = atom_ev_u32(&ev);
	CHECK(new_id == win.layer_surface);
	CHECK(atom_ev_u32(&ev) == win.surface); /* wl_surface */
	CHECK(atom_ev_u32(&ev) == dpy.outputs[0].id);
	CHECK(atom_ev_u32(&ev) == ATOM_LAYER_TOP);
	const char *ns = atom_ev_str(&ev);
	CHECK(ns != NULL && strcmp(ns, "org.tamlinux.test") == 0);
	CHECK(!ev.bad);
	CHECK(atom_wire_next(&srv, &ev) == 1); /* set_anchor */
	CHECK(ev.object == win.layer_surface && ev.opcode == 1);
	CHECK(atom_ev_u32(&ev) == ATOM_ANCHOR_TOP);
	CHECK(atom_wire_next(&srv, &ev) == 1); /* set_size */
	CHECK(ev.object == win.layer_surface && ev.opcode == 0);
	CHECK(atom_ev_u32(&ev) == 200 && atom_ev_u32(&ev) == 32);

	/* Settings made after opening go out before the one first commit. */
	atom_wl_layer_set_exclusive_zone(&win, -1);
	atom_wl_layer_commit(&win);
	atom_wl_layer_commit(&win);
	CHECK(atom_wire_flush(&dpy.wire) == 0);
	CHECK(atom_wire_read(&srv) > 0);
	int32_t zone = 0;
	int commits = 0;
	while (atom_wire_next(&srv, &ev) == 1) {
		if (ev.object == win.layer_surface && ev.opcode == 2) {
			CHECK(commits == 0);
			zone = atom_ev_i32(&ev);
		} else if (ev.object == win.surface && ev.opcode == 6) {
			commits++;
		}
	}
	CHECK(zone == -1 && commits == 1);

	/* A configure is acked and forwarded to the widget root. */
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, 55);
	atom_msg_u32(&m, 200);
	atom_msg_u32(&m, 32);
	CHECK(atom_wire_send(&srv, win.layer_surface,
		ATOM_LAYER_SURFACE_CONFIGURE, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(rec.configures == 1 && rec.width == 200 && rec.height == 32);
	CHECK(win.configured);
	CHECK(atom_wire_flush(&dpy.wire) == 0);
	CHECK(atom_wire_read(&srv) > 0);
	bool acked = false;
	while (atom_wire_next(&srv, &ev) == 1) {
		if (ev.object == win.layer_surface && ev.opcode == 6) {
			acked = atom_ev_u32(&ev) == 55 && !ev.bad;
		}
	}
	CHECK(acked);

	/* Output metadata fills the advertised list. */
	atom_msg_init(&m);
	atom_msg_i32(&m, 0); /* x */
	atom_msg_i32(&m, 0); /* y */
	atom_msg_i32(&m, 600); /* physical width */
	atom_msg_i32(&m, 340); /* physical height */
	atom_msg_u32(&m, 0); /* subpixel */
	atom_msg_str(&m, "Tam"); /* make */
	atom_msg_str(&m, "Headless"); /* model */
	atom_msg_i32(&m, 0); /* transform */
	CHECK(atom_wire_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_GEOMETRY,
		&m) == 0);
	atom_msg_init(&m);
	atom_msg_u32(&m, 1); /* current */
	atom_msg_i32(&m, 1280);
	atom_msg_i32(&m, 720);
	atom_msg_i32(&m, 16667);
	CHECK(atom_wire_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_MODE, &m) == 0);
	atom_msg_init(&m);
	atom_msg_i32(&m, 2);
	CHECK(atom_wire_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_SCALE, &m) == 0);
	atom_msg_init(&m);
	atom_msg_str(&m, "DP-42");
	CHECK(atom_wire_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_NAME, &m) == 0);
	atom_msg_init(&m);
	atom_msg_str(&m, "Tamlinux headless output");
	CHECK(atom_wire_send(&srv, dpy.outputs[0].id, ATOM_OUTPUT_DESCRIPTION,
		&m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(dpy.outputs[0].width == 1280 && dpy.outputs[0].height == 720);
	CHECK(dpy.outputs[0].scale == 2);
	CHECK(strcmp(dpy.outputs[0].name, "DP-42") == 0);

	atom_msg_init(&m);
	CHECK(atom_wire_send(&srv, win.layer_surface,
		ATOM_LAYER_SURFACE_CLOSED, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
	CHECK(atom_wl_display_dispatch(&dpy) == 0);
	CHECK(rec.closes == 1);

	atom_wl_window_close(&win);
	CHECK(win.layer_surface == 0 && win.surface == 0);
	atom_wire_close(&dpy.wire);
	atom_wire_close(&srv);
}

/* Send a keymap event whose file holds len bytes of text, and dispatch. */
static void send_keymap(struct atom_wire *srv, struct atom_wl_display *dpy,
	uint32_t format, const char *text, size_t len, uint32_t size)
{
	FILE *f = tmpfile();
	CHECK(f != NULL);
	if (f == NULL)
		return;
	CHECK(fwrite(text, 1, len, f) == len && fflush(f) == 0);
	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, format);
	atom_msg_fd(&m, fileno(f));
	atom_msg_u32(&m, size);
	CHECK(atom_wire_send(srv, dpy->keyboard, ATOM_KEYBOARD_KEYMAP, &m) == 0);
	CHECK(atom_wire_flush(srv) == 0);
	CHECK(atom_wl_display_dispatch(dpy) == 0);
	fclose(f);
}

static void test_keymap_wire(void)
{
	int sv[2];
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	fcntl(sv[0], F_SETFL, O_NONBLOCK);
	struct atom_wire srv;
	atom_wire_init(&srv, sv[1]);
	struct atom_wl_display dpy;
	memset(&dpy, 0, sizeof(dpy));
	atom_wire_init(&dpy.wire, sv[0]);
	dpy.keyboard = atom_wire_new_id(&dpy.wire, ATOM_IF_KEYBOARD, &dpy);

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

	struct atom_msg m;
	atom_msg_init(&m);
	atom_msg_u32(&m, 1); /* serial */
	atom_msg_u32(&m, 0);
	atom_msg_u32(&m, 0);
	atom_msg_u32(&m, 0);
	atom_msg_u32(&m, 1); /* group */
	CHECK(atom_wire_send(&srv, dpy.keyboard, ATOM_KEYBOARD_MODIFIERS, &m) == 0);
	CHECK(atom_wire_flush(&srv) == 0);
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
	atom_wire_close(&srv);
}

int main(void)
{
	int sv[2];
	struct atom_wire_event ev;
	const char *wl = "protocols/wayland.xml", *xdg = "protocols/xdg-shell.xml";
	const char *vp = "protocols/viewporter.xml";
	const char *fs = "protocols/fractional-scale-v1.xml";
	const char *cs = "protocols/cursor-shape-v1.xml";
	const char *si = "protocols/keyboard-shortcuts-inhibit-unstable-v1.xml";
	const char *ps = "protocols/primary-selection-unstable-v1.xml";
	const char *ti = "protocols/text-input-unstable-v3.xml";
	const char *layer = "protocols/wlr-layer-shell-unstable-v1.xml";

	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	atom_wire_init(&client, sv[0]);
	atom_wire_init(&server, sv[1]);

	/* A bind: u32, string, u32, new id. */
	uint32_t id = atom_registry_bind(&client, 2, 7, "wl_seat", 5, ATOM_IF_SEAT,
		NULL);
	CHECK(id == 2);
	CHECK(pump(&ev) == 1);
	CHECK(ev.object == 2 && ev.opcode == 0);
	CHECK(atom_ev_u32(&ev) == 7);
	const char *s = atom_ev_str(&ev);
	CHECK(s != NULL && strcmp(s, "wl_seat") == 0);
	CHECK(atom_ev_u32(&ev) == 5);
	CHECK(atom_ev_u32(&ev) == id);
	CHECK(!ev.bad);
	(void)atom_ev_u32(&ev);
	CHECK(ev.bad); /* read past the end */

	/* A descriptor travels with its message. */
	int p[2];
	CHECK(pipe(p) == 0);
	CHECK(atom_shm_create_pool(&client, 9, p[1], 4096) != 0);
	close(p[1]);
	CHECK(pump(&ev) == 1);
	CHECK(ev.object == 9 && ev.opcode == 0);
	(void)atom_ev_u32(&ev);
	int fd = atom_ev_fd(&ev);
	CHECK(fd >= 0);
	CHECK(atom_ev_i32(&ev) == 4096);
	CHECK(write(fd, "x", 1) == 1);
	char c = 0;
	CHECK(read(p[0], &c, 1) == 1 && c == 'x');
	close(fd);
	close(p[0]);
	CHECK(atom_ev_fd(&ev) == -1 && ev.bad); /* no second fd */

	/* Malformed messages are caught. */
	uint32_t bad_len[4] = { 3, (16u << 16) | 0, 99, 0 }; /* string longer than message */
	CHECK(write(sv[0], bad_len, sizeof(bad_len)) == sizeof(bad_len));
	CHECK(atom_wire_read(&server) > 0);
	CHECK(atom_wire_next(&server, &ev) == 1);
	CHECK(atom_ev_str(&ev) == NULL && ev.bad);
	uint32_t no_nul[4] = { 3, (16u << 16) | 0, 4, 0x61616161 }; /* "aaaa" */
	CHECK(write(sv[0], no_nul, sizeof(no_nul)) == sizeof(no_nul));
	CHECK(atom_wire_read(&server) > 0);
	CHECK(atom_wire_next(&server, &ev) == 1);
	CHECK(atom_ev_str(&ev) == NULL && ev.bad);
	uint32_t tiny[2] = { 3, (4u << 16) | 0 }; /* size below the header */
	CHECK(write(sv[0], tiny, sizeof(tiny)) == sizeof(tiny));
	CHECK(atom_wire_read(&server) > 0);
	CHECK(atom_wire_next(&server, &ev) == -1);

	/* Ids are reused after delete_id, lowest first. */
	struct atom_wire w;
	atom_wire_init(&w, -1);
	CHECK(atom_wire_new_id(&w, ATOM_IF_CALLBACK, NULL) == 2);
	CHECK(atom_wire_new_id(&w, ATOM_IF_CALLBACK, NULL) == 3);
	atom_wire_zombie(&w, 2);
	CHECK(atom_wire_new_id(&w, ATOM_IF_CALLBACK, NULL) == 4);
	atom_wire_free_id(&w, 2);
	CHECK(atom_wire_new_id(&w, ATOM_IF_CALLBACK, NULL) == 2);

	/* Every request we send uses the opcode the XML gives it. */
	atom_wire_close(&server);
	atom_wire_close(&client);
	CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
	atom_wire_init(&client, sv[0]);
	atom_wire_init(&server, sv[1]);
#define REQ(file, iface, name, call)                                         \
	do {                                                                 \
		call;                                                        \
		if (pump(&ev) == 1)                                          \
			check_request(file, iface, name, ev.opcode);         \
		else                                                         \
			CHECK(!"no message");                                \
	} while (0)
	CHECK(pipe(p) == 0);
	REQ(wl, "wl_display", "sync", atom_wl_display_sync(&client, NULL));
	REQ(wl, "wl_display", "get_registry", atom_wl_display_get_registry(&client, NULL));
	REQ(wl, "wl_registry", "bind", atom_registry_bind(&client, 2, 1, "x", 1, ATOM_IF_SHM, NULL));
	REQ(wl, "wl_compositor", "create_surface", atom_compositor_create_surface(&client, 3, NULL));
	REQ(wl, "wl_surface", "attach", atom_surface_attach(&client, 4, 5));
	REQ(wl, "wl_surface", "damage_buffer", atom_surface_damage_buffer(&client, 4, 0, 0, 1, 1));
	REQ(wl, "wl_surface", "set_buffer_scale", atom_surface_set_buffer_scale(&client, 4, 2));
	REQ(wl, "wl_surface", "frame", atom_surface_frame(&client, 4, NULL));
	REQ(wl, "wl_surface", "commit", atom_surface_commit(&client, 4));
	REQ(wl, "wl_surface", "destroy", atom_surface_destroy(&client, 4));
	REQ(wl, "wl_shm", "create_pool", atom_shm_create_pool(&client, 3, p[0], 64));
	REQ(wl, "wl_shm_pool", "create_buffer", atom_shm_pool_create_buffer(&client, 6, 0, 1, 1, 4, 1, NULL));
	REQ(wl, "wl_shm_pool", "destroy", atom_shm_pool_destroy(&client, 6));
	REQ(wl, "wl_buffer", "destroy", atom_buffer_destroy(&client, 7));
	REQ(wl, "wl_seat", "get_pointer", atom_seat_get_pointer(&client, 3, NULL));
	REQ(wl, "wl_pointer", "release", atom_pointer_release(&client, 8));
	REQ(wl, "wl_seat", "get_keyboard", atom_seat_get_keyboard(&client, 3, NULL));
	REQ(wl, "wl_keyboard", "release", atom_keyboard_release(&client, 8));
	REQ(si, "zwp_keyboard_shortcuts_inhibit_manager_v1", "inhibit_shortcuts", atom_shortcuts_inhibit_create(&client, 28, 4, 3, NULL));
	REQ(si, "zwp_keyboard_shortcuts_inhibitor_v1", "destroy", atom_shortcuts_inhibit_destroy(&client, 29));
	REQ(si, "zwp_keyboard_shortcuts_inhibit_manager_v1", "destroy", atom_shortcuts_inhibit_mgr_destroy(&client, 28));
	REQ(cs, "wp_cursor_shape_manager_v1", "get_pointer", atom_cursor_shape_get_pointer(&client, 14, 8, NULL));
	REQ(cs, "wp_cursor_shape_device_v1", "set_shape", atom_cursor_shape_set(&client, 15, 1, ATOM_CURSOR_SHAPE_TEXT));
	REQ(cs, "wp_cursor_shape_device_v1", "destroy", atom_cursor_shape_destroy(&client, 15));
	REQ(wl, "wl_data_device_manager", "create_data_source", atom_data_mgr_create_source(&client, 16, NULL));
	REQ(wl, "wl_data_device_manager", "get_data_device", atom_data_mgr_get_device(&client, 16, 3, NULL));
	REQ(wl, "wl_data_device", "set_selection", atom_data_device_set_selection(&client, 17, 18, 1));
	REQ(wl, "wl_data_source", "offer", atom_data_source_offer(&client, 18, "text/plain"));
	REQ(wl, "wl_data_source", "destroy", atom_data_source_destroy(&client, 18));
	REQ(wl, "wl_data_offer", "receive", atom_data_offer_receive(&client, 19, "text/plain", p[0]));
	REQ(wl, "wl_data_offer", "destroy", atom_data_offer_destroy(&client, 19));
	REQ(ps, "zwp_primary_selection_device_manager_v1", "create_source", atom_primary_mgr_create_source(&client, 20, NULL));
	REQ(ps, "zwp_primary_selection_device_manager_v1", "get_device", atom_primary_mgr_get_device(&client, 20, 3, NULL));
	REQ(ps, "zwp_primary_selection_device_v1", "set_selection", atom_primary_device_set_selection(&client, 21, 22, 1));
	REQ(ps, "zwp_primary_selection_source_v1", "offer", atom_primary_source_offer(&client, 22, "text/plain"));
	REQ(ps, "zwp_primary_selection_source_v1", "destroy", atom_primary_source_destroy(&client, 22));
	REQ(ps, "zwp_primary_selection_offer_v1", "receive", atom_primary_offer_receive(&client, 23, "text/plain", p[0]));
	REQ(ps, "zwp_primary_selection_offer_v1", "destroy", atom_primary_offer_destroy(&client, 23));
	REQ(xdg, "xdg_wm_base", "pong", atom_wm_base_pong(&client, 3, 1));
	REQ(xdg, "xdg_wm_base", "get_xdg_surface", atom_wm_base_get_xdg_surface(&client, 3, 4, NULL));
	REQ(xdg, "xdg_surface", "get_toplevel", atom_xdg_surface_get_toplevel(&client, 9, NULL));
	REQ(xdg, "xdg_surface", "ack_configure", atom_xdg_surface_ack_configure(&client, 9, 1));
	REQ(xdg, "xdg_surface", "destroy", atom_xdg_surface_destroy(&client, 9));
	REQ(xdg, "xdg_toplevel", "set_title", atom_toplevel_set_title(&client, 10, "t"));
	REQ(xdg, "xdg_toplevel", "set_app_id", atom_toplevel_set_app_id(&client, 10, "a"));
	REQ(xdg, "xdg_toplevel", "destroy", atom_toplevel_destroy(&client, 10));
	REQ(vp, "wp_viewporter", "get_viewport", atom_viewporter_get_viewport(&client, 11, 4, NULL));
	REQ(vp, "wp_viewport", "set_destination", atom_viewport_set_destination(&client, 12, 640, 480));
	REQ(vp, "wp_viewport", "destroy", atom_viewport_destroy(&client, 12));
	REQ(fs, "wp_fractional_scale_manager_v1", "get_fractional_scale", atom_fractional_get(&client, 13, 4, NULL));
	REQ(fs, "wp_fractional_scale_v1", "destroy", atom_fractional_destroy(&client, 13));
	REQ(ti, "zwp_text_input_manager_v3", "get_text_input", atom_text_input_mgr_get(&client, 24, 3, NULL));
	REQ(ti, "zwp_text_input_v3", "enable", atom_text_input_enable(&client, 25));
	REQ(ti, "zwp_text_input_v3", "disable", atom_text_input_disable(&client, 25));
	REQ(ti, "zwp_text_input_v3", "set_content_type", atom_text_input_set_content_type(&client, 25, ATOM_TEXT_INPUT_HINT_NONE, ATOM_TEXT_INPUT_PURPOSE_TERMINAL));
	REQ(ti, "zwp_text_input_v3", "set_cursor_rectangle", atom_text_input_set_cursor_rectangle(&client, 25, 10, 20, 8, 16));
	REQ(ti, "zwp_text_input_v3", "commit", atom_text_input_commit(&client, 25));
	REQ(ti, "zwp_text_input_v3", "destroy", atom_text_input_destroy(&client, 25));
	REQ(layer, "zwlr_layer_shell_v1", "get_layer_surface", atom_layer_shell_get_layer_surface(&client, 30, 4, 0, 2, "test", NULL));
	REQ(layer, "zwlr_layer_shell_v1", "destroy", atom_layer_shell_destroy(&client, 30));
	REQ(layer, "zwlr_layer_surface_v1", "set_size", atom_layer_surface_set_size(&client, 31, 100, 30));
	REQ(layer, "zwlr_layer_surface_v1", "set_anchor", atom_layer_surface_set_anchor(&client, 31, ATOM_ANCHOR_TOP));
	REQ(layer, "zwlr_layer_surface_v1", "set_exclusive_zone", atom_layer_surface_set_exclusive_zone(&client, 31, 32));
	REQ(layer, "zwlr_layer_surface_v1", "set_margin", atom_layer_surface_set_margin(&client, 31, 1, 2, 3, 4));
	REQ(layer, "zwlr_layer_surface_v1", "set_keyboard_interactivity", atom_layer_surface_set_keyboard_interactivity(&client, 31, 0));
	REQ(layer, "zwlr_layer_surface_v1", "ack_configure", atom_layer_surface_ack_configure(&client, 31, 7));
	REQ(layer, "zwlr_layer_surface_v1", "destroy", atom_layer_surface_destroy(&client, 31));
	for (size_t i = 0; i < server.in_nfds; i++)
		close(server.in_fds[i]);
	server.in_nfds = 0;
	close(p[0]);
	close(p[1]);

	/* And the event opcodes we decode. */
#define EVT(file, iface, name, value) \
	CHECK(xml_opcode(file, iface, "event", name) == (value))
	EVT(wl, "wl_display", "error", ATOM_DISPLAY_ERROR);
	EVT(wl, "wl_display", "delete_id", ATOM_DISPLAY_DELETE_ID);
	EVT(wl, "wl_registry", "global", ATOM_REGISTRY_GLOBAL);
	EVT(wl, "wl_callback", "done", ATOM_CALLBACK_DONE);
	EVT(wl, "wl_surface", "preferred_buffer_scale", ATOM_SURFACE_PREFERRED_BUFFER_SCALE);
	EVT(wl, "wl_output", "geometry", ATOM_OUTPUT_GEOMETRY);
	EVT(wl, "wl_output", "mode", ATOM_OUTPUT_MODE);
	EVT(wl, "wl_output", "done", ATOM_OUTPUT_DONE);
	EVT(wl, "wl_output", "scale", ATOM_OUTPUT_SCALE);
	EVT(wl, "wl_output", "name", ATOM_OUTPUT_NAME);
	EVT(wl, "wl_output", "description", ATOM_OUTPUT_DESCRIPTION);
	EVT(layer, "zwlr_layer_surface_v1", "configure", ATOM_LAYER_SURFACE_CONFIGURE);
	EVT(layer, "zwlr_layer_surface_v1", "closed", ATOM_LAYER_SURFACE_CLOSED);
	EVT(wl, "wl_buffer", "release", ATOM_BUFFER_RELEASE);
	EVT(wl, "wl_seat", "capabilities", ATOM_SEAT_CAPABILITIES);
	EVT(wl, "wl_keyboard", "keymap", ATOM_KEYBOARD_KEYMAP);
	EVT(wl, "wl_keyboard", "enter", ATOM_KEYBOARD_ENTER);
	EVT(wl, "wl_keyboard", "leave", ATOM_KEYBOARD_LEAVE);
	EVT(wl, "wl_keyboard", "key", ATOM_KEYBOARD_KEY);
	EVT(wl, "wl_keyboard", "modifiers", ATOM_KEYBOARD_MODIFIERS);
	EVT(wl, "wl_keyboard", "repeat_info", ATOM_KEYBOARD_REPEAT_INFO);
	EVT(wl, "wl_pointer", "enter", ATOM_POINTER_ENTER);
	EVT(wl, "wl_pointer", "leave", ATOM_POINTER_LEAVE);
	EVT(wl, "wl_pointer", "motion", ATOM_POINTER_MOTION);
	EVT(wl, "wl_pointer", "button", ATOM_POINTER_BUTTON);
	EVT(wl, "wl_pointer", "axis", ATOM_POINTER_AXIS);
	EVT(wl, "wl_pointer", "frame", ATOM_POINTER_FRAME);
	EVT(wl, "wl_pointer", "axis_discrete", ATOM_POINTER_AXIS_DISCRETE);
	EVT(wl, "wl_pointer", "axis_value120", ATOM_POINTER_AXIS_VALUE120);
	EVT(wl, "wl_data_offer", "offer", ATOM_DATA_OFFER_OFFER);
	EVT(wl, "wl_data_source", "send", ATOM_DATA_SOURCE_SEND);
	EVT(wl, "wl_data_source", "cancelled", ATOM_DATA_SOURCE_CANCELLED);
	EVT(wl, "wl_data_device", "data_offer", ATOM_DATA_DEVICE_DATA_OFFER);
	EVT(wl, "wl_data_device", "selection", ATOM_DATA_DEVICE_SELECTION);
	EVT(ps, "zwp_primary_selection_offer_v1", "offer", ATOM_PRIMARY_OFFER_OFFER);
	EVT(ps, "zwp_primary_selection_source_v1", "send", ATOM_PRIMARY_SOURCE_SEND);
	EVT(ps, "zwp_primary_selection_source_v1", "cancelled", ATOM_PRIMARY_SOURCE_CANCELLED);
	EVT(ps, "zwp_primary_selection_device_v1", "data_offer", ATOM_PRIMARY_DEVICE_DATA_OFFER);
	EVT(ps, "zwp_primary_selection_device_v1", "selection", ATOM_PRIMARY_DEVICE_SELECTION);
	EVT(xdg, "xdg_wm_base", "ping", ATOM_WM_BASE_PING);
	EVT(xdg, "xdg_surface", "configure", ATOM_XDG_SURFACE_CONFIGURE);
	EVT(xdg, "xdg_toplevel", "configure", ATOM_TOPLEVEL_CONFIGURE);
	EVT(xdg, "xdg_toplevel", "close", ATOM_TOPLEVEL_CLOSE);
	EVT(xdg, "xdg_popup", "configure", ATOM_POPUP_CONFIGURE);
	EVT(xdg, "xdg_popup", "popup_done", ATOM_POPUP_DONE);
	EVT(fs, "wp_fractional_scale_v1", "preferred_scale", ATOM_FRACTIONAL_PREFERRED_SCALE);
	EVT(ti, "zwp_text_input_v3", "enter", ATOM_TEXT_INPUT_ENTER);
	EVT(ti, "zwp_text_input_v3", "leave", ATOM_TEXT_INPUT_LEAVE);
	EVT(ti, "zwp_text_input_v3", "preedit_string", ATOM_TEXT_INPUT_PREEDIT_STRING);
	EVT(ti, "zwp_text_input_v3", "commit_string", ATOM_TEXT_INPUT_COMMIT_STRING);
	EVT(ti, "zwp_text_input_v3", "delete_surrounding_text", ATOM_TEXT_INPUT_DELETE_SURROUNDING_TEXT);
	EVT(ti, "zwp_text_input_v3", "done", ATOM_TEXT_INPUT_DONE);

	atom_wire_close(&client);
	atom_wire_close(&server);

	test_text_input_lifecycle();
	test_managed_ime();
	test_popup_wire();
	test_inhibitor_and_cursor();
	test_selection_send();
	test_multi_window_routing();
	test_layer_wire();
	test_keymap_wire();
	CHECK_DONE("test_wire");
}
