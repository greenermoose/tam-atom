/* Antialiased scan conversion of outlines into 8-bit coverage masks. */
#ifndef ATOM_RASTER_H
#define ATOM_RASTER_H

#include <stdint.h>

#include "atom/ttf.h"

/* Draw o into mask (w x h bytes, zeroed by this call). A font-unit point
 * (x, y) lands at pixel (x * sx + ox, oy - y * sy): y grows downward, oy
 * is the baseline. Parts outside the mask are clipped. Returns 0, or -1
 * when out of memory. */
int atom_raster(const struct atom_outline *o, float sx, float sy, float ox,
	float oy, uint8_t *mask, int w, int h);

#endif
