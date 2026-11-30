/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The main loop (backed by libtam's tam_loop): fd watches, timers, deferred
 * jobs, growth, and quitting. */
#include <unistd.h>

#include "check.h"
#include "atom/loop.h"

static int fd_hits, timer_hits, repeat_hits, job_hits;
static tam_loop_t *L;

static void on_fd(int fd, unsigned ev, void *data)
{
	(void)data;
	char c;
	if (ev & ATOM_FD_READ)
		CHECK(read(fd, &c, 1) == 1);
	fd_hits++;
}

static bool on_timer(void *data)
{
	(void)data;
	timer_hits++;
	return false;
}

static bool on_repeat(void *data)
{
	(void)data;
	return ++repeat_hits < 3;
}

static void on_job(void *data)
{
	(void)data;
	job_hits++;
}

static bool on_quit(void *data)
{
	(void)data;
	atom_loop_quit(L, 7);
	return false;
}

int main(void)
{
	L = tam_loop_new();
	CHECK(L != NULL);

	/* A pipe with a byte in it wakes the loop. */
	int p[2];
	CHECK(pipe(p) == 0);
	CHECK(atom_loop_watch(L, p[0], ATOM_FD_READ, on_fd, NULL) == 0);
	CHECK(write(p[1], "x", 1) == 1);
	atom_loop_iterate(L, 1000);
	CHECK(fd_hits == 1);
	/* Nothing ready: the timeout returns. */
	atom_loop_iterate(L, 0);
	CHECK(fd_hits == 1);
	atom_loop_unwatch(L, p[0]);
	CHECK(write(p[1], "y", 1) == 1);
	atom_loop_iterate(L, 0);
	CHECK(fd_hits == 1);

	/* Deferred jobs run once per queueing, deduplicated. */
	atom_loop_defer(L, on_job, NULL);
	atom_loop_defer(L, on_job, NULL);
	atom_loop_iterate(L, 0);
	CHECK(job_hits == 1);

	/* Timers: a one-shot, a repeating one, a cancelled one. */
	/* atom's contract: 0, not -1, when a timer cannot be armed. */
	CHECK(atom_loop_timer(L, 5, NULL, NULL) == 0);
	CHECK(atom_loop_timer(L, 5, on_timer, NULL) > 0);
	CHECK(atom_loop_timer(L, 1, on_repeat, NULL) > 0);
	int dead = atom_loop_timer(L, 1, on_timer, NULL);
	atom_loop_timer_cancel(L, dead);
	CHECK(atom_loop_timer(L, 60, on_quit, NULL) > 0);
	uint64_t t0 = atom_now_ms();
	CHECK(atom_loop_run(L) == 7);
	CHECK(atom_now_ms() - t0 >= 50);
	CHECK(timer_hits == 1);
	CHECK(repeat_hits == 3);

	/* Tables grow beyond the old 32-entry limit. */
	for (int i = 0; i < 48; i++)
		CHECK(atom_loop_timer(L, 1000, on_timer, NULL) > 0);

	close(p[0]);
	close(p[1]);
	tam_loop_free(L);
	CHECK_DONE("test_loop");
}
