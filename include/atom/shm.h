/* Pixel buffers in shared memory, handed to the compositor as wl_buffers. */
#ifndef ATOM_SHM_H
#define ATOM_SHM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct tam_wire;

struct atom_buffer {
	uint32_t id;      /* wl_buffer, 0 when unused */
	uint32_t *pixels; /* XRGB8888 or ARGB8888, stride = width */
	int width, height;
	size_t size;
	bool busy;        /* attached; the compositor still reads it */
	void (*released)(void *data);
	void *release_data;
	unsigned gen;     /* new for every buffer made, never 0 (tam-atom) */
};

/* Create a width x height buffer. Returns 0, or -1 on failure. */
int atom_buffer_create(struct atom_buffer *b, struct tam_wire *w, uint32_t shm,
	int width, int height);
int atom_buffer_create_argb(struct atom_buffer *b, struct tam_wire *w,
	uint32_t shm, int width, int height);
void atom_buffer_free(struct atom_buffer *b, struct tam_wire *w);

#endif
