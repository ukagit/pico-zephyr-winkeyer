#include <assert.h>
#include "../src/wk.h"
static bool tune_allowed(void) { return true; }
static unsigned out[64], n, speed, mode;
static void reply(uint8_t b) { out[n++] = b; }
static unsigned current_speed(void) { return speed; }
static void set_speed(unsigned w) { speed=w; }
static void set_mode(bool b) { mode=b; }
static void sync_settings(const struct host *h) { (void)h; }
int main(void)
{
    struct host h={0};
    h.echo=true; host_echo(&h, 32); host_echo(&h, 32); host_echo(&h, 65);
    h.echo=false; host_echo(&h, 66); assert(n==1 && out[0]==65); n=0;
#define put(b) parse_byte(&h,b)
    put('Q'); assert(!h.count);
    put(0);put(4);put(0xa5);assert(out[0]==0xa5);
    put(0);put(2);assert(h.open && out[1]==23);
    put(2);put(18);put(14);put(4);assert(speed==18 && mode && h.echo);
    put(14);put(16);assert(!mode && !h.echo);
    put(21);assert(out[2]==0xc0);
    put('C');put('Q');assert(out[3]==0xc4);
    h.playing=true;
    assert(pop_host(&h)=='C' && pop_host(&h)=='Q');
    put(10);assert(h.abort);
    h.playing=h.abort=false;report(&h,false);assert(out[4]==0xc0);
    for(int i=0;i<97;i++) put('A');
    assert(h.count==96 && h.dropped==1 && h.status==0xc5);
    put(10);assert(!h.count && h.status==0xc0);
    put(5);put(10);put(25);put(255);put(2);put(18);put(7);
    assert(out[n-1]==0x88 && speed==18);
    put(2);put(5);put(7);assert(out[n-1]==0x80 && speed==5);
    put(2);put(60);put(7);assert(out[n-1]==0x99 && speed==60);
    put(5);put(12);put(20);put(0);put(2);put(18);put(7);
    assert(out[n-1]==0x86);
    unsigned char frame[] = {15,196,18,6,50,0,0,10,25,0,0,0,50,50,7,255};
    for (unsigned i=0;i<15;i++) put(frame[i]);
    assert(!h.loads && !h.echo);
    put(frame[15]);
    assert(h.loads==1 && h.echo && mode && speed==18 && h.hz==667);
    assert(!h.mute && h.weight==50 && !h.pot && !h.count);
    put(2);put(21);
    frame[2]=0;
    for (unsigned i=0;i<16;i++) put(frame[i]);
    assert(h.pot && mode && speed==21);
    frame[1]=212;
    for (unsigned i=0;i<16;i++) put(frame[i]);
    assert(!mode && h.loads==3 && speed==21);
    put(7);assert(out[n-1]==0x8b);
    put(3);put(55);assert(h.weight==55);
    put(1);put(5);assert(h.hz==800);
    put(9);put(5);assert(h.mute);
    put(14);put(8);assert(h.swap && !h.echo);
    put(14);put(0x40);assert(h.paddle_echo && !h.echo);
    unsigned start=n; paddle_reply(&h, 68);
    assert(n==start+3 && out[start]==0xc2 && out[start+1]==68 && out[start+2]==0xc0);
    put(14);put(4);paddle_reply(&h,68);assert(n==start+3);
    h.menu=true;put(11);put(1);put(67);assert(!h.tune && !h.count);h.menu=false;
    put(11);put(1);assert(h.tune && out[n-1]==0xc8);
    put('T');assert(!h.count);
    put(11);put(0);assert(!h.tune && out[n-1]==0xc0);
    put(11);put(1);put(10);assert(!h.tune);
    put('E');put(11);put(1);assert(!h.tune);put(10);
    for (unsigned echo=0; echo<=1; ++echo) {
        put(14); put(echo ? 0x40 : 0);
        put('C');put('Q'); h.playing=true;
        set_takeover(&h,true);
        assert(!h.count && !h.playing && out[n-1]==0xc6);
        put('X');put(11);put(1);assert(!h.tune && !h.count);
        unsigned before=n;
        paddle_reply(&h,'E');
        assert(n==before+echo && h.status==0xc6);
        if (echo) assert(out[n-1]=='E');
        set_takeover(&h,false);
        assert(out[n-2]==0xc6 && out[n-1]==0xc0);
        put('A');assert(h.count==1 && h.status==0xc4);put(10);
    }
    set_takeover(&h,true);assert(h.status==0xc2);
    set_takeover(&h,false);assert(h.status==0xc0);
    put('T');set_takeover(&h,true);put(10);
    set_takeover(&h,false);assert(h.status==0xc0);
    put('E');set_takeover(&h,true);put(0);put(3);
    start=n;set_takeover(&h,false);assert(n==start);put(0);put(2);
    put(11);put(1);put(0);put(3);assert(!h.open && !h.tune);

    n=0;
    put(0);put(2);put(1);put(5);put('C');put('Q');
    h.playing=true;
    put(6);put(1);assert(h.paused && h.count==2);
    put(10);assert(!h.paused && !h.need && !h.count && h.abort && h.hz==800);
    h.playing=h.abort=false;report(&h,false);
    put('1');put('2');put('3');put('-');put('.');
    assert(h.count==5 && pop_host(&h)=='1');
    put(6);put(1);put(6);put(0);assert(!h.paused && h.count==4);
    put(0);put(3);
    n=0;h.minimum=10;h.span=25;
    wk_notify_speed(&h,19);assert(!n);
    put(0);put(2);n=0;
    put(2);put(18);assert(!n);
    wk_notify_speed(&h,19);assert(n==1 && out[0]==0x89);
    wk_notify_speed(&h,36);wk_notify_speed(&h,9);assert(n==1);
    put(5);put(10);put(40);put(255);
    wk_notify_speed(&h,50);assert(n==2 && out[1]==0xa8);
    put(2);put(50);put(7);assert(n==3 && out[2]==0xa8);
}
