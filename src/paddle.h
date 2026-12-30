#pragma once
enum { DIT = 1, DAH = 2 };
static inline unsigned next_mark(unsigned keys, unsigned last)
{
    if (keys == (DIT | DAH)) return last == DIT ? DAH : DIT;
    return keys;
}
