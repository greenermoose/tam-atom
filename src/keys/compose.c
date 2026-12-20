/* Dead-key and Compose sequences, matched by libtam-keymap.
 *
 * The rules live in libtam (tam_compose(3)). This file only translates our
 * layout symbols, a Unicode codepoint or ATOM_KEY_DEAD_BIT | id, to keysyms. */
#include "atom/keys.h"

static tam_keysym_t keysym(uint32_t sym)
{
	static const tam_keysym_t dead[ATOM_DEAD_COUNT] = {
		[0] = TAM_KEYSYM_Multi_key, /* ATOM_COMPOSE_START */
		[ATOM_DEAD_ACUTE] = TAM_KEYSYM_dead_acute,
		[ATOM_DEAD_GRAVE] = TAM_KEYSYM_dead_grave,
		[ATOM_DEAD_CIRCUMFLEX] = TAM_KEYSYM_dead_circumflex,
		[ATOM_DEAD_TILDE] = TAM_KEYSYM_dead_tilde,
		[ATOM_DEAD_DIAERESIS] = TAM_KEYSYM_dead_diaeresis,
		[ATOM_DEAD_CEDILLA] = TAM_KEYSYM_dead_cedilla,
		[ATOM_DEAD_RING] = TAM_KEYSYM_dead_abovering,
	};
	if (sym == 0)
		return TAM_KEYSYM_NO_SYMBOL;
	if ((sym & ATOM_KEY_DEAD_BIT) != 0) {
		uint32_t id = sym & ~ATOM_KEY_DEAD_BIT;
		return id < ATOM_DEAD_COUNT ? dead[id] : TAM_KEYSYM_NO_SYMBOL;
	}
	return 0x01000000u | sym; /* the keysym form of any codepoint */
}

void atom_compose_init(struct atom_compose *c)
{
	tam_compose_init(&c->state);
}

void atom_compose_reset(struct atom_compose *c)
{
	tam_compose_reset(&c->state);
}

bool atom_compose_active(const struct atom_compose *c)
{
	return tam_compose_active(&c->state);
}

enum atom_compose_status atom_compose_feed(struct atom_compose *c, uint32_t sym,
	uint32_t *out_cp)
{
	switch (tam_compose_feed(&c->state, keysym(sym), out_cp)) {
	case TAM_COMPOSE_PENDING: return ATOM_COMPOSE_PENDING;
	case TAM_COMPOSE_COMPLETED: return ATOM_COMPOSE_DONE;
	case TAM_COMPOSE_CANCELLED: return ATOM_COMPOSE_CANCELLED;
	case TAM_COMPOSE_IDLE: break;
	}
	return ATOM_COMPOSE_IDLE;
}
