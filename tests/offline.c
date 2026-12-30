#include <assert.h>
#include <string.h>
#include "../src/audio.h"
int main(void)
{
    for(unsigned r=0;r<4;r++) {
        unsigned off=sine_route(r,false),on=sine_route(r,true);
        assert((off&OUT_BUZZ)==(r&OUT_BUZZ));
        assert((on&OUT_BUZZ)==(r&OUT_BUZZ));
        assert(idle_level(off,500)==0);
        assert(idle_level(on,500)==500);
        assert(sine_route(off,true)==on);
    }
    assert(!strcmp(route_name(OUT_OFF),"off"));
}
