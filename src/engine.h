#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "paddle.h"

struct timing {
    int64_t end;
    unsigned remainder;
};

/* Carry fractional ticks forward. Reset remainder when changing speed. */
static inline void advance_units(struct timing *t, unsigned units, unsigned wpm,
                                 unsigned ticks_per_sec)
{
    unsigned numerator = 6U * ticks_per_sec * units + t->remainder;
    t->end += numerator / (5U * wpm);
    t->remainder = numerator % (5U * wpm);
}

struct memory {
    unsigned mark;
    bool mode_b, pending, squeezed;
};

static inline void sample_contact(struct memory *m, unsigned k)
{
    unsigned opposite = m->mark ^ (DIT | DAH);
    if (k == (DIT | DAH)) {
        m->squeezed = true;
        if (m->mode_b) m->pending = true;
    } else if (k == opposite && !m->squeezed) {
        m->pending = true;
    } else if (!k) {
        m->squeezed = false;
    }
}

static inline unsigned following(const struct memory *m, unsigned k)
{
    if (m->pending) return m->mark ^ (DIT | DAH);
    return next_mark(k, m->mark);
}

/* Only move the falling edge. The next leading edge stays on the grid. */
static inline int weight_ticks(int weight, int wpm, int rate)
{
    return (weight - 50) * 6 * rate / (250 * wpm);
}
