#include <assert.h>
#include <errno.h>
#include "../src/bridge.h"
static int br_lost,br_valid_usb,br_lines,br_armed,br_timeouts,ptt_down,key_down;
static int tx_enabled,active,notice,connected,local_wpm,weighting,pitch,muted,swapped;
static int key_line,ptt_line,cancel,shell_letter,wait_release,paddle,inputs,mode;
static int pin16,pin15,saw_pair;
static unsigned now;
static struct host {int menu,count,tune,minimum,span,weight,hz,mute,swap;} host;
static struct decoder {int len;} decoder;
#define atomic_get(x) (*(x))
#define atomic_clear(x) (*(x)=0)
#define atomic_inc(x) (++*(x))
#define atomic_cas(p,a,b) (*(p)==(a)?(*(p)=(b),1):0)
static int atomic_set(int *x,int v){int old=*x;*x=v;return old;}
#define gpio_pin_set_raw(p,n,x) (pin16=(x))
#define gpio_pin_get_raw(p,n) 1
#define keys() paddle
#define sync_settings(h) ((void)0)
#define UART_LINE_CTRL_DTR 1
#define UART_LINE_CTRL_RTS 2
#define uart_line_ctrl_get(w,l,v) (*(v)=!!(inputs&(l)),0)
#define k_uptime_get_32() now
#define k_msleep(n) (now+=(n))
static void key_output(bool x){
    key_down=x;pin15=x && tx_enabled;
    if(pin15 && pin16) saw_pair=1;
}
static void service_usb(void){
    if(mode==1) paddle=1;
    else if(mode==2){br_lost=1;br_valid_usb=0;}
    else inputs=0;
}
#define safe_drive(pin,x) (pin16=ptt_down=(x))
#include "../src/bridge.inc"
int main(void){
    for(mode=0;mode<3;mode++){
        paddle=inputs=saw_pair=0;
        assert(!bridge_configure(1,2) && !tx_enabled);
        tx_enabled=br_valid_usb=1;
        bridge_poll();now+=100;bridge_poll();assert(br_armed);
        inputs=3;bridge_poll();
        assert(saw_pair && !pin16 && !pin15 && !active);
        assert(tx_enabled==(mode!=2));
        if(mode) assert(!br_armed);
    }
}
