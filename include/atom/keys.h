/* From evdev key codes to characters: our own keyboard state and
 * libtam-keymap's layouts (with AltGr, dead keys, and compose). No xkbcommon.
 * Lifted from tam-last (UPSTREAM.md); its terminal encoders stay there. */
#ifndef ATOM_KEYS_H
#define ATOM_KEYS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <tam_keymap.h>

#include "atom/evdev.h"

enum {
	ATOM_MOD_SHIFT = 1,
	ATOM_MOD_ALT = 2,
	ATOM_MOD_CTRL = 4,
	ATOM_MOD_META = 8,
	ATOM_MOD_ALTGR = 16
};

/* XKB's fixed real-modifier bits, as wl_keyboard.modifiers reports them. */
#define ATOM_XKB_SHIFT (1u << 0)
#define ATOM_XKB_LOCK  (1u << 1)
#define ATOM_XKB_CTRL  (1u << 2)
#define ATOM_XKB_MOD1  (1u << 3)
#define ATOM_XKB_MOD2  (1u << 4)
#define ATOM_XKB_MOD4  (1u << 6)
#define ATOM_XKB_MOD5  (1u << 7)

#define ATOM_KEY_SEQ_MAX 64

/* High bit marks a non-character symbol (dead key or Compose trigger). */
#define ATOM_KEY_DEAD_BIT  0x80000000u
#define ATOM_COMPOSE_START (ATOM_KEY_DEAD_BIT | 0u)

enum atom_dead_key {
	ATOM_DEAD_ACUTE = 1,
	ATOM_DEAD_GRAVE,
	ATOM_DEAD_CIRCUMFLEX,
	ATOM_DEAD_TILDE,
	ATOM_DEAD_DIAERESIS,
	ATOM_DEAD_CEDILLA,
	ATOM_DEAD_RING,
	ATOM_DEAD_COUNT
};

enum atom_key_event {
	ATOM_KEY_PRESS   = 1,
	ATOM_KEY_REPEAT  = 2,
	ATOM_KEY_RELEASE = 3
};

struct atom_layout {
	const char *name;
	bool has_altgr;
	/* Levels: [0]=base, [1]=Shift, [2]=AltGr, [3]=AltGr+Shift. */
	uint32_t map[ATOM_KEY_COUNT][4];
};

enum atom_compose_status {
	ATOM_COMPOSE_IDLE = 0,
	ATOM_COMPOSE_PENDING,
	ATOM_COMPOSE_DONE,
	ATOM_COMPOSE_CANCELLED
};

struct atom_compose {
	struct tam_compose state;
};

struct atom_kbd {
	uint8_t down[ATOM_KEY_COUNT / 8];
	uint32_t depressed;
	bool have_mods;
	bool caps, num;
	const struct atom_layout *layout; /* of the active group */
	struct tam_keymap keymap; /* the session's; no groups: plain US */
	uint32_t group;
	uint32_t serial; /* changes with the layout or group */
};

void atom_kbd_init(struct atom_kbd *k);
void atom_kbd_set_layout(struct atom_kbd *k, const struct atom_layout *layout);
void atom_kbd_key(struct atom_kbd *k, uint32_t code, bool pressed);
/* The session keymap (NULL or empty: US) and its active group, as
 * wl_keyboard reports them. */
void atom_kbd_keymap(struct atom_kbd *k, const struct tam_keymap *km);
void atom_kbd_group(struct atom_kbd *k, uint32_t group);
/* Focus arrives with the keys already held. */
void atom_kbd_enter(struct atom_kbd *k, const uint32_t *codes, size_t n);
void atom_kbd_leave(struct atom_kbd *k);
/* Modifier and lock states from wl_keyboard.modifiers. */
void atom_kbd_modifiers(struct atom_kbd *k, uint32_t depressed, uint32_t locked);
/* Lock states come from the compositor, since they change while another
 * window has the keyboard. */
void atom_kbd_locks(struct atom_kbd *k, uint32_t locked);
/* ATOM_MOD_* from the keys held now. */
unsigned atom_kbd_mods(const struct atom_kbd *k);
bool atom_key_is_modifier(uint32_t code);
/* Canonical XKB name for a key on the US positions in the modifier state.
 * Returns 0 on success, -1 for an unmapped key or a short buffer. */
int atom_kbd_keysym_name(const struct atom_kbd *k, uint32_t code,
	char *out, size_t size);

/* Layout lookup, over libtam-keymap's built-in layouts. */
const struct atom_layout *atom_layout_default(void);
const struct atom_layout *atom_layout_find(const char *name);
size_t atom_layout_count(void);
const struct atom_layout *atom_layout_at(size_t index);

/* Look up the symbol (Unicode codepoint or ATOM_KEY_DEAD_BIT | dead_id, or 0)
 * for an evdev key under mods (Shift, AltGr) and Caps Lock.
 * NULL layout uses the default US layout. */
uint32_t atom_layout_lookup(const struct atom_layout *layout, uint32_t code,
	unsigned mods, bool caps);

/* Name of a dead-key symbol ("dead_acute", ...), or NULL if not a dead key. */
const char *atom_dead_key_name(uint32_t sym);

/* The US layout: the character a key types, or 0 for keys that type
 * none. Caps Lock shifts letters only. */
uint32_t atom_keymap_us(uint32_t code, bool shift, bool caps);

/* Dead-key and Compose sequence state machine. */
void atom_compose_init(struct atom_compose *c);
void atom_compose_reset(struct atom_compose *c);
bool atom_compose_active(const struct atom_compose *c);
enum atom_compose_status atom_compose_feed(struct atom_compose *c, uint32_t sym,
	uint32_t *out_cp);

/* The character or dead-key symbol a key types with the keys held now
 * (Shift, AltGr) and Caps Lock, under k's layout, or 0 for keys that type
 * none (Enter, arrows, function keys). */
uint32_t atom_kbd_char(const struct atom_kbd *k, uint32_t code);

#endif
