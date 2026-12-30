#include <string.h>
#include <assert.h>
#include "../src/monitor.h"
#define CHECK(label, ...) assert(!strcmp(wk_label(&(struct wk_event){__VA_ARGS__}),label))
int main(void)
{
    CHECK("HOST OPEN",.need=1,.byte=2);
    CHECK("REV 23",.tx=1,.byte=23);
    CHECK("ECHO TEST",.tx=3,.byte=0xc0);
    CHECK("WPM",.cmd=2,.need=1,.byte=18);
    CHECK("TEXT",.opened=1,.byte='Q');
    CHECK("STATUS",.opened=1,.byte=21);
    CHECK("READY",.tx=1,.byte=192);
    CHECK("BUSY",.tx=1,.byte=196);
    CHECK("BUSY XOFF",.tx=1,.byte=197);
    CHECK("ADMIN ignored",.need=1,.byte=7);
    CHECK("PINCFG tone",.cmd=15,.need=2,.byte='A');
    CHECK("TIMEOUT missing parameter",.tx=2);
}
