#include <assert.h>
#include "../src/decode.h"
static char letter(const char *s, int u)
{
    struct decoder d={0};
    int now=0;
    for (;*s;s++) {
        now+=(*s=='-' ? 3 : 1)*u;
        add_mark(&d,*s=='-',now,u);
        assert(!decode_due(&d,now+2*u-1));
        now+=u;
    }
    char c=decode_due(&d,now+u);
    assert(!decode_due(&d,now+4*u-1));
    assert(decode_due(&d,now+4*u)==' ');
    assert(!decode_due(&d,now+10*u));
    return c;
}
int main(void)
{
    for(int w=5;w<=60;w++)
        for(const char *p="DL2DBGABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";*p;p++)
            assert(letter(pattern(*p),dit_us(w))==*p);
    assert(letter("-..-.",66667)=='/');
    assert(letter("........",66667)=='?');
    struct decoder d={0};
    add_mark(&d,0,0,10);
    assert(decode_due(&d,20)=='E');
    add_mark(&d,1,60,10);
    assert(decode_due(&d,80)=='T');
    assert(decode_due(&d,110)==' ');
}
