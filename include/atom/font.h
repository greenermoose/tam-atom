/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Proportional text: a TrueType face at one pixel size, with fallback
 * faces for missing characters, a cache of rendered glyph masks at four
 * sub-pixel positions, and text measuring, fitting, ellipsizing and line
 * breaking. No FreeType and no fontconfig: the outlines come from
 * libtam-font. */
#ifndef ATOM_FONT_H
#define ATOM_FONT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "atom/draw.h"
#include <tam_font.h>

#define ATOM_FONT_FALLBACKS 4
/* Glyphs are placed at quarter-pixel positions across. */
#define ATOM_FONT_PHASES 4

enum atom_font_role {
	ATOM_FONT_SANS = 0,
	ATOM_FONT_SANS_BOLD,
	ATOM_FONT_MONO,
	ATOM_FONT_ICONS,
	ATOM_FONT_SYMBOLS, /* Nerd Font icons, for code points icons lack */
	ATOM_FONT_SHAPES, /* Unicode shapes and dingbats, tried last */
	ATOM_FONT_SANS_ITALIC,
	ATOM_FONT_MONO_BOLD,
	ATOM_FONT_MONO_ITALIC,
	ATOM_FONT_ROLES
};

struct atom_face {
	void *map;
	size_t map_len;
	struct tam_ttf ttf;
	float sx, sy; /* font units to pixels, across and down */
	bool loaded;
};

struct atom_glyph {
	uint32_t cp;      /* with used: the key, with phase */
	uint8_t phase;
	uint8_t face_index; /* 0 for main, 1..n for fallbacks */
	uint16_t gid;
	bool used;
	int16_t left, top; /* mask origin from the pen position and baseline */
	uint16_t w, h;
	int32_t adv64;    /* advance in 1/64 pixel */
	uint8_t *mask;    /* w x h coverage, NULL for an empty glyph */
};

struct atom_font {
	struct atom_face face;
	struct atom_face fallback[ATOM_FONT_FALLBACKS];
	int nfallback;
	float px;          /* em size in pixels */
	int ascent, descent, line_h; /* pixels; descent is positive */
	struct atom_glyph *slots;
	size_t nslots, used;
	struct tam_outline scratch;
};

/* The font file for a role: $ATOM_FONT_SANS, $ATOM_FONT_SANS_BOLD,
 * $ATOM_FONT_SANS_ITALIC, $ATOM_FONT_MONO, $ATOM_FONT_ICONS, $ATOM_FONT_SYMBOLS or
 * $ATOM_FONT_SHAPES when set and readable (and $ATOM_FONT_MONO_BOLD and
 * $ATOM_FONT_MONO_ITALIC), else the first installed of a
 * short list (Noto Sans, Liberation Sans, DejaVu Sans; JetBrains Mono,
 * DejaVu Sans Mono; TamlinuxIcons; Symbols Nerd Font Mono; Noto Sans
 * Symbols 2). The full JetBrains Mono Nerd Font stays last in the mono,
 * icon and symbol lists for hosts that still have it. NULL if none. */
const char *atom_font_find(enum atom_font_role role);

/* The i-th built-in path atom_font_find tries for role, from 0, in
 * order; NULL past the end. For tests and for messages that say where
 * fonts were looked for. */
const char *atom_font_candidate(enum atom_font_role role, int i);

/* Open path at px pixels per em. Returns 0, or -1 with a message in err. */
int atom_font_open(struct atom_font *f, const char *path, float px,
	char *err, size_t errlen);
/* The same on font data in memory, which must outlive f (tests). */
int atom_font_init(struct atom_font *f, const uint8_t *data, size_t len,
	float px, char *err, size_t errlen);
/* Add a face to try for characters f lacks. Returns 0, or -1. */
int atom_font_add_fallback(struct atom_font *f, const char *path);
int atom_font_add_fallback_mem(struct atom_font *f, const uint8_t *data,
	size_t len);
/* Add the faces a role's font falls back to, in order: the icon font, the
 * Nerd Font symbols, the mono font, the shapes font. Skips role itself, a
 * role with no font, and any file already in f (path is the file f was
 * opened from). Returns the number of faces added. */
int atom_font_add_role_fallbacks(struct atom_font *f,
	enum atom_font_role role, const char *path);
void atom_font_close(struct atom_font *f);

/* The glyph for cp at sub-pixel phase (0..ATOM_FONT_PHASES-1), rendered
 * on first use. NULL only when out of memory. */
const struct atom_glyph *atom_font_glyph(struct atom_font *f, uint32_t cp,
	unsigned phase);

/* Width in pixels of UTF-8 text (rounded up). Invalid bytes count as
 * U+FFFD. */
int atom_text_width(struct atom_font *f, const char *s, size_t len);
/* Bytes of the longest prefix of s (whole characters) that fits in maxw
 * pixels. */
size_t atom_text_fit(struct atom_font *f, const char *s, size_t len, int maxw);
/* Draw text with its baseline at y. Returns the pen's end x. */
int atom_text_draw(struct atom_surface *dst, struct atom_font *f, int x,
	int y, const char *s, size_t len, atom_color c);
/* Draw text cut to maxw pixels, ending in an ellipsis when it was cut. */
void atom_text_draw_fit(struct atom_surface *dst, struct atom_font *f, int x,
	int y, const char *s, size_t len, int maxw, atom_color c);
/* The first line of s for a width of maxw: breaks after the last space
 * that fits, at a newline, or inside a word that is wider than maxw.
 * Returns the bytes in the line (trailing space and newline excluded) and
 * sets *next to where the next line starts. */
size_t atom_text_break(struct atom_font *f, const char *s, size_t len,
	int maxw, size_t *next);

#endif
