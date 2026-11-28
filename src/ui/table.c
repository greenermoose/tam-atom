/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <limits.h>
#include <stdlib.h>

#include "internal.h"

struct track {
	int min, nat, size, position, weight;
};

struct table {
	struct track *tracks[2];
	size_t count[2];
	int spacing[2];
};

struct cell {
	size_t start[2], span[2];
};

/* Leave room for offsets and the enclosing widgets' padding. */
static int bounded(int64_t n)
{
	return n > INT_MAX / 8 ? INT_MAX / 8 : (int)n;
}

static int spacing(atom_widget *w, enum atom_orient axis)
{
	struct table *t = w->priv;
	return t->spacing[axis] < 0 ? atom__metric(w, "spacing") :
		atom__px(w, t->spacing[axis]);
}

static int span_size(const struct track *tracks, size_t first, size_t count,
	int gap)
{
	int64_t size = (int64_t)gap * (int64_t)(count - 1);
	for (size_t i = first; i < first + count; i++)
		size += tracks[i].size;
	return bounded(size);
}

static void satisfy(struct track *tracks, size_t count, int gap,
	int wanted, bool natural)
{
	int64_t have = (int64_t)gap * (int64_t)(count - 1);
	for (size_t i = 0; i < count; i++)
		have += natural ? tracks[i].nat : tracks[i].min;
	if (have >= wanted)
		return;
	int64_t need = wanted - have;
	for (size_t i = 0; i < count; i++) {
		int extra = (int)(need / (int64_t)count + (i < (size_t)(need % (int64_t)count)));
		if (natural)
			tracks[i].nat += extra;
		else
			tracks[i].min += extra;
	}
}

static void measure_tracks(atom_widget *w, enum atom_orient axis, int gap)
{
	struct table *t = w->priv;
	struct track *tracks = t->tracks[axis];
	for (size_t i = 0; i < t->count[axis]; i++)
		tracks[i].min = tracks[i].nat = 0;
	for (int spans = 0; spans < 2; spans++) {
		for (atom_widget *c = w->first; c != NULL; c = c->next) {
			struct cell *cell = c->priv;
			size_t count = cell->span[axis];
			if (!c->visible || c->dead || (count > 1) != (spans != 0))
				continue;
			struct track *first = tracks + cell->start[axis];
			int width = axis == ATOM_VERTICAL ? span_size(t->tracks[0],
				cell->start[0], cell->span[0], spacing(w, ATOM_HORIZONTAL)) : -1;
			int min, nat;
			if (axis == ATOM_VERTICAL && c->align_x != ATOM_FILL) {
				atom__measure(c, ATOM_HORIZONTAL, -1, &min, &nat);
				if (nat < width)
					width = nat;
			}
			atom__measure(c, axis, width, &min, &nat);
			min = bounded(min);
			nat = bounded(nat);
			satisfy(first, count, gap, min, false);
			for (size_t i = 0; i < count; i++)
				if (first[i].nat < first[i].min)
					first[i].nat = first[i].min;
			satisfy(first, count, gap, nat, true);
		}
	}
}

static void totals(const struct table *t, enum atom_orient axis, int gap,
	int *min, int *nat)
{
	size_t count = t->count[axis];
	int64_t lo = (int64_t)gap * (int64_t)(count - 1), hi = lo;
	for (size_t i = 0; i < count; i++) {
		lo += t->tracks[axis][i].min;
		hi += t->tracks[axis][i].nat;
	}
	*min = bounded(lo);
	*nat = bounded(hi);
}

/* Share pixels evenly towards natural sizes, then by expand weight. */
static void fit(struct track *tracks, size_t count, int gap, int available)
{
	int64_t spare = (int64_t)available - (int64_t)gap * (int64_t)(count - 1);
	int max_gap = 0;
	int64_t weight = 0;
	for (size_t i = 0; i < count; i++) {
		int want = tracks[i].nat - tracks[i].min;
		if (want > max_gap)
			max_gap = want;
		weight += tracks[i].weight;
		spare -= tracks[i].min;
		tracks[i].size = tracks[i].min;
	}
	if (spare <= 0)
		return;
	int lo = 0, hi = max_gap;
	while (lo < hi) {
		int cap = lo + (hi - lo + 1) / 2;
		int64_t need = 0;
		for (size_t i = 0; i < count; i++) {
			int want = tracks[i].nat - tracks[i].min;
			need += want < cap ? want : cap;
		}
		if (need <= spare)
			lo = cap;
		else
			hi = cap - 1;
	}
	for (size_t i = 0; i < count; i++) {
		int want = tracks[i].nat - tracks[i].min;
		int give = want < lo ? want : lo;
		tracks[i].size += give;
		spare -= give;
	}
	if (lo < max_gap) {
		for (size_t i = 0; i < count && spare > 0; i++) {
			if (tracks[i].size == tracks[i].nat)
				continue;
			tracks[i].size++;
			spare--;
		}
	} else if (weight > 0) {
		int64_t remaining = spare;
		size_t last = 0;
		for (size_t i = 0; i < count; i++) {
			if (tracks[i].weight == 0)
				continue;
			int extra = (int)(spare * tracks[i].weight / weight);
			tracks[i].size += extra;
			remaining -= extra;
			last = i;
		}
		tracks[last].size += (int)remaining;
	}
}

static void measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	struct table *t = w->priv;
	if (axis == ATOM_VERTICAL) {
		int gap = spacing(w, ATOM_HORIZONTAL);
		measure_tracks(w, ATOM_HORIZONTAL, gap);
		if (for_size < 0)
			totals(t, ATOM_HORIZONTAL, gap, min, &for_size);
		fit(t->tracks[0], t->count[0], gap, for_size);
	}
	int gap = spacing(w, axis);
	measure_tracks(w, axis, gap);
	totals(t, axis, gap, min, nat);
}

static void allocate(atom_widget *w)
{
	struct table *t = w->priv;
	int gaps[] = { spacing(w, ATOM_HORIZONTAL), spacing(w, ATOM_VERTICAL) };
	int sizes[] = { w->geom.w, w->geom.h };
	for (int axis = 0; axis < 2; axis++) {
		struct track *tracks = t->tracks[axis];
		measure_tracks(w, axis, gaps[axis]);
		fit(tracks, t->count[axis], gaps[axis], sizes[axis]);
		int pos = 0;
		for (size_t i = 0; i < t->count[axis]; i++) {
			tracks[i].position = pos;
			pos = bounded((int64_t)pos + tracks[i].size + gaps[axis]);
		}
	}
	for (atom_widget *c = w->first; c != NULL; c = c->next) {
		struct cell *p = c->priv;
		atom__place(c, (struct atom_rect){
			w->geom.x + t->tracks[0][p->start[0]].position,
			w->geom.y + t->tracks[1][p->start[1]].position,
			span_size(t->tracks[0], p->start[0], p->span[0], gaps[0]),
			span_size(t->tracks[1], p->start[1], p->span[1], gaps[1]) });
	}
}

static void destroy(atom_widget *w)
{
	struct table *t = w->priv;
	free(t->tracks[0]);
	free(t->tracks[1]);
}

static const struct atom_class cell_class;

static const struct atom_class table_class = {
	.name = "table", .measure = measure, .allocate = allocate,
	.destroy = destroy, .child_class = &cell_class, .container = true,
};

static void cell_measure(atom_widget *w, enum atom_orient axis, int for_size,
	int *min, int *nat)
{
	atom__box_measure(w, axis, for_size, min, nat, ATOM_VERTICAL, 0, 0);
}

static void cell_allocate(atom_widget *w)
{
	atom__box_allocate(w, ATOM_VERTICAL, 0, 0);
}

static const struct atom_class cell_class = {
	.name = "cell", .measure = cell_measure, .allocate = cell_allocate,
	.container = true,
};

atom_widget *atom_table_add(atom_widget *parent, size_t columns, size_t rows)
{
	if (columns == 0 || rows == 0 || columns > INT_MAX || rows > INT_MAX)
		return NULL;
	struct track *across = calloc(columns, sizeof(*across));
	struct track *down = calloc(rows, sizeof(*down));
	atom_widget *w = NULL;
	if (across != NULL && down != NULL)
		w = atom__new(&table_class, parent, sizeof(struct table));
	if (w == NULL) {
		free(across);
		free(down);
		return NULL;
	}
	struct table *t = w->priv;
	*t = (struct table){ { across, down }, { columns, rows }, { -1, -1 } };
	return w;
}

atom_widget *atom_table_cell_add(atom_widget *w, size_t column, size_t row,
	size_t column_span, size_t row_span)
{
	if (w == NULL || w->cls != &table_class || w->dead)
		return NULL;
	struct table *t = w->priv;
	if (column >= t->count[0] || row >= t->count[1] ||
	    column_span == 0 || column_span > t->count[0] - column ||
	    row_span == 0 || row_span > t->count[1] - row)
		return NULL;
	atom_widget *c = atom__new(&cell_class, w, sizeof(struct cell));
	if (c != NULL)
		*(struct cell *)c->priv = (struct cell){ { column, row }, { column_span, row_span } };
	return c;
}

void atom_table_spacing_set(atom_widget *w, int horizontal, int vertical)
{
	if (w == NULL || w->cls != &table_class || w->dead ||
	    horizontal > INT_MAX / 16 || vertical > INT_MAX / 16)
		return;
	struct table *t = w->priv;
	t->spacing[0] = horizontal;
	t->spacing[1] = vertical;
	atom__relayout(w);
}

void atom_table_column_expand_set(atom_widget *w, size_t column, int weight)
{
	if (w == NULL || w->cls != &table_class || w->dead)
		return;
	struct table *t = w->priv;
	if (column >= t->count[0])
		return;
	t->tracks[0][column].weight = weight > 0 ? weight : 0;
	atom__relayout(w);
}
