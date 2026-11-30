/* Keyboard state and compiled-in layout lookup.
 *
 * The compositor also sends an XKB keymap, but tam-atom does not read it:
 * the evdev code is the ground truth, and the layout is ours. Held
 * modifiers are tracked from our own key events; lock states come from
 * the compositor's modifier event (see keys.h). */
#include "atom/keys.h"

#include <stdio.h>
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

/* The keypad's digits and point type with Num Lock on (Shift inverts it, as
 * keypad_name below says); the layout tables hold only its operators. */
static uint32_t keypad_char(const struct atom_kbd *k, uint32_t code)
{
	static const char digits[] = "789\0" "456\0" "1230.";
	if (code < ATOM_KEY_KP7 || code > ATOM_KEY_KPDOT)
		return 0;
	bool numeric = k->num != ((atom_kbd_mods(k) & ATOM_MOD_SHIFT) != 0);
	return numeric ? (unsigned char)digits[code - ATOM_KEY_KP7] : 0;
}

uint32_t atom_kbd_char(const struct atom_kbd *k, uint32_t code)
{
	uint32_t cp = keypad_char(k, code);
	return cp ? cp : atom_layout_lookup(k->layout, code, atom_kbd_mods(k), k->caps);
}

/* XKB names for punctuation and non-ASCII characters in our layouts.
 * Canonical spellings checked with xkbcommon's name lookup. */
static const struct {
	uint32_t cp;
	const char *name;
} character_names[] = {
	{0x0020, "space"},
	{0x0021, "exclam"},
	{0x0022, "quotedbl"},
	{0x0023, "numbersign"},
	{0x0024, "dollar"},
	{0x0025, "percent"},
	{0x0026, "ampersand"},
	{0x0027, "apostrophe"},
	{0x0028, "parenleft"},
	{0x0029, "parenright"},
	{0x002a, "asterisk"},
	{0x002b, "plus"},
	{0x002c, "comma"},
	{0x002d, "minus"},
	{0x002e, "period"},
	{0x002f, "slash"},
	{0x003a, "colon"},
	{0x003b, "semicolon"},
	{0x003c, "less"},
	{0x003d, "equal"},
	{0x003e, "greater"},
	{0x003f, "question"},
	{0x0040, "at"},
	{0x005b, "bracketleft"},
	{0x005c, "backslash"},
	{0x005d, "bracketright"},
	{0x005e, "asciicircum"},
	{0x005f, "underscore"},
	{0x0060, "grave"},
	{0x007b, "braceleft"},
	{0x007c, "bar"},
	{0x007d, "braceright"},
	{0x007e, "asciitilde"},
	{0x00a1, "exclamdown"},
	{0x00a2, "cent"},
	{0x00a3, "sterling"},
	{0x00a4, "currency"},
	{0x00a5, "yen"},
	{0x00a6, "brokenbar"},
	{0x00a7, "section"},
	{0x00a8, "diaeresis"},
	{0x00a9, "copyright"},
	{0x00ab, "guillemotleft"},
	{0x00ac, "notsign"},
	{0x00ae, "registered"},
	{0x00b0, "degree"},
	{0x00b2, "twosuperior"},
	{0x00b3, "threesuperior"},
	{0x00b4, "acute"},
	{0x00b5, "mu"},
	{0x00b6, "paragraph"},
	{0x00b9, "onesuperior"},
	{0x00bb, "guillemotright"},
	{0x00bc, "onequarter"},
	{0x00bd, "onehalf"},
	{0x00be, "threequarters"},
	{0x00bf, "questiondown"},
	{0x00c1, "Aacute"},
	{0x00c3, "Atilde"},
	{0x00c4, "Adiaeresis"},
	{0x00c5, "Aring"},
	{0x00c6, "AE"},
	{0x00c7, "Ccedilla"},
	{0x00c9, "Eacute"},
	{0x00cd, "Iacute"},
	{0x00d0, "ETH"},
	{0x00d1, "Ntilde"},
	{0x00d3, "Oacute"},
	{0x00d5, "Otilde"},
	{0x00d6, "Odiaeresis"},
	{0x00d7, "multiply"},
	{0x00d8, "Oslash"},
	{0x00da, "Uacute"},
	{0x00dc, "Udiaeresis"},
	{0x00de, "THORN"},
	{0x00df, "ssharp"},
	{0x00e0, "agrave"},
	{0x00e1, "aacute"},
	{0x00e3, "atilde"},
	{0x00e4, "adiaeresis"},
	{0x00e5, "aring"},
	{0x00e6, "ae"},
	{0x00e7, "ccedilla"},
	{0x00e8, "egrave"},
	{0x00e9, "eacute"},
	{0x00ed, "iacute"},
	{0x00f0, "eth"},
	{0x00f1, "ntilde"},
	{0x00f3, "oacute"},
	{0x00f5, "otilde"},
	{0x00f6, "odiaeresis"},
	{0x00f7, "division"},
	{0x00f8, "oslash"},
	{0x00f9, "ugrave"},
	{0x00fa, "uacute"},
	{0x00fc, "udiaeresis"},
	{0x00fe, "thorn"},
	{0x0152, "OE"},
	{0x0153, "oe"},
	{0x2013, "endash"},
	{0x2014, "emdash"},
	{0x2018, "leftsinglequotemark"},
	{0x2019, "rightsinglequotemark"},
	{0x2026, "ellipsis"},
	{0x20ac, "EuroSign"},
};

static const char *const special_names[] = {
	[ATOM_KEY_ESC] = "Escape", [ATOM_KEY_BACKSPACE] = "BackSpace",
	[ATOM_KEY_TAB] = "Tab", [ATOM_KEY_ENTER] = "Return",
	[ATOM_KEY_HOME] = "Home", [ATOM_KEY_END] = "End",
	[ATOM_KEY_LEFT] = "Left", [ATOM_KEY_RIGHT] = "Right",
	[ATOM_KEY_UP] = "Up", [ATOM_KEY_DOWN] = "Down",
	[ATOM_KEY_PAGEUP] = "Prior", [ATOM_KEY_PAGEDOWN] = "Next",
	[ATOM_KEY_INSERT] = "Insert", [ATOM_KEY_DELETE] = "Delete",
	[ATOM_KEY_SYSRQ] = "Print", [ATOM_KEY_SCROLLLOCK] = "Scroll_Lock",
	[ATOM_KEY_PAUSE] = "Pause", [ATOM_KEY_COMPOSE] = "Menu",
	[ATOM_KEY_LEFTSHIFT] = "Shift_L", [ATOM_KEY_RIGHTSHIFT] = "Shift_R",
	[ATOM_KEY_LEFTCTRL] = "Control_L", [ATOM_KEY_RIGHTCTRL] = "Control_R",
	[ATOM_KEY_LEFTALT] = "Alt_L", [ATOM_KEY_RIGHTALT] = "Alt_R",
	[ATOM_KEY_LEFTMETA] = "Super_L", [ATOM_KEY_RIGHTMETA] = "Super_R",
	[ATOM_KEY_CAPSLOCK] = "Caps_Lock", [ATOM_KEY_NUMLOCK] = "Num_Lock",
	[ATOM_KEY_KPSLASH] = "KP_Divide", [ATOM_KEY_KPASTERISK] = "KP_Multiply",
	[ATOM_KEY_KPMINUS] = "KP_Subtract", [ATOM_KEY_KPPLUS] = "KP_Add",
	[ATOM_KEY_KPENTER] = "KP_Enter",
	[ATOM_KEY_POWER] = "XF86PowerOff",
	[ATOM_KEY_CALC] = "XF86Calculator",
	[ATOM_KEY_EJECTCD] = "XF86Eject",
	[ATOM_KEY_EJECTCLOSECD] = "XF86Eject",
	[ATOM_KEY_PAUSECD] = "XF86AudioPause",
	[ATOM_KEY_PLAYCD] = "XF86AudioPlay",
	[ATOM_KEY_KBDILLUMTOGGLE] = "XF86KbdLightOnOff",
	[ATOM_KEY_KBDILLUMDOWN] = "XF86KbdBrightnessDown",
	[ATOM_KEY_KBDILLUMUP] = "XF86KbdBrightnessUp",
	[ATOM_KEY_TOUCHPAD_TOGGLE] = "XF86TouchpadToggle",
	[ATOM_KEY_TOUCHPAD_ON] = "XF86TouchpadOn",
	[ATOM_KEY_TOUCHPAD_OFF] = "XF86TouchpadOff",
	[ATOM_KEY_MUTE] = "XF86AudioMute",
	[ATOM_KEY_VOLUMEDOWN] = "XF86AudioLowerVolume",
	[ATOM_KEY_VOLUMEUP] = "XF86AudioRaiseVolume",
	[ATOM_KEY_NEXTSONG] = "XF86AudioNext",
	[ATOM_KEY_PLAYPAUSE] = "XF86AudioPlay",
	[ATOM_KEY_PREVIOUSSONG] = "XF86AudioPrev",
	[ATOM_KEY_STOPCD] = "XF86AudioStop",
	[ATOM_KEY_BRIGHTNESSDOWN] = "XF86MonBrightnessDown",
	[ATOM_KEY_BRIGHTNESSUP] = "XF86MonBrightnessUp",
	[ATOM_KEY_MICMUTE] = "XF86AudioMicMute",
};

static const char *keypad_name(const struct atom_kbd *k, uint32_t code)
{
	static const char *const num[] = {
		"KP_7", "KP_8", "KP_9", NULL, "KP_4", "KP_5", "KP_6",
		NULL, "KP_1", "KP_2", "KP_3", "KP_0", "KP_Decimal"
	};
	static const char *const nav[] = {
		"KP_Home", "KP_Up", "KP_Prior", NULL, "KP_Left", "KP_Begin",
		"KP_Right", NULL, "KP_End", "KP_Down", "KP_Next", "KP_Insert",
		"KP_Delete"
	};
	if (code < ATOM_KEY_KP7 || code > ATOM_KEY_KPDOT)
		return NULL;
	bool numeric = k->num != ((atom_kbd_mods(k) & ATOM_MOD_SHIFT) != 0);
	return (numeric ? num : nav)[code - ATOM_KEY_KP7];
}

int atom_kbd_keysym_name(const struct atom_kbd *k, uint32_t code,
	char *out, size_t size)
{
	if (out == NULL || size == 0)
		return -1;
	const char *name = keypad_name(k, code);
	unsigned mods = atom_kbd_mods(k);
	if (code == ATOM_KEY_TAB && (mods & ATOM_MOD_SHIFT))
		name = "ISO_Left_Tab";
	if (code == ATOM_KEY_PLAYPAUSE && (mods & ATOM_MOD_SHIFT))
		name = "XF86AudioPause";
	if (code == ATOM_KEY_STOPCD && (mods & ATOM_MOD_SHIFT))
		name = "XF86Eject";
	if (code == ATOM_KEY_RIGHTALT && k->layout != NULL && k->layout->has_altgr)
		name = "ISO_Level3_Shift";
	if (name == NULL && code < sizeof(special_names) / sizeof(*special_names))
		name = special_names[code];
	char buf[16];
	if (name == NULL) {
		unsigned function = 0;
		if (code >= ATOM_KEY_F1 && code <= ATOM_KEY_F10)
			function = code - ATOM_KEY_F1 + 1;
		else if (code == ATOM_KEY_F11 || code == ATOM_KEY_F12)
			function = code - ATOM_KEY_F11 + 11;
		else if (code >= ATOM_KEY_F13 && code <= ATOM_KEY_F24)
			function = code - ATOM_KEY_F13 + 13;
		uint32_t cp = atom_kbd_char(k, code);
		if (function) {
			snprintf(buf, sizeof(buf), "F%u", function);
			name = buf;
		} else if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') ||
			   (cp >= '0' && cp <= '9')) {
			buf[0] = (char)cp;
			buf[1] = '\0';
			name = buf;
		} else {
			name = atom_dead_key_name(cp);
			for (size_t i = 0; name == NULL &&
			     i < sizeof(character_names) / sizeof(*character_names); i++)
				if (character_names[i].cp == cp)
					name = character_names[i].name;
		}
	}
	if (name == NULL || strlen(name) >= size) {
		out[0] = '\0';
		return -1;
	}
	strcpy(out, name);
	return 0;
}
