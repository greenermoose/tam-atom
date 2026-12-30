/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Proportional text on the in-memory fixture font (every advance is 600
 * of 1000 units, so at 10 px each character is 6 px wide), then on the
 * real UI font when it is installed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "check.h"
#include "atom/font.h"
#include "ttf_fixture.h"

/* Write the fixture font to a new file in dir; the name goes in out. */
static int write_fixture(const char *dir, const char *name, char *out,
	size_t outlen)
{
	struct fx fx;
	size_t len = fx_build(&fx);
	snprintf(out, outlen, "%s/%s", dir, name);
	FILE *fp = fopen(out, "wb");
	if (fp == NULL)
		return -1;
	size_t put = fwrite(fx.b, 1, len, fp);
	return fclose(fp) == 0 && put == len ? 0 : -1;
}

/* Text faces fall back to our icons, then the Nerd Font symbols, then the
 * mono face, then the shapes font, each file once: with the plain fonts set
 * every role gets its own file; with only the full Nerd Font, the symbol and
 * mono roles share one file, which loads once. */
static void test_role_fallbacks(void)
{
	const char *tmp = getenv("TMPDIR");
	char dir[200];
	snprintf(dir, sizeof(dir), "%s/atom-fonts-XXXXXX",
		tmp != NULL && tmp[0] != '\0' ? tmp : "/tmp");
	if (mkdtemp(dir) == NULL) {
		CHECK(0);
		return;
	}
	char sans[256], icons[256], symbols[256], mono[256], shapes[256];
	CHECK(write_fixture(dir, "sans.ttf", sans, sizeof(sans)) == 0);
	CHECK(write_fixture(dir, "icons.ttf", icons, sizeof(icons)) == 0);
	CHECK(write_fixture(dir, "symbols.ttf", symbols, sizeof(symbols)) == 0);
	CHECK(write_fixture(dir, "mono.ttf", mono, sizeof(mono)) == 0);
	CHECK(write_fixture(dir, "shapes.ttf", shapes, sizeof(shapes)) == 0);
	setenv("ATOM_FONT_ICONS", icons, 1);
	setenv("ATOM_FONT_SYMBOLS", symbols, 1);
	setenv("ATOM_FONT_MONO", mono, 1);
	setenv("ATOM_FONT_SHAPES", shapes, 1);
	CHECK(strcmp(atom_font_find(ATOM_FONT_SYMBOLS), symbols) == 0);

	struct atom_font f;
	char err[160];
	/* Plain JetBrains Mono plus the symbols font. */
	CHECK(atom_font_open(&f, sans, 10.0f, err, sizeof(err)) == 0);
	CHECK(atom_font_add_role_fallbacks(&f, ATOM_FONT_SANS, sans) == 4);
	CHECK(f.nfallback == 4);
	atom_font_close(&f);
	CHECK(atom_font_open(&f, mono, 10.0f, err, sizeof(err)) == 0);
	CHECK(atom_font_add_role_fallbacks(&f, ATOM_FONT_MONO, mono) == 3);
	atom_font_close(&f);
	CHECK(atom_font_open(&f, icons, 10.0f, err, sizeof(err)) == 0);
	CHECK(atom_font_add_role_fallbacks(&f, ATOM_FONT_ICONS, icons) == 3);
	atom_font_close(&f);

	/* The full Nerd Font alone serves both symbols and mono. */
	setenv("ATOM_FONT_SYMBOLS", mono, 1);
	CHECK(atom_font_open(&f, sans, 10.0f, err, sizeof(err)) == 0);
	CHECK(atom_font_add_role_fallbacks(&f, ATOM_FONT_SANS, sans) == 3);
	atom_font_close(&f);
	CHECK(atom_font_open(&f, mono, 10.0f, err, sizeof(err)) == 0);
	CHECK(atom_font_add_role_fallbacks(&f, ATOM_FONT_MONO, mono) == 2);
	atom_font_close(&f);

	unsetenv("ATOM_FONT_ICONS");
	unsetenv("ATOM_FONT_SYMBOLS");
	unsetenv("ATOM_FONT_MONO");
	unsetenv("ATOM_FONT_SHAPES");
	unlink(sans);
	unlink(icons);
	unlink(symbols);
	unlink(mono);
	unlink(shapes);
	rmdir(dir);
}

static int is_candidate(enum atom_font_role role, const char *path)
{
	for (int i = 0; atom_font_candidate(role, i) != NULL; i++)
		if (strcmp(atom_font_candidate(role, i), path) == 0)
			return 1;
	return 0;
}

/* Arch (TTF/), Alpine (noto/, dejavu/, nerd-fonts/) and Void (noto/,
 * TTF/ for DejaVu, NerdFonts/ttf/symbols/) and Gentoo
 * (symbols-nerd-font/) layouts are all on the lists, and our own icon font
 * still comes first. */
static void test_distribution_folders(void)
{
	static const char *const symbols[] = {
		"/usr/share/fonts/TTF/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/nerd-fonts/SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/NerdFonts/ttf/symbols/"
			"SymbolsNerdFontMono-Regular.ttf",
		"/usr/share/fonts/symbols-nerd-font/SymbolsNerdFontMono-Regular.ttf",
	};
	for (size_t i = 0; i < sizeof(symbols) / sizeof(symbols[0]); i++) {
		CHECK(is_candidate(ATOM_FONT_ICONS, symbols[i]));
		CHECK(is_candidate(ATOM_FONT_SYMBOLS, symbols[i]));
	}
	CHECK(strcmp(atom_font_candidate(ATOM_FONT_ICONS, 0),
		"/usr/share/fonts/tamlinux/TamlinuxIcons.ttf") == 0);
	CHECK(is_candidate(ATOM_FONT_SANS,
		"/usr/share/fonts/noto/NotoSans-Regular.ttf"));
	CHECK(is_candidate(ATOM_FONT_SANS_BOLD,
		"/usr/share/fonts/noto/NotoSans-Bold.ttf"));
	CHECK(is_candidate(ATOM_FONT_SANS, "/usr/share/fonts/TTF/DejaVuSans.ttf"));
	CHECK(is_candidate(ATOM_FONT_SANS,
		"/usr/share/fonts/dejavu/DejaVuSans.ttf"));
	CHECK(is_candidate(ATOM_FONT_MONO,
		"/usr/share/fonts/TTF/DejaVuSansMono.ttf"));
	CHECK(is_candidate(ATOM_FONT_MONO,
		"/usr/share/fonts/noto/NotoSansMono-Regular.ttf"));
	CHECK(is_candidate(ATOM_FONT_SHAPES,
		"/usr/share/fonts/noto/NotoSansSymbols2-Regular.ttf"));
	CHECK(atom_font_candidate(ATOM_FONT_ROLES, 0) == NULL);
	CHECK(atom_font_candidate(ATOM_FONT_SANS, -1) == NULL);
	CHECK(atom_font_candidate(ATOM_FONT_SANS, 1000) == NULL);
}

/* Bold and italic code share the plain face's cells, so on a machine that has
 * the three faces they must be as wide. */
static void test_code_widths(void)
{
	static const enum atom_font_role roles[] = { ATOM_FONT_MONO,
		ATOM_FONT_MONO_BOLD, ATOM_FONT_MONO_ITALIC };
	int width[3] = { 0 };
	for (size_t i = 0; i < 3; i++) {
		struct atom_font f;
		char err[160];
		const char *path = atom_font_find(roles[i]);
		if (path == NULL || strstr(path, "JetBrainsMono") == NULL)
			return;
		CHECK(atom_font_open(&f, path, 20, err, sizeof(err)) == 0);
		width[i] = atom_text_width(&f, "MMMMiiii", 8);
		atom_font_close(&f);
	}
	CHECK(width[0] > 0 && width[1] == width[0] && width[2] == width[0]);
}

static long ink(const uint32_t *px, int n)
{
	long s = 0;
	for (int i = 0; i < n; i++)
		s += px[i] & 0xff;
	return s;
}

static void test_kerned_text(void)
{
	const char *path = atom_font_find(ATOM_FONT_SANS);
	if (path == NULL || strstr(path, "NotoSans-Regular.ttf") == NULL)
		return;
	for (unsigned scale = 120; scale <= 150; scale += 30) {
		struct atom_font f;
		char err[160];
		int loaded = atom_font_open(&f, path, 24.0f * scale / 120, err,
			sizeof(err));
		CHECK(loaded == 0);
		if (loaded != 0)
			return;
		uint32_t pixels[96 * 60] = {0};
		struct atom_surface s;
		atom_surface_init(&s, pixels, 96, 60, 96);
		CHECK(tam_ttf_kern(&f.face.ttf, tam_ttf_glyph(&f.face.ttf, 'A'),
			tam_ttf_glyph(&f.face.ttf, 'V')) < 0);
		int width = atom_text_width(&f, "AV", 2);
		CHECK(width < atom_text_width(&f, "A", 1) + atom_text_width(&f, "V", 1));
		CHECK(atom_text_fit(&f, "AV", 2, width) == 2);
		CHECK(atom_text_fit(&f, "AV", 2, width - 1) == 1);
		CHECK(atom_text_draw(&s, &f, 2, 45, "AV", 2, 0xffffffff) == 2 + width);
		size_t next;
		CHECK(atom_text_break(&f, "AVA", 3, width, &next) == 2 && next == 2);
		atom_font_close(&f);
	}
}

int main(void)
{
	test_kerned_text();
	test_role_fallbacks();
	test_distribution_folders();
	test_code_widths();
	struct fx fx;
	size_t len = fx_build(&fx);
	struct atom_font f;
	char err[160];
	CHECK(atom_font_init(&f, fx.b, len, 10.0f, err, sizeof(err)) == 0);
	CHECK(f.ascent == 8 && f.descent == 2 && f.line_h == 10);

	CHECK(atom_text_width(&f, "", 0) == 0);
	CHECK(atom_text_width(&f, "A", 1) == 6);
	CHECK(atom_text_width(&f, "ABCAB", 5) == 30);
	/* A newline ends the measure. */
	CHECK(atom_text_width(&f, "AB\nABC", 6) == 12);
	/* Invalid UTF-8 counts as one replacement character per byte. */
	CHECK(atom_text_width(&f, "\xff\xfe", 2) == 12);

	CHECK(atom_text_fit(&f, "AAAAA", 5, 17) == 2);
	CHECK(atom_text_fit(&f, "AAAAA", 5, 18) == 3);
	CHECK(atom_text_fit(&f, "AAAAA", 5, 100) == 5);
	CHECK(atom_text_fit(&f, "AAAAA", 5, 0) == 0);

	/* Breaking: after the last space that fits, at newlines, and inside
	 * a word wider than the line. */
	size_t next;
	const char *t = "AA AA AAAA";
	CHECK(atom_text_break(&f, t, strlen(t), 33, &next) == 5 && next == 6);
	CHECK(atom_text_break(&f, t + 6, strlen(t + 6), 33, &next) == 4 &&
		next == 4);
	CHECK(atom_text_break(&f, "AB\nC", 4, 100, &next) == 2 && next == 3);
	CHECK(atom_text_break(&f, "AAAAAAAAAA", 10, 20, &next) == 3 && next == 3);
	CHECK(atom_text_break(&f, "AAA", 3, 1, &next) == 1 && next == 1);

	/* Glyphs are cached per sub-pixel phase. */
	const struct atom_glyph *g = atom_font_glyph(&f, 'A', 0);
	CHECK(g != NULL && g->mask != NULL && g->adv64 == 6 * 64);
	CHECK(atom_font_glyph(&f, 'A', 0) == g);
	CHECK(atom_font_glyph(&f, 'A', 2) != g);
	for (uint32_t cp = 1; cp < 2000; cp++) /* forces the cache to grow */
		CHECK(atom_font_glyph(&f, cp, cp % 4) != NULL);

	/* Drawing puts ink inside the box and none outside; a cut line
	 * stays within its width. */
	uint32_t px[60 * 12];
	memset(px, 0, sizeof(px));
	struct atom_surface s;
	atom_surface_init(&s, px, 60, 12, 60);
	int end = atom_text_draw(&s, &f, 0, 9, "AB", 2, 0xffffffffu);
	CHECK(end == 12);
	CHECK(ink(px, 60 * 12) > 0);
	memset(px, 0, sizeof(px));
	atom_text_draw_fit(&s, &f, 0, 9, "AAAAAAAAAAAA", 12, 30, 0xffffffffu);
	long beyond = 0;
	for (int y = 0; y < 12; y++)
		beyond += ink(px + y * 60 + 31, 29);
	CHECK(beyond == 0);
	atom_font_close(&f);

	/* Bad sizes are refused. */
	CHECK(atom_font_init(&f, fx.b, len, 1.0f, err, sizeof(err)) != 0);
	CHECK(atom_font_init(&f, fx.b, len, 10000.0f, err, sizeof(err)) != 0);

	/* The real UI font, when it is here: proportional, with fallbacks. */
	const char *sans = atom_font_find(ATOM_FONT_SANS);
	if (sans != NULL) {
		CHECK(atom_font_open(&f, sans, 14.0f, err, sizeof(err)) == 0);
		int wi = atom_text_width(&f, "iiii", 4);
		int wm = atom_text_width(&f, "MMMM", 4);
		CHECK(wi > 0 && wm > wi * 2);
		printf("test_text: %s at 14 px: line %d, 'MMMM' %d px, 'iiii' %d px\n",
			sans, f.line_h, wm, wi);
		const char *icons = atom_font_find(ATOM_FONT_ICONS);
		if (icons != NULL)
			CHECK(atom_font_add_fallback(&f, icons) == 0);
		atom_font_close(&f);
		/* Claude Code starts its window titles with these. */
		const char *shapes = atom_font_find(ATOM_FONT_SHAPES);
		if (shapes != NULL && strstr(shapes, "NotoSansSymbols2") != NULL) {
			CHECK(atom_font_open(&f, sans, 14.0f, err, sizeof(err)) == 0);
			atom_font_add_role_fallbacks(&f, ATOM_FONT_SANS, sans);
			CHECK(atom_font_glyph(&f, 0x2733, 0)->face_index != 0);
			CHECK(atom_font_glyph(&f, 0x25d0, 0)->face_index != 0);
			atom_font_close(&f);
		}
	} else {
		printf("test_text: no UI font installed; real-font checks skipped\n");
	}

	CHECK_DONE("test_text");
}
