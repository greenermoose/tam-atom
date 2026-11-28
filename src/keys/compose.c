/* Dead-key and Compose sequence state machine.
 *
 * Uses the compiled-in atom_compose_rules[] table generated from
 * layouts/compose. Both dead keys (starting with ATOM_KEY_DEAD_BIT | id)
 * and Compose sequences (starting with ATOM_COMPOSE_START) share this
 * single prefix-matching state machine. */
#include "atom/keys.h"

#include <string.h>

void atom_compose_init(struct atom_compose *c)
{
	memset(c, 0, sizeof(*c));
}

void atom_compose_reset(struct atom_compose *c)
{
	c->len = 0;
	c->active = false;
}

bool atom_compose_active(const struct atom_compose *c)
{
	return c->active;
}

static bool rule_matches_prefix(const struct atom_compose_rule *r,
	const uint32_t *seq, uint8_t len)
{
	if (r->len < len)
		return false;
	for (uint8_t i = 0; i < len; i++) {
		if (r->seq[i] != seq[i])
			return false;
	}
	return true;
}

enum atom_compose_status atom_compose_feed(struct atom_compose *c, uint32_t sym,
	uint32_t *out_cp)
{
	if (out_cp != NULL)
		*out_cp = 0;
	if (sym == 0)
		return c->active ? ATOM_COMPOSE_PENDING : ATOM_COMPOSE_IDLE;

	if (!c->active) {
		if ((sym & ATOM_KEY_DEAD_BIT) == 0)
			return ATOM_COMPOSE_IDLE;
		c->seq[0] = sym;
		c->len = 1;
		c->active = true;
		return ATOM_COMPOSE_PENDING;
	}

	/* Pressing Compose again restarts a fresh Compose sequence. */
	if (sym == ATOM_COMPOSE_START) {
		c->seq[0] = ATOM_COMPOSE_START;
		c->len = 1;
		c->active = true;
		return ATOM_COMPOSE_PENDING;
	}

	if (c->len >= ATOM_COMPOSE_MAX) {
		atom_compose_reset(c);
		return ATOM_COMPOSE_CANCELLED;
	}

	c->seq[c->len++] = sym;

	bool has_prefix = false;
	for (size_t i = 0; i < atom_compose_rule_count_val; i++) {
		const struct atom_compose_rule *r = &atom_compose_rules[i];
		if (!rule_matches_prefix(r, c->seq, c->len))
			continue;
		if (r->len == c->len) {
			if (out_cp != NULL)
				*out_cp = r->result;
			atom_compose_reset(c);
			return ATOM_COMPOSE_DONE;
		}
		has_prefix = true;
	}

	if (has_prefix)
		return ATOM_COMPOSE_PENDING;

	atom_compose_reset(c);
	return ATOM_COMPOSE_CANCELLED;
}
