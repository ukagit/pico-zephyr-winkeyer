#include <assert.h>
#include <string.h>
#include "../src/audio.h"
#define atomic_get(x) (*(x))
#define atomic_set(x,y) (*(x)=(y))
#define irq_lock() 0
#define irq_unlock(x) ((void)(x))
#define HAM_REG(x) x
#define sys_write32(v,r) ((r)=(v))
static int quiet_audio,audio_route=OUT_BOTH,gate=1,dma_running,center10=500,CH5_CC=500,CH6_CC=70;
#include "../src/audio_switch.inc"
#include "../src/wk.h"
static bool tune_allowed(void){return true;}
static void reply(uint8_t b){(void)b;}
static unsigned current_speed(void){return 18;}
static void set_speed(unsigned w){(void)w;}
static void set_mode(bool b){(void)b;}
static int muted;
static void sync_settings(const struct host *h){muted=h->mute;}
int main(void){
    apply_quiet(true);
    assert(!gate && !CH5_CC && !CH6_CC && !effective_route());
    struct host h={.open=true,.mute=true};
    muted=1;
    parse_byte(&h,9);parse_byte(&h,2);
    parse_byte(&h,'T');assert(h.count==1 && pop_host(&h)=='T');
    assert(!muted && quiet_audio && !effective_route());
    for(int r=0;r<=3;r++){
        audio_route=r;
        assert(!effective_route() && !idle_level(effective_route(),500));
    }
    audio_route=OUT_BOTH;apply_quiet(false);
    assert(effective_route()==OUT_BOTH && CH5_CC==500);
    dma_running=gate=1;apply_quiet(true);
    assert(!gate && CH5_CC==500);
    assert(idle_level(effective_route(),center10)==0);
}
