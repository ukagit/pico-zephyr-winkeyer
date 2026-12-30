#include <assert.h>
#include "../src/panel.h"
int main(void)
{
    struct button_state b={0};
    assert(!button_event(&b,true,10));
    assert(!button_event(&b,false,20));
    assert(!button_event(&b,true,30));
    assert(!button_event(&b,true,60));
    assert(!button_event(&b,false,140));
    assert(button_event(&b,false,170)==1);
    assert(!button_event(&b,true,300));
    assert(!button_event(&b,true,330));
    assert(!button_event(&b,false,1050));
    assert(button_event(&b,false,1080)==2);
    assert(adjust_wpm(5,-1)==5 && adjust_wpm(60,1)==60);
    assert(adjust_wpm(18,1)==19 && adjust_wpm(18,-1)==17);
    char buf[31]={0};
    for(int i=0;i<32;i++) append_text(buf,'a'+i%26);
    assert(strlen(buf)==30 && buf[0]=='C' && buf[29]=='F');
    append_text(buf,0); assert(!buf[0]);
    unsigned char frame[1024]={0};
    draw_line(frame,"18 WPM  A  700 HZ  WK",1);
    draw_line(frame+768,"DL2DBG 1234567890",2);
    assert(frame[3] && frame[773]);
    uint8_t tail[256]={0}, full[256]={0};
    draw_ticker(tail,"ABCDEFGHIJKLMNOP");
    draw_ticker(full,"1234567890ABCDEFGHIJKLMNOP");
    assert(!memcmp(tail,full,256));
    assert(tail[1] && tail[129] && tail[121] && tail[249]);
    assert(sizeof(glyphs)/5==44);
}
