#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "morse.h"

struct decoder {
    char code[7];
    unsigned len;
    int64_t end, unit;
    bool space;
};

static inline void add_mark(struct decoder *d, bool dash, int64_t end, int64_t unit)
{
    if (d->len < 6) d->code[d->len++] = dash ? '-' : '.';
    else d->len = 7; /* one unknown until the next boundary */
    d->end = end;
    d->unit = unit;
    d->space = false;
}

static inline char decode_letter(const struct decoder *d)
{
    if (d->len > 6) return '?';
    for (const char *p = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"; *p; ++p)
        if (!strcmp(pattern(*p), d->code)) return *p;
    static const char *const extra[] = {"-..-.", ".-.-.-", "--..--", "-...-", ".-.-.", "..--.."};
    for (unsigned i=0; i<6; i++)
        if (!strcmp(extra[i], d->code)) return "/.,=+?"[i];
    return '?';
}

static inline char decode_due(struct decoder *d, int64_t now)
{
    if (d->len && now - d->end >= 2*d->unit) {
        char c = decode_letter(d);
        memset(d->code, 0, sizeof(d->code));
        d->len = 0;
        d->space = true;
        return c;
    }
    if (d->space && now - d->end >= 5*d->unit) {
        d->space = false;
        return ' ';
    }
    return 0;
}
