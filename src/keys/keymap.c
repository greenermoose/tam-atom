/* Keyboard state and layout lookup.
 *
 * Characters come from the session's layout: the keymap the compositor
 * sends, read back by libtam-keymap, and its active group. Shortcuts and key
 * names stay on the US positions. Held modifiers are tracked from our own
 * key events; lock states come from the compositor's modifier event (see
 * keys.h). */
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

#define LAYOUT_MAX 16

/* atom_layout tables, filled from libtam-keymap's layouts on first use.
 * US comes first. */
static struct atom_layout layouts[LAYOUT_MAX];
static size_t nlayouts;

static uint32_t table_symbol(tam_keysym_t sym)
{
	switch (sym) {
	case TAM_KEYSYM_Multi_key:       return ATOM_COMPOSE_START;
	case TAM_KEYSYM_dead_acute:      return ATOM_KEY_DEAD_BIT | ATOM_DEAD_ACUTE;
	case TAM_KEYSYM_dead_grave:      return ATOM_KEY_DEAD_BIT | ATOM_DEAD_GRAVE;
	case TAM_KEYSYM_dead_circumflex: return ATOM_KEY_DEAD_BIT | ATOM_DEAD_CIRCUMFLEX;
	case TAM_KEYSYM_dead_tilde:      return ATOM_KEY_DEAD_BIT | ATOM_DEAD_TILDE;
	case TAM_KEYSYM_dead_diaeresis:  return ATOM_KEY_DEAD_BIT | ATOM_DEAD_DIAERESIS;
	case TAM_KEYSYM_dead_cedilla:    return ATOM_KEY_DEAD_BIT | ATOM_DEAD_CEDILLA;
	case TAM_KEYSYM_dead_abovering:  return ATOM_KEY_DEAD_BIT | ATOM_DEAD_RING;
	case TAM_KEYSYM_KP_Divide:       return '/';
	case TAM_KEYSYM_KP_Multiply:     return '*';
	case TAM_KEYSYM_KP_Subtract:     return '-';
	case TAM_KEYSYM_KP_Add:          return '+';
	default: break;
	}
	/* Enter, Tab and the like type no character here. */
	uint32_t cp = tam_keysym_to_utf32(sym);
	return cp < 32 || cp == 127 ? 0 : cp;
}

static void add_layout(const char *name)
{
	struct tam_keymap km;
	const struct tam_keymap_spec spec = { .layouts = name };
	if (nlayouts == LAYOUT_MAX ||
	    tam_keymap_compile(&km, &spec, NULL) != TAM_KEYMAP_OK)
		return;
	struct atom_layout *l = &layouts[nlayouts++];
	l->name = name;
	l->has_altgr = tam_keymap_key_sym_by_level(&km, ATOM_KEY_RIGHTALT, 0, 0) ==
		TAM_KEYSYM_ISO_Level3_Shift;
	for (uint32_t code = 0; code < ATOM_KEY_COUNT; code++)
		for (uint32_t level = 0; level < 4; level++) {
			/* The keypad's operators have no AltGr levels. */
			if (level >= 2 && (code == ATOM_KEY_KPASTERISK ||
			    code == ATOM_KEY_KPMINUS || code == ATOM_KEY_KPPLUS ||
			    code == ATOM_KEY_KPSLASH))
				continue;
			l->map[code][level] = table_symbol(
				tam_keymap_key_sym_by_level(&km, code, 0, level));
		}
}

static void build_layouts(void)
{
	if (nlayouts != 0)
		return;
	add_layout("us");
	for (size_t i = 0; i < tam_keymap_builtin_count(); i++)
		if (strcmp(tam_keymap_builtin_name(i), "us") != 0)
			add_layout(tam_keymap_builtin_name(i));
}

const struct atom_layout *atom_layout_default(void)
{
	build_layouts();
	return &layouts[0];
}

const struct atom_layout *atom_layout_find(const char *name)
{
	if (name == NULL || name[0] == '\0')
		return NULL;
	build_layouts();
	for (size_t i = 0; i < nlayouts; i++) {
		if (strcmp(layouts[i].name, name) == 0)
			return &layouts[i];
	}
	return NULL;
}

size_t atom_layout_count(void)
{
	build_layouts();
	return nlayouts;
}

const struct atom_layout *atom_layout_at(size_t index)
{
	build_layouts();
	return index < nlayouts ? &layouts[index] : NULL;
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
	memset(&k->keymap, 0, sizeof(k->keymap));
	k->group = 0;
	k->serial++;
}

/* The layout of the keymap's active group. */
static void follow_group(struct atom_kbd *k)
{
	const struct atom_layout *l = NULL;
	if (k->keymap.group_count != 0)
		l = atom_layout_find(tam_keymap_group_name(&k->keymap, k->group));
	k->layout = l != NULL ? l : atom_layout_default();
	k->serial++;
}

void atom_kbd_keymap(struct atom_kbd *k, const struct tam_keymap *km)
{
	static const struct tam_keymap none;
	if (km == NULL || km->group_count == 0)
		km = &none;
	if (memcmp(&k->keymap, km, sizeof(*km)) == 0)
		return;
	k->keymap = *km;
	follow_group(k);
}

void atom_kbd_group(struct atom_kbd *k, uint32_t group)
{
	if (k->group == group)
		return;
	k->group = group;
	if (k->keymap.group_count != 0)
		follow_group(k);
}

/* A key that a compose: option turned into the Compose key. */
static bool compose_key(const struct atom_kbd *k, uint32_t code)
{
	uint32_t group = k->group < k->keymap.group_count ? k->group : 0;
	return tam_keymap_key_sym_by_level(&k->keymap, code, group, 0) ==
		TAM_KEYSYM_Multi_key;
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
	/* A Compose key is not a modifier. */
	bool ralt_composes = compose_key(k, ATOM_KEY_RIGHTALT);
	bool has_altgr = k->layout != NULL && k->layout->has_altgr && !ralt_composes;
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
	if (held(k, ATOM_KEY_RIGHTALT) && !ralt_composes)
		m |= has_altgr ? ATOM_MOD_ALTGR : ATOM_MOD_ALT;
	if (held(k, ATOM_KEY_LEFTCTRL) || held(k, ATOM_KEY_RIGHTCTRL))
		m |= ATOM_MOD_CTRL;
	if ((held(k, ATOM_KEY_LEFTMETA) && !compose_key(k, ATOM_KEY_LEFTMETA)) ||
	    (held(k, ATOM_KEY_RIGHTMETA) && !compose_key(k, ATOM_KEY_RIGHTMETA)))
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
	if (compose_key(k, code))
		return ATOM_COMPOSE_START;
	uint32_t cp = keypad_char(k, code);
	return cp ? cp : atom_layout_lookup(k->layout, code, atom_kbd_mods(k), k->caps);
}

/* XKB names for US punctuation.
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

int atom_kbd_keysym_name(const struct atom_kbd *kbd, uint32_t code,
	char *out, size_t size)
{
	if (out == NULL || size == 0)
		return -1;
	/* Names follow the US positions whatever the session layout, so
	 * shortcuts stay where they are. */
	struct atom_kbd us = *kbd;
	us.layout = atom_layout_default();
	memset(&us.keymap, 0, sizeof(us.keymap));
	const struct atom_kbd *k = &us;
	const char *name = keypad_name(k, code);
	unsigned mods = atom_kbd_mods(k);
	if (code == ATOM_KEY_TAB && (mods & ATOM_MOD_SHIFT))
		name = "ISO_Left_Tab";
	if (code == ATOM_KEY_PLAYPAUSE && (mods & ATOM_MOD_SHIFT))
		name = "XF86AudioPause";
	if (code == ATOM_KEY_STOPCD && (mods & ATOM_MOD_SHIFT))
		name = "XF86Eject";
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
