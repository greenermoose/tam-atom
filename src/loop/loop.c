/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The poll() main loop. Fixed tables, so nothing here allocates. */
#include "atom/loop.h"

#include <errno.h>
#include <poll.h>
#include <string.h>
#include <time.h>

uint64_t atom_now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

void atom_loop_init(struct atom_loop *l)
{
	memset(l, 0, sizeof(*l));
	l->next_timer_id = 1;
}

int atom_loop_watch(struct atom_loop *l, int fd, unsigned events,
	atom_fd_fn fn, void *data)
{
	for (int i = 0; i < l->nfds; i++) {
		if (l->fds[i].fd == fd) {
			l->fds[i].want = events;
			l->fds[i].fn = fn;
			l->fds[i].data = data;
			return 0;
		}
	}
	if (fd < 0 || l->nfds >= ATOM_LOOP_FDS)
		return -1;
	l->fds[l->nfds].fd = fd;
	l->fds[l->nfds].want = events;
	l->fds[l->nfds].fn = fn;
	l->fds[l->nfds].data = data;
	l->nfds++;
	return 0;
}

void atom_loop_unwatch(struct atom_loop *l, int fd)
{
	for (int i = 0; i < l->nfds; i++) {
		if (l->fds[i].fd == fd) {
			l->fds[i] = l->fds[l->nfds - 1];
			l->nfds--;
			return;
		}
	}
}

int atom_loop_timer(struct atom_loop *l, uint64_t ms, atom_timer_fn fn,
	void *data)
{
	for (int i = 0; i < ATOM_LOOP_TIMERS; i++) {
		if (l->timers[i].id == 0) {
			int id = l->next_timer_id++;
			if (l->next_timer_id <= 0)
				l->next_timer_id = 1;
			l->timers[i].id = id;
			l->timers[i].due_ms = atom_now_ms() + ms;
			l->timers[i].interval_ms = ms;
			l->timers[i].fn = fn;
			l->timers[i].data = data;
			return id;
		}
	}
	return 0;
}

void atom_loop_timer_cancel(struct atom_loop *l, int id)
{
	if (id <= 0)
		return;
	for (int i = 0; i < ATOM_LOOP_TIMERS; i++)
		if (l->timers[i].id == id)
			l->timers[i].id = 0;
}

int atom_loop_defer(struct atom_loop *l, atom_job_fn fn, void *data)
{
	for (int i = 0; i < l->njobs; i++)
		if (l->jobs[i].fn == fn && l->jobs[i].data == data)
			return 0;
	if (l->njobs >= ATOM_LOOP_JOBS)
		return -1;
	l->jobs[l->njobs].fn = fn;
	l->jobs[l->njobs].data = data;
	l->njobs++;
	return 0;
}

static void run_jobs(struct atom_loop *l)
{
	/* A job may queue another; run until the queue is empty, with a
	 * bound so two jobs queueing each other cannot spin for ever. */
	for (int round = 0; round < 8 && l->njobs > 0; round++) {
		int n = l->njobs;
		struct {
			atom_job_fn fn;
			void *data;
		} batch[ATOM_LOOP_JOBS];
		memcpy(batch, l->jobs, sizeof(batch[0]) * (size_t)n);
		l->njobs = 0;
		for (int i = 0; i < n; i++)
			batch[i].fn(batch[i].data);
	}
}

static int next_timeout(const struct atom_loop *l, int timeout_ms)
{
	uint64_t now = atom_now_ms();
	for (int i = 0; i < ATOM_LOOP_TIMERS; i++) {
		if (l->timers[i].id == 0)
			continue;
		uint64_t due = l->timers[i].due_ms;
		int wait = due <= now ? 0 :
			(due - now > 0x7fffffff ? 0x7fffffff : (int)(due - now));
		if (timeout_ms < 0 || wait < timeout_ms)
			timeout_ms = wait;
	}
	if (l->njobs > 0)
		timeout_ms = 0;
	return timeout_ms;
}

static void run_timers(struct atom_loop *l)
{
	uint64_t now = atom_now_ms();
	for (int i = 0; i < ATOM_LOOP_TIMERS; i++) {
		if (l->timers[i].id == 0 || l->timers[i].due_ms > now)
			continue;
		int id = l->timers[i].id;
		bool again = l->timers[i].fn(l->timers[i].data);
		/* The callback may have cancelled or replaced this slot. */
		if (l->timers[i].id != id)
			continue;
		if (again && l->timers[i].interval_ms > 0)
			l->timers[i].due_ms = now + l->timers[i].interval_ms;
		else
			l->timers[i].id = 0;
	}
}

void atom_loop_iterate(struct atom_loop *l, int timeout_ms)
{
	struct pollfd pfd[ATOM_LOOP_FDS];
	int n = l->nfds;
	for (int i = 0; i < n; i++) {
		pfd[i].fd = l->fds[i].fd;
		pfd[i].events = (short)(((l->fds[i].want & ATOM_FD_READ) ? POLLIN : 0) |
			((l->fds[i].want & ATOM_FD_WRITE) ? POLLOUT : 0));
		pfd[i].revents = 0;
	}
	int r = poll(pfd, (nfds_t)n, next_timeout(l, timeout_ms));
	if (r > 0) {
		for (int i = 0; i < n; i++) {
			if (pfd[i].revents == 0)
				continue;
			unsigned ev = 0;
			if (pfd[i].revents & POLLIN)
				ev |= ATOM_FD_READ;
			if (pfd[i].revents & POLLOUT)
				ev |= ATOM_FD_WRITE;
			if (pfd[i].revents & (POLLERR | POLLHUP | POLLNVAL))
				ev |= ATOM_FD_ERROR;
			/* Find the watch again: an earlier callback may have
			 * removed or moved it. */
			for (int j = 0; j < l->nfds; j++) {
				if (l->fds[j].fd == pfd[i].fd) {
					l->fds[j].fn(pfd[i].fd, ev, l->fds[j].data);
					break;
				}
			}
		}
	} else if (r < 0 && errno != EINTR) {
		l->quit = true;
		l->exit_code = 1;
	}
	run_timers(l);
	run_jobs(l);
}

int atom_loop_run(struct atom_loop *l)
{
	l->quit = false;
	run_jobs(l);
	while (!l->quit)
		atom_loop_iterate(l, -1);
	return l->exit_code;
}

void atom_loop_quit(struct atom_loop *l, int code)
{
	l->quit = true;
	l->exit_code = code;
}
