/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The main loop: a thin wrapper over libtam's tam_loop (<tam_loop.h>), one
 * poll() over file descriptors, monotonic timers and deferred jobs. Idle
 * means blocked in poll() with no timeout, so an idle program uses no CPU. */
#ifndef ATOM_LOOP_H
#define ATOM_LOOP_H

#include <stdbool.h>
#include <stdint.h>

#include <tam_loop.h>
#include <tam_time.h>

#define ATOM_FD_READ  TAM_FD_READ
#define ATOM_FD_WRITE TAM_FD_WRITE
#define ATOM_FD_ERROR TAM_FD_ERROR

typedef tam_loop_fd_fn    atom_fd_fn;
typedef tam_loop_timer_fn atom_timer_fn;
typedef tam_loop_job_fn   atom_job_fn;

#define atom_loop tam_loop

/* The main loop (atom_main_loop) is created on first use, so there is
 * nothing to initialize. Kept so callers from before 0.5.0 still build. */
static inline void atom_loop_init(tam_loop_t *l)
{
	(void)l;
}

static inline int atom_loop_watch(tam_loop_t *l, int fd, unsigned events,
	atom_fd_fn fn, void *data)
{
	return tam_loop_watch(l, fd, events, fn, data);
}

static inline void atom_loop_unwatch(tam_loop_t *l, int fd)
{
	tam_loop_unwatch(l, fd);
}

/* Returns a timer id (> 0), or 0 on failure: atom's contract, which callers
 * test with !id (tam_loop_timer returns -1). */
static inline int atom_loop_timer(tam_loop_t *l, uint64_t ms, atom_timer_fn fn,
	void *data)
{
	int id = tam_loop_timer(l, ms, fn, data);
	return id > 0 ? id : 0;
}

static inline void atom_loop_timer_cancel(tam_loop_t *l, int id)
{
	tam_loop_timer_cancel(l, id);
}

static inline int atom_loop_defer(tam_loop_t *l, atom_job_fn fn, void *data)
{
	return tam_loop_defer(l, fn, data);
}

static inline void atom_loop_iterate(tam_loop_t *l, int timeout_ms)
{
	(void)tam_loop_iterate(l, timeout_ms);
}

static inline int atom_loop_run(tam_loop_t *l)
{
	return tam_loop_run(l);
}

static inline void atom_loop_quit(tam_loop_t *l, int code)
{
	tam_loop_quit(l, code);
}

static inline uint64_t atom_now_ms(void)
{
	int64_t ms = tam_monotonic_ms();
	return ms > 0 ? (uint64_t)ms : 0u;
}

#endif
