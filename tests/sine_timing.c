#include <assert.h>
#include "../src/audio.h"
int main(void)
{
    assert(SINE_WORDS*SINE_PWM_NS==1024000U);
    assert(AUDIO_RATE*SINE_REPEAT==HAMLAB_PWM_HZ);
    struct sine_stats s={0};
    uint32_t t=UINT32_MAX-10;
    for(unsigned i=0;i<2930;i++,t+=1024) measure_sine(&s,t);
    assert(s.blocks==2930 && s.max_us==1024 && !s.over1536);
    measure_sine(&s,t+512);
    assert(s.max_us==1536 && !s.over1536);
    measure_sine(&s,t+2560);
    assert(s.max_us==2048 && s.over1536==1);
    for(unsigned ms=0;ms<=10;ms++){
        struct oscillator ref={0},dds={0};
        uint32_t buf[2][SINE_WORDS];
        for(unsigned n=0;n<100;n++){
            bool key=n<27 || (n>=30 && n<80);
            uint32_t step=phase_step(n<50?700:800),edge=edge_step(ms);
            render_sine(buf[n%2],&dds,key,step,edge,1600,2000);
            for(unsigned i=0;i<SINE_BLOCK;i++){
                int x=audio_sample(&ref,key,step,edge,false);
                for(unsigned j=0;j<SINE_REPEAT;j++)
                    assert(buf[n%2][i*SINE_REPEAT+j]==(unsigned)(2000+x*1600/32768));
            }
        }
        assert(!dds.ramp && !dds.phase);
    }
}
