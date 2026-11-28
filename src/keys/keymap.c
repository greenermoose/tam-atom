/* Keyboard state and compiled-in layout lookup.
 *
 * The compositor also sends an XKB keymap, but tam-atom does not read it:
 * the evdev code is the ground truth, and the layout is ours. Held
 * modifiers are tracked from our own key events; lock states come from
 * the compositor's modifier event (see keys.h). */
#include "atom/keys.h"

#include <string.h>

static bool is_caps_pair(uint32_t lo, uint32_t hi)
{
	if (lo >= 'a' && lo <= 'z' && hi == lo - 32u)
		return true;
	if (((lo >= 0x00e0u && lo <= 0x00f6u) ||
	     (lo >= 0x00f8u && lo <= 0x00feu)) &&
	    hi == lo - 0x20u)
		return true;
	if (lo == 0x0153u && hi == 0x0152u) /* œ / Œ */
		return true;
	return false;
}

const struct atom_layout *atom_layout_default(void)
{
	return &atom_layouts[0];
}

const struct atom_layout *atom_layout_find(const char *name)
{
	if (name == NULL || name[0] == '\0')
		return NULL;
	for (size_t i = 0; i < atom_layout_count_val; i++) {
		if (strcmp(atom_layouts[i].name, name) == 0)
			return &atom_layouts[i];
	}
	return NULL;
}

size_t atom_layout_count(void)
{
	return atom_layout_count_val;
}

const struct atom_layout *atom_layout_at(size_t index)
{
	if (index >= atom_layout_count_val)
		return NULL;
	return &atom_layouts[index];
}

const char *atom_dead_key_name(uint32_t sym)
{
	if ((sym & ATOM_KEY_DEAD_BIT) == 0)
		return NULL;
	switch (sym & ~ATOM_KEY_DEAD_BIT) {
	case ATOM_DEAD_ACUTE:      return "dead_acute";
	case ATOM_DEAD_GRAVE:      return "dead_grave";
	case ATOM_DEAD_CIRCUMFLEX: return "dead_circumflex";
	case ATOM_DEAD_TILDE:      return "dead_tilde";
	case ATOM_DEAD_DIAERESIS:  return "dead_diaeresis";
	case ATOM_DEAD_CEDILLA:    return "dead_cedilla";
	case ATOM_DEAD_RING:       return "dead_ring";
	default:                 return NULL;
	}
}

void atom_kbd_init(struct atom_kbd *k)
{
	memset(k, 0, sizeof(*k));
	k->layout = atom_layout_default();
}

void atom_kbd_set_layout(struct atom_kbd *k, const struct atom_layout *layout)
{
	k->layout = layout != NULL ? layout : atom_layout_default();
}

void atom_kbd_key(struct atom_kbd *k, uint32_t code, bool pressed)
{
	if (code >= ATOM_KEY_COUNT)
		return;
	if (pressed)
		k->down[code / 8] |= (uint8_t)(1u << (code % 8));
	else
		k->down[code / 8] &= (uint8_t)~(1u << (code % 8));
}

void atom_kbd_enter(struct atom_kbd *k, const uint32_t *codes, size_t n)
{
	memset(k->down, 0, sizeof(k->down));
	k->depressed = 0;
	k->have_mods = false;
	for (size_t i = 0; i < n; i++)
		atom_kbd_key(k, codes[i], true);
}

void atom_kbd_leave(struct atom_kbd *k)
{
	memset(k->down, 0, sizeof(k->down));
	k->depressed = 0;
	k->have_mods = false;
}

void atom_kbd_modifiers(struct atom_kbd *k, uint32_t depressed, uint32_t locked)
{
	k->depressed = depressed;
	k->have_mods = true;
	atom_kbd_locks(k, locked);
}

void atom_kbd_locks(struct atom_kbd *k, uint32_t locked)
{
	k->caps = (locked & ATOM_XKB_LOCK) != 0;
	k->num = (locked & ATOM_XKB_MOD2) != 0;
}

static bool held(const struct atom_kbd *k, uint32_t code)
{
	return (k->down[code / 8] >> (code % 8)) & 1u;
}

unsigned atom_kbd_mods(const struct atom_kbd *k)
{
	unsigned m = 0;
	bool has_altgr = k->layout != NULL && k->layout->has_altgr;
	if (k->have_mods) {
		if (k->depressed & ATOM_XKB_SHIFT)
			m |= ATOM_MOD_SHIFT;
		if (k->depressed & ATOM_XKB_CTRL)
			m |= ATOM_MOD_CTRL;
		if (k->depressed & ATOM_XKB_MOD4)
			m |= ATOM_MOD_META;
		/* Right Alt can stand in for AltGr when the compositor reports Alt.
		 * A held key alone must not override a synthetic modifier mask. */
		if (has_altgr &&
		    ((k->depressed & ATOM_XKB_MOD5) ||
		     ((k->depressed & ATOM_XKB_MOD1) && held(k, ATOM_KEY_RIGHTALT)))) {
			m |= ATOM_MOD_ALTGR;
			if ((k->depressed & ATOM_XKB_MOD1) &&
			    (!held(k, ATOM_KEY_RIGHTALT) || held(k, ATOM_KEY_LEFTALT)))
				m |= ATOM_MOD_ALT;
		} else if (k->depressed & ATOM_XKB_MOD1) {
			m |= ATOM_MOD_ALT;
		}
		return m;
	}
	if (held(k, ATOM_KEY_LEFTSHIFT) || held(k, ATOM_KEY_RIGHTSHIFT))
		m |= ATOM_MOD_SHIFT;
	if (held(k, ATOM_KEY_LEFTALT))
		m |= ATOM_MOD_ALT;
	if (held(k, ATOM_KEY_RIGHTALT))
		m |= has_altgr ? ATOM_MOD_ALTGR : ATOM_MOD_ALT;
	if (held(k, ATOM_KEY_LEFTCTRL) || held(k, ATOM_KEY_RIGHTCTRL))
		m |= ATOM_MOD_CTRL;
	if (held(k, ATOM_KEY_LEFTMETA) || held(k, ATOM_KEY_RIGHTMETA))
		m |= ATOM_MOD_META;
	return m;
}

bool atom_key_is_modifier(uint32_t code)
{
	switch (code) {
	case ATOM_KEY_LEFTSHIFT: case ATOM_KEY_RIGHTSHIFT:
	case ATOM_KEY_LEFTCTRL: case ATOM_KEY_RIGHTCTRL:
	case ATOM_KEY_LEFTALT: case ATOM_KEY_RIGHTALT:
	case ATOM_KEY_LEFTMETA: case ATOM_KEY_RIGHTMETA:
	case ATOM_KEY_CAPSLOCK: case ATOM_KEY_NUMLOCK: case ATOM_KEY_SCROLLLOCK:
		return true;
	default:
		return false;
	}
}

uint32_t atom_layout_lookup(const struct atom_layout *layout, uint32_t code,
	unsigned mods, bool caps)
{
	if (code >= ATOM_KEY_COUNT)
		return 0;
	const struct atom_layout *l = layout != NULL ? layout : atom_layout_default();
	unsigned base = (mods & ATOM_MOD_ALTGR) ? 2u : 0u;
	bool shift = (mods & ATOM_MOD_SHIFT) != 0;
	uint32_t lo = l->map[code][base];
	uint32_t hi = l->map[code][base + 1u];
	if (caps && is_caps_pair(lo, hi))
		shift = !shift;
	return shift ? hi : lo;
}

uint32_t atom_keymap_us(uint32_t code, bool shift, bool caps)
{
	return atom_layout_lookup(atom_layout_default(), code,
		shift ? ATOM_MOD_SHIFT : 0u, caps);
}

uint32_t atom_kbd_char(const struct atom_kbd *k, uint32_t code)
{
	return atom_layout_lookup(k->layout, code, atom_kbd_mods(k), k->caps);
}
