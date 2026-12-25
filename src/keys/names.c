/* Canonical key names for shortcuts. What a key types, and which keys and
 * modifiers are held, is libtam's tam_kbd (tam_kbd(3)). */
#include "atom/keys.h"

#include <stdio.h>
#include <string.h>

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

static const char *keypad_name(const struct tam_kbd *k, uint32_t code)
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
	bool numeric = k->num != ((tam_kbd_mods(k) & ATOM_MOD_SHIFT) != 0);
	return (numeric ? num : nav)[code - ATOM_KEY_KP7];
}

int atom_kbd_keysym_name(const struct tam_kbd *kbd, uint32_t code,
	char *out, size_t size)
{
	if (out == NULL || size == 0)
		return -1;
	/* Names follow the US positions whatever the session layout, so
	 * shortcuts stay where they are. */
	struct tam_kbd us = *kbd;
	us.layout = tam_kbd_layout_default();
	memset(&us.keymap, 0, sizeof(us.keymap));
	const struct tam_kbd *k = &us;
	const char *name = keypad_name(k, code);
	unsigned mods = tam_kbd_mods(k);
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
		uint32_t cp = tam_kbd_char(k, code);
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
