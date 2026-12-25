/* From evdev key codes to characters. The keyboard state, the layouts and
 * Compose are libtam's (tam_kbd.h). This header has the key and modifier
 * names apps use, and the names of keys in shortcuts. No xkbcommon. */
#ifndef ATOM_KEYS_H
#define ATOM_KEYS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <tam_kbd.h>

#include "atom/evdev.h"

enum {
	ATOM_MOD_SHIFT = TAM_KBD_SHIFT,
	ATOM_MOD_ALT = TAM_KBD_ALT,
	ATOM_MOD_CTRL = TAM_KBD_CTRL,
	ATOM_MOD_META = TAM_KBD_META,
	ATOM_MOD_ALTGR = TAM_KBD_ALTGR
};

/* Shift, Ctrl, Alt, Meta or a lock key. */
#define atom_key_is_modifier tam_kbd_is_modifier

/* Canonical XKB name for a key on the US positions in the modifier state.
 * Returns 0 on success, -1 for an unmapped key or a short buffer. */
int atom_kbd_keysym_name(const struct tam_kbd *k, uint32_t code,
	char *out, size_t size);

#endif
