#include <assert.h>
#include "../src/panel.h"
int main(void)
{
    uint8_t frame[1024]={0}, empty[128]={0}, expected[512]={0};
    draw_commands64(frame,"CMD X  18 WPM  A");
    for(int p=0;p<8;p++) assert(memcmp(frame+128*p,empty,128));
    memset(frame,0,sizeof(frame));
    draw_text64(frame+512,"0123456789CQ CQ DE DL2DBG K");
    draw_text64(expected,"CQ CQ DE DL2DBG K");
    assert(!memcmp(expected,frame+512,512));
    for(int w=5;w<=60;w++){
        char s[]="00 WPM";
        s[0]='0'+w/10; s[1]='0'+w%10;
        memset(frame,0,sizeof(frame));
        draw_speed64(frame+384,s);
        assert(!memcmp(frame+896,empty,128));
        assert(memcmp(frame+512,empty,128));
    }
}
