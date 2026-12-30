/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Software drawing into 32-bit pixel surfaces: rectangles, rounded
 * rectangles and borders with antialiased corners, coverage-mask blits for
 * glyphs, a clip rectangle, and a damage list. Everything is in device
 * pixels. Ideas from the Evas software engine and LVGL's area list
 * (ideas/efl.md, ideas/lvgl.md). */
#ifndef ATOM_DRAW_H
#define ATOM_DRAW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* A colour is 0xAARRGGBB, not premultiplied. */
typedef uint32_t atom_color;

#define ATOM_RGB(r, g, b) \
	((atom_color)(0xff000000u | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b)))
#define ATOM_ALPHA(c) ((uint8_t)((c) >> 24))

struct atom_rect {
	int x, y, w, h;
};

/* Pixels are XRGB8888 by default, or premultiplied ARGB8888 when argb
 * is set after initialization. Stride is counted in pixels. Drawing is limited to clip,
 * which is always inside the surface. */
struct atom_surface {
	uint32_t *px;
	int w, h, stride;
	struct atom_rect clip;
	bool argb;
};

void atom_surface_init(struct atom_surface *s, uint32_t *px, int w, int h,
	int stride);

bool atom_rect_empty(struct atom_rect r);
struct atom_rect atom_rect_intersect(struct atom_rect a, struct atom_rect b);
struct atom_rect atom_rect_union(struct atom_rect a, struct atom_rect b);
bool atom_rect_contains(struct atom_rect r, int x, int y);
/* r shrunk by d on every side (grown when d < 0). */
struct atom_rect atom_rect_inset(struct atom_rect r, int d);

/* Set the clip (intersected with the surface) and return the old one. */
struct atom_rect atom_draw_clip(struct atom_surface *s, struct atom_rect r);

/* Clear the clipped rectangle to transparent black. */
void atom_draw_clear(struct atom_surface *s, struct atom_rect r);

/* Fill r with c, blending when c is not opaque. */
void atom_draw_fill(struct atom_surface *s, struct atom_rect r, atom_color c);
/* Fill r with corners of the given radius, antialiased. */
void atom_draw_rrect(struct atom_surface *s, struct atom_rect r, int radius,
	atom_color c);
/* A border of width px inside r, following the same rounded corners. */
void atom_draw_rrect_border(struct atom_surface *s, struct atom_rect r,
	int radius, int width, atom_color c);
/* Blend c through an 8-bit coverage mask (w x h, row stride mstride)
 * whose top-left lands at (x, y). */
void atom_draw_mask(struct atom_surface *s, int x, int y, const uint8_t *mask,
	int w, int h, int mstride, atom_color c);

/* Antialiased paths in device pixels, with points as x, y pairs. Each
 * returns 0, or -1 for fewer points than the shape needs, more than
 * ATOM_DRAW_POINTS_MAX, a point that is not finite, or no memory. */
#define ATOM_DRAW_POINTS_MAX 4096
/* Fill one closed polygon. Overlapping parts stay covered. */
int atom_draw_polygon(struct atom_surface *s, const float *xy, size_t n,
	atom_color c);
/* Stroke an open polyline width pixels wide, with mitred joins limited
 * to four times the half width and butt ends. Meant for smooth curves
 * sampled every few pixels; at most ATOM_DRAW_POINTS_MAX / 2 points. */
int atom_draw_polyline(struct atom_surface *s, const float *xy, size_t n,
	float width, atom_color c);
/* Fill a circle of radius r centred on (cx, cy). */
int atom_draw_disc(struct atom_surface *s, float cx, float cy, float r,
	atom_color c);

/* The close X of Tamlinux panels and windows, in the middle of r, for a
 * program that draws its own header. r is normally 28 logical pixels square;
 * the X keeps its size in a smaller one. scale120 is the display scale in
 * 120ths. hover fills r softly, more so when pressed; bright alone only
 * strengthens the X, for the keyboard's focus. */
void atom_draw_close(struct atom_surface *s, struct atom_rect r,
	unsigned scale120, atom_color fg, bool bright, bool hover, bool pressed);

/* Parse "#rgb", "#rrggbb" or "#rrggbbaa". Returns true and sets *c. */
bool atom_color_parse(const char *text, atom_color *c);
/* a and b mixed: t = 0 gives a, t = 255 gives b. */
atom_color atom_color_mix(atom_color a, atom_color b, unsigned t);

/* Damage: the rectangles that need drawing. Overlapping or nearby
 * rectangles merge when the result is not much bigger; when the list is
 * full it becomes the whole area. Never allocates. */
#define ATOM_DAMAGE_MAX 16

struct atom_damage {
	struct atom_rect r[ATOM_DAMAGE_MAX];
	int n;
	bool full;
	struct atom_rect bounds; /* the whole area, for full */
};

void atom_damage_reset(struct atom_damage *d, int w, int h);
void atom_damage_add(struct atom_damage *d, struct atom_rect r);
void atom_damage_all(struct atom_damage *d);
/* Add everything in src to d. */
void atom_damage_merge(struct atom_damage *d, const struct atom_damage *src);
bool atom_damage_empty(const struct atom_damage *d);
/* The rectangles to draw: d->r[0..n), or just bounds when full. */
int atom_damage_rects(const struct atom_damage *d, const struct atom_rect **out);

#endif
