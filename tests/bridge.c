#include <assert.h>
#include "../src/bridge.h"
int main(void)
{
    assert(line_id("dtr",true)==BR_DTR && line_id("rts",false)==BR_RTS);
    assert(line_id("off",false)==0 && line_id("off",true)==-1);
    assert(!br_valid(0,1) && !br_valid(2,2) && !br_valid(1,1));
    for(int key=1;key<=2;key++) {
        int ptt=3-key;
        struct br_guard g={0};
#define tick(ms,bits,tx) br_step(&g,ms,key,ptt,bits,tx,true)
        tick(0,3,1);tick(500,3,1);assert(!g.armed && !g.down && !g.ptt);
        tick(501,0,1);tick(600,0,1);assert(!g.armed);
        tick(601,0,1);assert(g.armed);
        tick(620,ptt,1);assert(!g.down && g.ptt);
        tick(640,3,1);assert(g.down && g.ptt);
        tick(700,key,1);assert(g.down && !g.ptt);
        tick(701,3,0);assert(!g.armed && !g.down && !g.ptt);
        tick(800,0,0);tick(900,0,0);tick(950,3,0);assert(g.down && !g.ptt);
        tick(970,3,1);assert(!g.armed && !g.down && !g.ptt);
        tick(980,0,1);tick(1080,0,1);tick(1100,3,1);
        br_step(&g,1200,key,ptt,3,1,false);assert(!g.armed && !g.down && !g.ptt);
        tick(1300,0,1);tick(1400,0,1);tick(1450,key,1);
        assert(!tick(6450,key,1) && !g.down && !g.armed);
        tick(7000,0,1);tick(7100,0,1);tick(7150,ptt,1);
        assert(!tick(67150,ptt,1) && !g.ptt);
        tick(UINT32_MAX-50,0,1);tick(49,0,1);assert(g.armed);
#undef tick
    }
}
