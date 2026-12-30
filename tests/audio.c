#include <assert.h>
#include "../src/audio.h"
int main(void)
{
    for (unsigned ms=0;ms<=10;ms++) {
        struct oscillator o={0};
        unsigned n=ms ? (AUDIO_RATE*ms+500)/1000 : 1;
        for (unsigned i=0;i<2*n;i++) {
            int s=audio_sample(&o,i<n,phase_step(700),edge_step(ms),false);
            assert(s>=-32767 && s<=32767);
            if(i==n-1) assert(o.ramp==65536);
        }
        assert(!o.ramp && !o.phase);
    }
    struct oscillator o={0};
    int prev=0, rises=0;
    for(unsigned i=0;i<AUDIO_RATE;i++) {
        int s=audio_sample(&o,true,phase_step(700),edge_step(5),false);
        if(prev<=0 && s>0) rises++;
        prev=s;
    }
    assert(rises==700);
}
