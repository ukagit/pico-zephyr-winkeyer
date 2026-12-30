#include <stdio.h>
#include <assert.h>
#include "../src/panel.h"
#include "../src/audio.h"
#define atomic_get(x) (*(x))
#define snprintk snprintf
static int audio_route=OUT_BUZZ,speed=18,mode_b,tx_enabled,active,key_down;
static int pitch=700,volume_pct=100,sine_pct=30,muted,connected=1,oled_asleep;
#include "../src/bridge.h"
static int key_line,ptt_line,ptt_down,br_armed;
static int quiet_audio;
static const char *oled_state(void){ return "ABSENT"; }
#include "../src/json.inc"
int main(void)
{
    uint8_t f[1024]={0};
    char buf[448];
    for(int i=0;i<4;i++) {
        key_down=i&1;tx_enabled=i>>1;
        draw_key_bar(f,key_down,tx_enabled);
        int pixels=0;
        for(int x=105;x<=126;x++) pixels+=f[x]==255;
        assert(pixels==(key_down?(tx_enabled?22:11):0));
        assert(!f[103] && f[104]==255 && f[127]==255 && !f[128]);
        int n=status_json(buf,sizeof(buf));
        assert(n>0 && (size_t)n<sizeof(buf));
        puts(buf);
    }
}
