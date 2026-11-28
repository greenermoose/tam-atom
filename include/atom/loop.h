/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The main loop: one poll() over file descriptors, monotonic timers and
 * deferred jobs. Idle means blocked in poll() with no timeout, so an idle
 * program uses no CPU. Ideas from Ecore's main loop (ideas/efl.md). */
#ifndef ATOM_LOOP_H
#define ATOM_LOOP_H

#include <stdbool.h>
#include <stdint.h>

#define ATOM_LOOP_FDS 32
#define ATOM_LOOP_TIMERS 32
#define ATOM_LOOP_JOBS 32

enum {
	ATOM_FD_READ = 1,
	ATOM_FD_WRITE = 2
};

/* An fd watch callback gets the ATOM_FD_* events that happened, plus
 * ATOM_FD_ERROR on hangup or error. */
#define ATOM_FD_ERROR 4
typedef void (*atom_fd_fn)(int fd, unsigned events, void *data);
/* A timer callback returns true to run again after the same interval. */
typedef bool (*atom_timer_fn)(void *data);
typedef void (*atom_job_fn)(void *data);

struct atom_loop {
	struct {
		int fd;
		unsigned want;
		atom_fd_fn fn;
		void *data;
	} fds[ATOM_LOOP_FDS];
	int nfds;
	struct {
		uint64_t due_ms, interval_ms;
		atom_timer_fn fn;
		void *data;
		int id; /* 0 marks a free slot */
	} timers[ATOM_LOOP_TIMERS];
	int next_timer_id;
	struct {
		atom_job_fn fn;
		void *data;
	} jobs[ATOM_LOOP_JOBS];
	int njobs;
	bool quit;
	int exit_code;
};

void atom_loop_init(struct atom_loop *l);

/* Watch fd for ATOM_FD_* events; watching it again changes the events.
 * Returns 0, or -1 when the table is full. */
int atom_loop_watch(struct atom_loop *l, int fd, unsigned events,
	atom_fd_fn fn, void *data);
void atom_loop_unwatch(struct atom_loop *l, int fd);

/* Run fn after ms milliseconds (and every ms after that while it returns
 * true). Returns a timer id (> 0), or 0 when the table is full. */
int atom_loop_timer(struct atom_loop *l, uint64_t ms, atom_timer_fn fn,
	void *data);
void atom_loop_timer_cancel(struct atom_loop *l, int id);

/* Run fn once, after the events being handled now and before the loop
 * sleeps again: where layout and redraw happen (Ecore's idle enterer).
 * The same fn and data queued twice run once. Returns 0, or -1 when full. */
int atom_loop_defer(struct atom_loop *l, atom_job_fn fn, void *data);

/* One pass: wait up to timeout_ms (-1 for no limit, still shortened by
 * the next timer), handle what is ready, then run deferred jobs. */
void atom_loop_iterate(struct atom_loop *l, int timeout_ms);
/* Iterate until atom_loop_quit. Returns the code given to quit. */
int atom_loop_run(struct atom_loop *l);
void atom_loop_quit(struct atom_loop *l, int code);

/* Milliseconds from CLOCK_MONOTONIC. */
uint64_t atom_now_ms(void);

#endif
