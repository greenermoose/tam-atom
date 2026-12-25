/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The keyboard as the widgets use it: what the US layout types, the session
 * keymap, modifiers, and key names. libtam tests the rest (test_kbd.c). */
#include <string.h>

#include "check.h"
#include "atom/keys.h"

static uint32_t us_char(uint32_t code, bool shift, bool caps)
{
	return tam_kbd_layout_lookup(NULL, code, shift ? TAM_KBD_SHIFT : 0u, caps);
}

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
			CHECK(us_char(code, false, false) ==
				(unsigned char)rows[r].plain[i]);
			CHECK(us_char(code, true, false) ==
				(unsigned char)rows[r].shift[i]);
		}
	CHECK(us_char(ATOM_KEY_SPACE, false, false) == ' ');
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
	CHECK(tam_kbd_layout_count() == tam_keymap_builtin_count());
	for (size_t i = 0; i < tam_kbd_layout_count(); i++) {
		const struct tam_kbd_layout *l = tam_kbd_layout_at(i);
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
	struct tam_kbd k;
	tam_kbd_init(&k);
	struct tam_keymap km = compile("us,de", NULL);
	uint32_t serial = k.serial;
	tam_kbd_keymap(&k, &km);
	CHECK(k.serial != serial);
	CHECK(tam_kbd_char(&k, ATOM_KEY_Y) == 'y');
	serial = k.serial;
	tam_kbd_keymap(&k, &km); /* the same map again changes nothing */
	CHECK(k.serial == serial);
	tam_kbd_group(&k, 1);
	CHECK(k.serial != serial);
	CHECK(tam_kbd_char(&k, ATOM_KEY_Y) == 'z');
	/* Names, and so shortcuts, stay on the US positions. */
	char name[32];
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_Y, name, sizeof(name)) == 0 &&
		strcmp(name, "y") == 0);
	tam_kbd_group(&k, 9); /* out of range: the first group */
	CHECK(tam_kbd_char(&k, ATOM_KEY_Y) == 'y');
	tam_kbd_keymap(&k, NULL);
	CHECK(tam_kbd_char(&k, ATOM_KEY_Y) == 'y');

	/* compose: options make Compose keys, which are not modifiers. */
	CHECK(tam_kbd_char(&k, ATOM_KEY_COMPOSE) == 0);
	km = compile("de", "compose:ralt,compose:menu,compose:lwin");
	tam_kbd_group(&k, 0);
	tam_kbd_keymap(&k, &km);
	CHECK(tam_kbd_char(&k, ATOM_KEY_COMPOSE) == TAM_KBD_COMPOSE);
	tam_kbd_key(&k, ATOM_KEY_RIGHTALT, true);
	CHECK(tam_kbd_char(&k, ATOM_KEY_RIGHTALT) == TAM_KBD_COMPOSE);
	CHECK(tam_kbd_mods(&k) == 0);
	tam_kbd_key(&k, ATOM_KEY_RIGHTALT, false);
	tam_kbd_key(&k, ATOM_KEY_LEFTMETA, true);
	CHECK(tam_kbd_mods(&k) == 0);
}

int main(void)
{
	struct tam_kbd k;
	tam_kbd_init(&k);
	CHECK(tam_kbd_char(&k, ATOM_KEY_A) == 'a');
	CHECK(tam_kbd_char(&k, ATOM_KEY_1) == '1');
	CHECK(tam_kbd_char(&k, ATOM_KEY_ENTER) == 0);
	CHECK(tam_kbd_char(&k, ATOM_KEY_ESC) == 0);

	/* Shift held as a key (before any modifiers event)... */
	tam_kbd_key(&k, ATOM_KEY_LEFTSHIFT, true);
	CHECK(tam_kbd_mods(&k) == ATOM_MOD_SHIFT);
	CHECK(tam_kbd_char(&k, ATOM_KEY_A) == 'A');
	CHECK(tam_kbd_char(&k, ATOM_KEY_1) == '!');
	tam_kbd_key(&k, ATOM_KEY_LEFTSHIFT, false);
	/* ...and from the compositor's modifier state, which wins. */
	tam_kbd_modifiers(&k, TAM_KEYMAP_MOD_CTRL, 0);
	CHECK(tam_kbd_mods(&k) == ATOM_MOD_CTRL);
	tam_kbd_modifiers(&k, TAM_KEYMAP_MOD_MOD4 | TAM_KEYMAP_MOD_MOD1, 0);
	CHECK(tam_kbd_mods(&k) == (ATOM_MOD_META | ATOM_MOD_ALT));
	/* Caps Lock shifts letters only. */
	tam_kbd_modifiers(&k, 0, TAM_KEYMAP_MOD_LOCK);
	CHECK(tam_kbd_char(&k, ATOM_KEY_A) == 'A');
	CHECK(tam_kbd_char(&k, ATOM_KEY_1) == '1');
	tam_kbd_modifiers(&k, 0, 0);
	/* The keypad types digits with Num Lock, and Shift inverts that. */
	CHECK(tam_kbd_char(&k, ATOM_KEY_KP7) == 0);
	CHECK(tam_kbd_char(&k, ATOM_KEY_KPDOT) == 0);
	CHECK(tam_kbd_char(&k, ATOM_KEY_KPMINUS) == '-');
	tam_kbd_modifiers(&k, 0, TAM_KEYMAP_MOD_MOD2);
	CHECK(tam_kbd_char(&k, ATOM_KEY_KP7) == '7');
	CHECK(tam_kbd_char(&k, ATOM_KEY_KP5) == '5');
	CHECK(tam_kbd_char(&k, ATOM_KEY_KP1) == '1');
	CHECK(tam_kbd_char(&k, ATOM_KEY_KP0) == '0');
	CHECK(tam_kbd_char(&k, ATOM_KEY_KPDOT) == '.');
	CHECK(tam_kbd_char(&k, ATOM_KEY_KPMINUS) == '-');
	CHECK(tam_kbd_char(&k, ATOM_KEY_KPPLUS) == '+');
	tam_kbd_modifiers(&k, TAM_KEYMAP_MOD_SHIFT, TAM_KEYMAP_MOD_MOD2);
	CHECK(tam_kbd_char(&k, ATOM_KEY_KP7) == 0);
	tam_kbd_modifiers(&k, TAM_KEYMAP_MOD_SHIFT, 0);
	CHECK(tam_kbd_char(&k, ATOM_KEY_KP3) == '3');
	tam_kbd_modifiers(&k, 0, 0);
	CHECK(tam_kbd_is_modifier(ATOM_KEY_LEFTCTRL));
	CHECK(!tam_kbd_is_modifier(ATOM_KEY_TAB));

	/* Leaving forgets held keys. */
	tam_kbd_leave(&k);
	CHECK(tam_kbd_mods(&k) == 0);

	/* Other compiled-in layouts. */
	CHECK(tam_kbd_layout_count() >= 7);
	const struct tam_kbd_layout *de = tam_kbd_layout_find("de");
	CHECK(de != NULL);
	if (de != NULL) {
		tam_kbd_set_layout(&k, de);
		CHECK(tam_kbd_char(&k, ATOM_KEY_Y) == 'z');
		CHECK(tam_kbd_char(&k, ATOM_KEY_Z) == 'y');
	}
	CHECK(tam_kbd_layout_find("no-such-layout") == NULL);

	tam_kbd_init(&k);
	char name[32];
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_A, name, sizeof(name)) == 0 &&
		strcmp(name, "a") == 0);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_PAGEUP, name, sizeof(name)) == 0 &&
		strcmp(name, "Prior") == 0);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_KP7, name, sizeof(name)) == 0 &&
		strcmp(name, "KP_Home") == 0);
	tam_kbd_modifiers(&k, 0, TAM_KEYMAP_MOD_MOD2);
	CHECK(atom_kbd_keysym_name(&k, ATOM_KEY_KP7, name, sizeof(name)) == 0 &&
		strcmp(name, "KP_7") == 0);
	tam_kbd_modifiers(&k, TAM_KEYMAP_MOD_SHIFT, 0);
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
	struct tam_compose c;
	tam_compose_init(&c);
	uint32_t out = 0;
	CHECK(tam_kbd_compose_feed(&c, TAM_KBD_DEAD_BIT | TAM_KBD_DEAD_ACUTE, &out) ==
		TAM_COMPOSE_PENDING);
	CHECK(tam_kbd_compose_feed(&c, 'e', &out) == TAM_COMPOSE_COMPLETED);
	CHECK(out == 0xe9);

	CHECK_DONE("test_keys");
}
