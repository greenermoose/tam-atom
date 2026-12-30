/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Font files, faces, fallbacks and the glyph cache. */
#include "atom/font.h"

#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <tam_font.h>

/* Fonts are untrusted, and so is their size. */
#define FONT_FILE_MAX (64u * 1024u * 1024u)
/* A glyph mask larger than this is a broken font or a silly size. */
#define GLYPH_DIM_MAX 512

static const char *const candidates[ATOM_FONT_ROLES][8] = {
	[ATOM_FONT_SANS] = {
		"/usr/share/fonts/noto/NotoSans-Regular.ttf",
		"/usr/share/fonts/TTF/NotoSans-Regular.ttf",
		"/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
		"/usr/share/fonts/TTF/DejaVuSans.ttf",
		"/usr/share/fonts/dejavu/DejaVuSans.ttf",
		NULL },
	[ATOM_FONT_SANS_BOLD] = {
		"/usr/share/fonts/noto/NotoSans-Bold.ttf",
		"/usr/share/fonts/TTF/NotoSans-Bold.ttf",
		"/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
		"/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
		"/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
		NULL },
	[ATOM_FONT_MONO] = {
		"/usr/share/fonts/TTF/JetBrainsMono-Regular.ttf",
		"/usr/share/fonts/jetbrains-mono/JetBrainsMono-Regular.ttf",
		"/usr/share/fonts/TTF/JetBrainsMonoNerdFont-Regular.ttf",
		"/usr/share/fonts/TTF/DejaVuSansMono.ttf",
		"/usr/share/fonts/dejavu/DejaVuSansMono.ttf",
		"/usr/share/fonts/noto/NotoSansMono-Regular.ttf",
		NULL },
	[ATOM_FONT_ICONS] = {
		"/usr/share/fonts/tamlinux/TamlinuxIcons.ttf",
		"/usr/share/fonts/TTF/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/nerd-fonts/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/NerdFonts/ttf/symbols/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/symbols-nerd-font/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/TTF/JetBrainsMonoNerdFont-Regular.ttf",
		NULL },
	/* The Nerd Font icons on their own. The full Nerd Font carries the
	 * same icons on hosts that still have it. */
	[ATOM_FONT_SYMBOLS] = {
		"/usr/share/fonts/TTF/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/nerd-fonts/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/NerdFonts/ttf/symbols/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/symbols-nerd-font/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/TTF/JetBrainsMonoNerdFont-Regular.ttf",
		NULL },
	/* Shapes, dingbats and Braille that window titles use. */
	[ATOM_FONT_SHAPES] = {
		"/usr/share/fonts/noto/NotoSansSymbols2-Regular.ttf",
		"/usr/share/fonts/TTF/NotoSansSymbols2-Regular.ttf",
		"/usr/share/fonts/TTF/DejaVuSans.ttf",
		"/usr/share/fonts/dejavu/DejaVuSans.ttf",
		NULL },
	[ATOM_FONT_SANS_ITALIC] = {
		"/usr/share/fonts/noto/NotoSans-Italic.ttf",
		"/usr/share/fonts/TTF/NotoSans-Italic.ttf",
		"/usr/share/fonts/liberation/LiberationSans-Italic.ttf",
		"/usr/share/fonts/TTF/DejaVuSans-Oblique.ttf",
		"/usr/share/fonts/dejavu/DejaVuSans-Oblique.ttf",
		NULL },
	/* Only faces as wide as the plain one: they share its cells. */
	[ATOM_FONT_MONO_BOLD] = {
		"/usr/share/fonts/TTF/JetBrainsMono-Bold.ttf",
		"/usr/share/fonts/jetbrains-mono/JetBrainsMono-Bold.ttf",
		"/usr/share/fonts/TTF/JetBrainsMonoNerdFont-Bold.ttf",
		"/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf",
		"/usr/share/fonts/dejavu/DejaVuSansMono-Bold.ttf",
		NULL },
	[ATOM_FONT_MONO_ITALIC] = {
		"/usr/share/fonts/TTF/JetBrainsMono-Italic.ttf",
		"/usr/share/fonts/jetbrains-mono/JetBrainsMono-Italic.ttf",
		"/usr/share/fonts/TTF/JetBrainsMonoNerdFont-Italic.ttf",
		"/usr/share/fonts/TTF/DejaVuSansMono-Oblique.ttf",
		"/usr/share/fonts/dejavu/DejaVuSansMono-Oblique.ttf",
		NULL },
};

static const char *const role_env[ATOM_FONT_ROLES] = {
	"ATOM_FONT_SANS", "ATOM_FONT_SANS_BOLD", "ATOM_FONT_MONO",
	"ATOM_FONT_ICONS", "ATOM_FONT_SYMBOLS", "ATOM_FONT_SHAPES",
	"ATOM_FONT_SANS_ITALIC", "ATOM_FONT_MONO_BOLD", "ATOM_FONT_MONO_ITALIC"
};

const char *atom_font_candidate(enum atom_font_role role, int i)
{
	if ((unsigned)role >= ATOM_FONT_ROLES || i < 0 ||
	    i >= (int)(sizeof(candidates[0]) / sizeof(candidates[0][0])))
		return NULL;
	return candidates[role][i];
}

const char *atom_font_find(enum atom_font_role role)
{
	if ((unsigned)role >= ATOM_FONT_ROLES)
		return NULL;
	const char *env = getenv(role_env[role]);
	if (env != NULL && env[0] != '\0' && access(env, R_OK) == 0)
		return env;
	for (int i = 0; candidates[role][i] != NULL; i++)
		if (access(candidates[role][i], R_OK) == 0)
			return candidates[role][i];
	return NULL;
}

static int map_file(const char *path, void **map, size_t *len, char *err,
	size_t errlen)
{
	int fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0) {
		snprintf(err, errlen, "cannot open %s", path);
		return -1;
	}
	struct stat st;
	if (fstat(fd, &st) != 0 || st.st_size <= 0 ||
	    (unsigned long long)st.st_size > FONT_FILE_MAX) {
		close(fd);
		snprintf(err, errlen, "%s: bad size", path);
		return -1;
	}
	void *m = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
	close(fd);
	if (m == MAP_FAILED) {
		snprintf(err, errlen, "cannot map %s", path);
		return -1;
	}
	*map = m;
	*len = (size_t)st.st_size;
	return 0;
}

/* Scales for a face at px: uniform across; down, nudged so the x-height
 * lands on a whole pixel, which keeps small text crisp (as tam-last
 * does for its cells). */
static void face_scale(struct atom_face *fc, float px)
{
	float s = px / (float)fc->ttf.units_per_em;
	fc->sx = s;
	fc->sy = s;
	if (fc->ttf.x_height > 0) {
		float xh = (float)fc->ttf.x_height * s;
		float snapped = roundf(xh);
		if (snapped >= 1.0f && fabsf(snapped - xh) < 0.5f)
			fc->sy = s * snapped / xh;
	}
}

static int face_load(struct atom_face *fc, const uint8_t *data, size_t len,
	float px, char *err, size_t errlen)
{
	if (tam_ttf_load(&fc->ttf, data, len, err, errlen) != 0)
		return -1;
	face_scale(fc, px);
	fc->loaded = true;
	return 0;
}

static void face_close(struct atom_face *fc)
{
	if (fc->map != NULL)
		munmap(fc->map, fc->map_len);
	memset(fc, 0, sizeof(*fc));
}

static int font_setup(struct atom_font *f, float px, char *err, size_t errlen)
{
	if (!(px >= 4.0f && px <= 256.0f)) {
		snprintf(err, errlen, "font size %.1f px out of range", (double)px);
		return -1;
	}
	f->px = px;
	const struct tam_ttf *t = &f->face.ttf;
	float s = f->face.sy;
	f->ascent = (int)ceilf((float)t->ascender * s);
	f->descent = (int)ceilf((float)-t->descender * s);
	if (f->ascent < 1)
		f->ascent = (int)ceilf(px * 0.8f);
	if (f->descent < 0)
		f->descent = 0;
	f->line_h = f->ascent + f->descent +
		(t->line_gap > 0 ? (int)roundf((float)t->line_gap * s) : 0);
	f->nslots = 256;
	f->slots = calloc(f->nslots, sizeof(*f->slots));
	if (f->slots == NULL) {
		snprintf(err, errlen, "out of memory");
		return -1;
	}
	return 0;
}

int atom_font_open(struct atom_font *f, const char *path, float px,
	char *err, size_t errlen)
{
	memset(f, 0, sizeof(*f));
	if (map_file(path, &f->face.map, &f->face.map_len, err, errlen) != 0)
		return -1;
	if (face_load(&f->face, f->face.map, f->face.map_len, px, err,
		    errlen) != 0 || font_setup(f, px, err, errlen) != 0) {
		atom_font_close(f);
		return -1;
	}
	return 0;
}

int atom_font_init(struct atom_font *f, const uint8_t *data, size_t len,
	float px, char *err, size_t errlen)
{
	memset(f, 0, sizeof(*f));
	if (face_load(&f->face, data, len, px, err, errlen) != 0 ||
	    font_setup(f, px, err, errlen) != 0) {
		atom_font_close(f);
		return -1;
	}
	return 0;
}

static int add_fallback(struct atom_font *f, void *map, size_t maplen,
	const uint8_t *data, size_t len)
{
	if (f->nfallback >= ATOM_FONT_FALLBACKS)
		return -1;
	struct atom_face *fc = &f->fallback[f->nfallback];
	char err[128];
	memset(fc, 0, sizeof(*fc));
	if (face_load(fc, data, len, f->px, err, sizeof(err)) != 0) {
		if (map != NULL)
			munmap(map, maplen);
		memset(fc, 0, sizeof(*fc));
		return -1;
	}
	fc->map = map;
	fc->map_len = maplen;
	f->nfallback++;
	return 0;
}

int atom_font_add_fallback(struct atom_font *f, const char *path)
{
	void *map;
	size_t len;
	char err[128];
	if (path == NULL || map_file(path, &map, &len, err, sizeof(err)) != 0)
		return -1;
	return add_fallback(f, map, len, map, len);
}

int atom_font_add_fallback_mem(struct atom_font *f, const uint8_t *data,
	size_t len)
{
	return add_fallback(f, NULL, 0, data, len);
}

int atom_font_add_role_fallbacks(struct atom_font *f,
	enum atom_font_role role, const char *path)
{
	static const enum atom_font_role order[] = {
		ATOM_FONT_ICONS, ATOM_FONT_SYMBOLS, ATOM_FONT_MONO,
		ATOM_FONT_SHAPES
	};
	const char *added[1 + ATOM_FONT_FALLBACKS];
	int nadded = 0, n = 0;
	if (path != NULL)
		added[nadded++] = path;
	for (size_t k = 0; k < sizeof(order) / sizeof(order[0]); k++) {
		if (order[k] == role)
			continue;
		const char *fb = atom_font_find(order[k]);
		bool seen = fb == NULL;
		for (int j = 0; !seen && j < nadded; j++)
			seen = strcmp(added[j], fb) == 0;
		if (seen || atom_font_add_fallback(f, fb) != 0)
			continue;
		added[nadded++] = fb;
		n++;
	}
	return n;
}

void atom_font_close(struct atom_font *f)
{
	if (f->slots != NULL) {
		for (size_t i = 0; i < f->nslots; i++)
			free(f->slots[i].mask);
		free(f->slots);
	}
	tam_outline_free(&f->scratch);
	face_close(&f->face);
	for (int i = 0; i < f->nfallback; i++)
		face_close(&f->fallback[i]);
	memset(f, 0, sizeof(*f));
}

/* Which face has cp, and its glyph index there. The main face when none
 * does, so its missing-glyph box is drawn. */
static struct atom_face *face_for(struct atom_font *f, uint32_t cp,
	uint32_t *gid)
{
	*gid = tam_ttf_glyph(&f->face.ttf, cp);
	if (*gid != 0)
		return &f->face;
	for (int i = 0; i < f->nfallback; i++) {
		uint32_t g = tam_ttf_glyph(&f->fallback[i].ttf, cp);
		if (g != 0) {
			*gid = g;
			return &f->fallback[i];
		}
	}
	return &f->face;
}

static void render(struct atom_font *f, struct atom_glyph *g)
{
	uint32_t gid;
	struct atom_face *fc = face_for(f, g->cp, &gid);
	g->gid = (uint16_t)gid;
	g->face_index = fc == &f->face ? 0 : (uint8_t)(fc - f->fallback + 1);
	g->adv64 = (int32_t)lroundf((float)tam_ttf_advance(&fc->ttf, gid) *
		fc->sx * 64.0f);
	if (g->cp == ' ' || g->cp == '\t' || g->cp == '\n')
		return;
	if (tam_ttf_outline(&fc->ttf, gid, &f->scratch) != 0 ||
	    f->scratch.npoints == 0)
		return;
	float minx = f->scratch.x[0], maxx = minx;
	float miny = f->scratch.y[0], maxy = miny;
	for (size_t i = 1; i < f->scratch.npoints; i++) {
		float x = f->scratch.x[i], y = f->scratch.y[i];
		minx = x < minx ? x : minx;
		maxx = x > maxx ? x : maxx;
		miny = y < miny ? y : miny;
		maxy = y > maxy ? y : maxy;
	}
	float phase = (float)g->phase / ATOM_FONT_PHASES;
	int x0 = (int)floorf(minx * fc->sx + phase);
	int x1 = (int)ceilf(maxx * fc->sx + phase);
	int y0 = (int)floorf(-maxy * fc->sy);
	int y1 = (int)ceilf(-miny * fc->sy);
	int w = x1 - x0, h = y1 - y0;
	if (w <= 0 || h <= 0 || w > GLYPH_DIM_MAX || h > GLYPH_DIM_MAX)
		return;
	uint8_t *mask = malloc((size_t)w * (size_t)h);
	if (mask == NULL)
		return;
	if (tam_raster(&f->scratch, fc->sx, fc->sy, phase - (float)x0,
		    (float)-y0, mask, w, h) != 0) {
		free(mask);
		return;
	}
	g->mask = mask;
	g->w = (uint16_t)w;
	g->h = (uint16_t)h;
	g->left = (int16_t)x0;
	g->top = (int16_t)y0;
}

static size_t slot_of(uint32_t cp, unsigned phase, size_t n)
{
	uint32_t k = cp * 4u + phase;
	k ^= k >> 16;
	k *= 0x45d9f3bu;
	k ^= k >> 16;
	return k & (n - 1);
}

static int grow(struct atom_font *f)
{
	size_t n = f->nslots * 2;
	struct atom_glyph *s = calloc(n, sizeof(*s));
	if (s == NULL)
		return -1;
	for (size_t i = 0; i < f->nslots; i++) {
		if (!f->slots[i].used)
			continue;
		size_t j = slot_of(f->slots[i].cp, f->slots[i].phase, n);
		while (s[j].used)
			j = (j + 1) & (n - 1);
		s[j] = f->slots[i];
	}
	free(f->slots);
	f->slots = s;
	f->nslots = n;
	return 0;
}

const struct atom_glyph *atom_font_glyph(struct atom_font *f, uint32_t cp,
	unsigned phase)
{
	phase %= ATOM_FONT_PHASES;
	if (f->slots == NULL)
		return NULL;
	size_t i = slot_of(cp, phase, f->nslots);
	while (f->slots[i].used) {
		if (f->slots[i].cp == cp && f->slots[i].phase == phase)
			return &f->slots[i];
		i = (i + 1) & (f->nslots - 1);
	}
	if ((f->used + 1) * 4 > f->nslots * 3) {
		if (grow(f) != 0)
			return NULL;
		i = slot_of(cp, phase, f->nslots);
		while (f->slots[i].used)
			i = (i + 1) & (f->nslots - 1);
	}
	struct atom_glyph *g = &f->slots[i];
	memset(g, 0, sizeof(*g));
	g->cp = cp;
	g->phase = (uint8_t)phase;
	g->used = true;
	f->used++;
	render(f, g);
	return g;
}
