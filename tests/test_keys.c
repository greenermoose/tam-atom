/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Keyboard state and layouts (lifted from tam-last): the characters keys
 * type with Shift, Caps Lock and AltGr, other layouts, and compose. */
#include <string.h>

#include "check.h"
#include "atom/keys.h"

/* The US layout, row by row: the characters 0.6.10 typed. */
static void test_us_rows(void)
{
	static const struct {
		uint32_t first;
		const char *plain, *shift;
	} rows[] = {
		{ ATOM_KEY_1, "1234567890-=", "!@#$%^&*()_+" },
		{ ATOM_KEY_Q, "qwertyuiop[]", "QWERTYUIOP{}" },
		{ ATOM_KEY_A, "asdfghjkl;'`", "ASDFGHJKL:\"~" },
		{ ATOM_KEY_BACKSLASH, "\\zxcvbnm,./", "|ZXCVBNM<>?" },
	};
	for (size_t r = 0; r < sizeof(rows) / sizeof(*rows); r++)
		for (size_t i = 0; rows[r].plain[i] != '\0'; i++) {
			uint32_t code = rows[r].first + (uint32_t)i;
			CHECK(atom_keymap_us(code, false, false) ==
				(unsigned char)rows[r].plain[i]);
			CHECK(atom_keymap_us(code, true, false) ==
				(unsigned char)rows[r].shift[i]);
		}
	CHECK(atom_keymap_us(ATOM_KEY_SPACE, false, false) == ' ');
}

static struct tam_keymap compile(const char *layouts, const char *options)
{
	struct tam_keymap km;
	const struct tam_keymap_spec spec = { .layouts = layouts,
		.options = options };
	CHECK(tam_keymap_compile(&km, &spec, NULL) == TAM_KEYMAP_OK);
	return km;
}

/* Every key and level of each layout is what libtam-keymap gives. */
static void test_layouts_match_libtam(void)
{
	CHECK(atom_layout_count() == tam_keymap_builtin_count());
	for (size_t i = 0; i < atom_layout_count(); i++) {
		const struct atom_layout *l = atom_layout_at(i);
		struct tam_keymap km = compile(l->name, NULL);
		for (uint32_t code = 0; code < ATOM_KEY_COUNT; code++)
			for (uint32_t level = 0; level < 4; level++) {
				uint32_t cp = tam_keysym_to_utf32(
					tam_keymap_key_sym_by_level(&km, code, 0, level));
				if (cp >= 32 && cp != 127)
					CHECK(l->map[code][level] == cp);
			}
	}
}

static void test_session_keymap(void)
{
	struct atom_kbd k;
	atom_kbd_init(&k);
	struct tam_keymap km = compile("us,de", NULL);
	uint32_t serial = k.serial;
	atom_kbd_keymap(&k, &km);
	CHECK(k.serial != serial);
	CHECK(atom_kbd_char(&k, ATOM_KEY_Y) == 'y');
	serial = k.serial;
	atom_kbd_keymap(&k, &km); /* the same map again changes nothing */
	CHECK(k.serial == serial);
	atom_kbd_group(&k, 1);
	CHECK(k.serial != serial);
	CHECK(atom_kbd_char(&k, ATOM_KEY_Y) == 'z');
	/* Names, and so shortcuts, stay on the US positions. */
	char name[32];
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_Y, name, sizeof(name)) == 0 &&
		strcmp(name, "y") == 0);
	atom_kbd_group(&k, 9); /* out of range: the first group */
	CHECK(atom_kbd_char(&k, ATOM_KEY_Y) == 'y');
	atom_kbd_keymap(&k, NULL);
	CHECK(atom_kbd_char(&k, ATOM_KEY_Y) == 'y');

	/* compose: options make Compose keys, which are not modifiers. */
	CHECK(atom_kbd_char(&k, ATOM_KEY_COMPOSE) == 0);
	km = compile("de", "compose:ralt,compose:menu,compose:lwin");
	atom_kbd_group(&k, 0);
	atom_kbd_keymap(&k, &km);
	CHECK(atom_kbd_char(&k, ATOM_KEY_COMPOSE) == ATOM_COMPOSE_START);
	atom_kbd_key(&k, ATOM_KEY_RIGHTALT, true);
	CHECK(atom_kbd_char(&k, ATOM_KEY_RIGHTALT) == ATOM_COMPOSE_START);
	CHECK(atom_kbd_mods(&k) == 0);
	atom_kbd_key(&k, ATOM_KEY_RIGHTALT, false);
	atom_kbd_key(&k, ATOM_KEY_LEFTMETA, true);
	CHECK(atom_kbd_mods(&k) == 0);
}

int main(void)
{
	struct atom_kbd k;
	atom_kbd_init(&k);
	CHECK(atom_kbd_char(&k, ATOM_KEY_A) == 'a');
	CHECK(atom_kbd_char(&k, ATOM_KEY_1) == '1');
	CHECK(atom_kbd_char(&k, ATOM_KEY_ENTER) == 0);
	CHECK(atom_kbd_char(&k, ATOM_KEY_ESC) == 0);

	/* Shift held as a key (before any modifiers event)... */
	atom_kbd_key(&k, ATOM_KEY_LEFTSHIFT, true);
	CHECK(atom_kbd_mods(&k) == ATOM_MOD_SHIFT);
	CHECK(atom_kbd_char(&k, ATOM_KEY_A) == 'A');
	CHECK(atom_kbd_char(&k, ATOM_KEY_1) == '!');
	atom_kbd_key(&k, ATOM_KEY_LEFTSHIFT, false);
	/* ...and from the compositor's modifier state, which wins. */
	atom_kbd_modifiers(&k, ATOM_XKB_CTRL, 0);
	CHECK(atom_kbd_mods(&k) == ATOM_MOD_CTRL);
	atom_kbd_modifiers(&k, ATOM_XKB_MOD4 | ATOM_XKB_MOD1, 0);
	CHECK(atom_kbd_mods(&k) == (ATOM_MOD_META | ATOM_MOD_ALT));
	/* Caps Lock shifts letters only. */
	atom_kbd_modifiers(&k, 0, ATOM_XKB_LOCK);
	CHECK(atom_kbd_char(&k, ATOM_KEY_A) == 'A');
	CHECK(atom_kbd_char(&k, ATOM_KEY_1) == '1');
	atom_kbd_modifiers(&k, 0, 0);
	/* The keypad types digits with Num Lock, and Shift inverts that. */
	CHECK(atom_kbd_char(&k, ATOM_KEY_KP7) == 0);
	CHECK(atom_kbd_char(&k, ATOM_KEY_KPDOT) == 0);
	CHECK(atom_kbd_char(&k, ATOM_KEY_KPMINUS) == '-');
	atom_kbd_modifiers(&k, 0, ATOM_XKB_MOD2);
	CHECK(atom_kbd_char(&k, ATOM_KEY_KP7) == '7');
	CHECK(atom_kbd_char(&k, ATOM_KEY_KP5) == '5');
	CHECK(atom_kbd_char(&k, ATOM_KEY_KP1) == '1');
	CHECK(atom_kbd_char(&k, ATOM_KEY_KP0) == '0');
	CHECK(atom_kbd_char(&k, ATOM_KEY_KPDOT) == '.');
	CHECK(atom_kbd_char(&k, ATOM_KEY_KPMINUS) == '-');
	CHECK(atom_kbd_char(&k, ATOM_KEY_KPPLUS) == '+');
	atom_kbd_modifiers(&k, ATOM_XKB_SHIFT, ATOM_XKB_MOD2);
	CHECK(atom_kbd_char(&k, ATOM_KEY_KP7) == 0);
	atom_kbd_modifiers(&k, ATOM_XKB_SHIFT, 0);
	CHECK(atom_kbd_char(&k, ATOM_KEY_KP3) == '3');
	atom_kbd_modifiers(&k, 0, 0);
	CHECK(atom_key_is_modifier(ATOM_KEY_LEFTCTRL));
	CHECK(!atom_key_is_modifier(ATOM_KEY_TAB));

	/* Leaving forgets held keys. */
	atom_kbd_leave(&k);
	CHECK(atom_kbd_mods(&k) == 0);

	/* Other compiled-in layouts. */
	CHECK(atom_layout_count() >= 7);
	const struct atom_layout *de = atom_layout_find("de");
	CHECK(de != NULL);
	if (de != NULL) {
		atom_kbd_set_layout(&k, de);
		CHECK(atom_kbd_char(&k, ATOM_KEY_Y) == 'z');
		CHECK(atom_kbd_char(&k, ATOM_KEY_Z) == 'y');
	}
	CHECK(atom_layout_find("no-such-layout") == NULL);

	atom_kbd_init(&k);
	char name[32];
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_A, name, sizeof(name)) == 0 &&
		strcmp(name, "a") == 0);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_PAGEUP, name, sizeof(name)) == 0 &&
		strcmp(name, "Prior") == 0);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_KP7, name, sizeof(name)) == 0 &&
		strcmp(name, "KP_Home") == 0);
	atom_kbd_modifiers(&k, 0, ATOM_XKB_MOD2);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_KP7, name, sizeof(name)) == 0 &&
		strcmp(name, "KP_7") == 0);
	atom_kbd_modifiers(&k, ATOM_XKB_SHIFT, 0);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_1, name, sizeof(name)) == 0 &&
		strcmp(name, "exclam") == 0);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_TAB, name, sizeof(name)) == 0 &&
		strcmp(name, "ISO_Left_Tab") == 0);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_F24, name, sizeof(name)) == 0 &&
		strcmp(name, "F24") == 0);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_VOLUMEUP, name, sizeof(name)) == 0 &&
		strcmp(name, "XF86AudioRaiseVolume") == 0);
	CHECK(atom_kbd_keysym_name(&k, UINT32_MAX, name, sizeof(name)) == -1 &&
		name[0] == '\0');
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_VOLUMEUP, name, 4) == -1 &&
		name[0] == '\0');

	test_us_rows();
	test_layouts_match_libtam();
	test_session_keymap();

	/* Compose: a dead key then a letter. */
	struct atom_compose c;
	atom_compose_init(&c);
	uint32_t out = 0;
	CHECK(atom_compose_feed(&c, ATOM_KEY_DEAD_BIT | ATOM_DEAD_ACUTE, &out) ==
		ATOM_COMPOSE_PENDING);
	CHECK(atom_compose_feed(&c, 'e', &out) == ATOM_COMPOSE_DONE);
	CHECK(out == 0xe9);

	CHECK_DONE("test_keys");
}
