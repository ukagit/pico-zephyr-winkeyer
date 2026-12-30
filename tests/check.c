#include <assert.h>
#include <string.h>
#include "../src/morse.h"
int main(void) {
    assert(dit_us(18)==66667 && dit_us(60)==20000 && dit_us(5)==240000);
    assert(!strcmp(pattern('?'), "..--..") && !strcmp(pattern('c'), "-.-."));
    assert(!strcmp(pattern('Q'), "--.-") && !strcmp(pattern('2'), "..---"));
    const char *s="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    for (;*s;s++) for(const char *t=s+1;*t;t++) assert(strcmp(pattern(*s),pattern(*t)));
}
