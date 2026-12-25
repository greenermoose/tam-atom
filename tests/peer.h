/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The compositor's end of a test connection. It writes and reads raw
 * messages itself, so a mistake in libtam-wire cannot hide on both ends. */
#ifndef ATOM_TESTS_PEER_H
#define ATOM_TESTS_PEER_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <tam_wire.h>
#include <unistd.h>

#include "atom/wl.h"

struct peer {
	int fd;
	unsigned char in[16384];
	size_t off, len;
	int fds[8]; /* received, not yet taken */
	size_t nfds;
};

/* A message to send: argument words, and at most one descriptor. */
struct peer_msg {
	uint32_t words[1024];
	size_t n;
	int fd;
};

/* A received message. Reading past the end sets bad. */
struct peer_event {
	uint32_t object;
	uint16_t opcode;
	const unsigned char *args;
	size_t len;
	struct peer *peer;
	bool bad;
};

static inline void peer_init(struct peer *p, int fd)
{
	memset(p, 0, sizeof(*p));
	p->fd = fd;
}

static inline void peer_close(struct peer *p)
{
	for (size_t i = 0; i < p->nfds; i++)
		close(p->fds[i]);
	close(p->fd);
}

static inline void msg_init(struct peer_msg *m)
{
	m->n = 0;
	m->fd = -1;
}

static inline void msg_u32(struct peer_msg *m, uint32_t v)
{
	m->words[m->n++] = v;
}

static inline void msg_i32(struct peer_msg *m, int32_t v)
{
	msg_u32(m, (uint32_t)v);
}

static inline void msg_str(struct peer_msg *m, const char *s)
{
	size_t len = strlen(s) + 1, words = (len + 3) / 4;
	msg_u32(m, (uint32_t)len);
	m->words[m->n + words - 1] = 0;
	memcpy(&m->words[m->n], s, len);
	m->n += words;
}

static inline void msg_fd(struct peer_msg *m, int fd)
{
	m->fd = fd;
}

union peer_control {
	char buf[256];
	struct cmsghdr align;
};

/* Send one message at once. Returns 0, or -1. */
static inline int peer_send(struct peer *p, uint32_t object, uint16_t opcode,
	struct peer_msg *m)
{
	size_t size = (m->n + 2) * 4;
	uint32_t header[2] = { object, (uint32_t)(size << 16) | opcode };
	struct iovec iov[2] = { { header, 8 }, { m->words, m->n * 4 } };
	union peer_control ctl = {{0}};
	struct msghdr msg = { .msg_iov = iov, .msg_iovlen = 2 };
	if (m->fd >= 0) {
		msg.msg_control = ctl.buf;
		msg.msg_controllen = CMSG_SPACE(sizeof(int));
		struct cmsghdr *c = CMSG_FIRSTHDR(&msg);
		c->cmsg_level = SOL_SOCKET;
		c->cmsg_type = SCM_RIGHTS;
		c->cmsg_len = CMSG_LEN(sizeof(int));
		memcpy(CMSG_DATA(c), &m->fd, sizeof(int));
	}
	return sendmsg(p->fd, &msg, MSG_NOSIGNAL) == (ssize_t)size ? 0 : -1;
}

/* Read what the client sent. Returns the bytes read, 0 or less when there
 * are none. */
static inline ssize_t peer_read(struct peer *p)
{
	memmove(p->in, p->in + p->off, p->len - p->off);
	p->len -= p->off;
	p->off = 0;
	struct iovec iov = { p->in + p->len, sizeof(p->in) - p->len };
	union peer_control ctl;
	struct msghdr msg = { .msg_iov = &iov, .msg_iovlen = 1,
		.msg_control = ctl.buf, .msg_controllen = sizeof(ctl.buf) };
	ssize_t got = recvmsg(p->fd, &msg, MSG_DONTWAIT);
	if (got <= 0)
		return got;
	for (struct cmsghdr *c = CMSG_FIRSTHDR(&msg); c != NULL;
	     c = CMSG_NXTHDR(&msg, c)) {
		size_t n = (c->cmsg_len - CMSG_LEN(0)) / sizeof(int);
		for (size_t i = 0; i < n && p->nfds < 8; i++)
			memcpy(&p->fds[p->nfds++],
				CMSG_DATA(c) + i * sizeof(int), sizeof(int));
	}
	p->len += (size_t)got;
	return got;
}

/* The next message read: 1 with ev filled, or 0. */
static inline int peer_next(struct peer *p, struct peer_event *ev)
{
	uint32_t header[2];
	*ev = (struct peer_event){ .peer = p };
	if (p->len - p->off < 8)
		return 0;
	memcpy(header, p->in + p->off, 8);
	size_t size = header[1] >> 16;
	if (size < 8 || size > p->len - p->off)
		return 0;
	*ev = (struct peer_event){ .object = header[0],
		.opcode = (uint16_t)header[1], .args = p->in + p->off + 8,
		.len = size - 8, .peer = p };
	p->off += size;
	return 1;
}

static inline uint32_t ev_u32(struct peer_event *ev)
{
	uint32_t v = 0;
	if (ev->len < 4) {
		ev->bad = true;
		return 0;
	}
	memcpy(&v, ev->args, 4);
	ev->args += 4;
	ev->len -= 4;
	return v;
}

static inline int32_t ev_i32(struct peer_event *ev)
{
	return (int32_t)ev_u32(ev);
}

/* A string, or "" when it is missing or malformed. */
static inline const char *ev_str(struct peer_event *ev)
{
	size_t n = ev_u32(ev), padded = (n + 3) & ~(size_t)3;
	const char *s = (const char *)ev->args;
	if (n == 0 || padded > ev->len || s[n - 1] != '\0') {
		ev->bad = true;
		return "";
	}
	ev->args += padded;
	ev->len -= padded;
	return s;
}

/* The next received descriptor, or -1. */
static inline int ev_fd(struct peer_event *ev)
{
	struct peer *p = ev->peer;
	if (p->nfds == 0) {
		ev->bad = true;
		return -1;
	}
	int fd = p->fds[0];
	memmove(p->fds, p->fds + 1, --p->nfds * sizeof(int));
	return fd;
}

/* Put an object on the client's side, as if it had been bound. */
static inline uint32_t object(struct atom_wl_display *dpy,
	const struct tam_wire_interface *iface, void *data)
{
	return tam_wire_object_new(dpy->wire, iface, iface->version, data, NULL);
}

#endif
