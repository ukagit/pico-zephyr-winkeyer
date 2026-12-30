#include <assert.h>
#include "../src/audio.h"
int main(void)
{
    for(unsigned hz=200;hz<=4000;hz++){
        unsigned period=(1000000000U+hz/2)/hz;
        assert(buzz_width(period,0)==0);
        assert(buzz_width(period,100)==(period+1)/2);
        for(unsigned v=1;v<=100;v++)
            assert(buzz_width(period,v)>buzz_width(period,v-1));
        for(unsigned mhz=125;mhz<=150;mhz++){
            uint64_t ticks=(uint64_t)period*mhz/16000;
            assert(ticks>1 && ticks<=65536);
        }
    }
    assert(buzz_width(1428571,100)==714286);
    struct oscillator sine={0};
    for(int i=0;i<3200;i++){
        int sample=audio_sample(&sine,i<3000,phase_step(700),edge_step(5),false);
        assert(sample>=-32767 && sample<=32767);
    }
    assert(!sine.ramp && !sine.phase);
}
