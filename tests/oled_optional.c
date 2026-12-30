#include <assert.h>
#include <stdio.h>
#include <errno.h>
#include "../src/local.h"
#include "../src/panel.h"
#include "../src/bridge.h"
typedef int atomic_t;
#define ATOMIC_INIT(x) (x)
#define atomic_get(x) (*(x))
#define atomic_clear(x) (*(x)=0)
static int atomic_set(int *x,int v){int old=*x;*x=v;return old;}
#define DEVICE_DT_GET(x) NULL
#define K_SEM_DEFINE(a,b,c)
#define K_MSGQ_DEFINE(a,b,c,d)
#define K_THREAD_DEFINE(...)
#define k_msgq_put(a,b,c) ((void)(b))
#define k_msgq_get(a,b,c) (-1)
#define gpio_pin_get_raw(a,b) 1
#define physical_keys() 0
#define k_uptime_get() 0
#define k_msleep(n) ((void)0)
#define device_is_ready(b) 1
#define snprintk snprintf
static int speed=18,mode_b,pitch=700,verbose_code,weighting=50,ratio10=30;
static int notice,tx_enabled,local_tone,save_result,quiet_audio,active,connected,key_line;
static int ready=1,installed,writes,waits,live;
static int selected_volume(void){return 80;}
struct device;
static int i2c_write(const struct device *dev,const uint8_t *data,size_t len,unsigned addr);
static int step(void);
#define k_sem_take(a,b) do { if(step()) return; } while(0)
#include "../src/display.inc"
static int i2c_write(const struct device *dev,const uint8_t *data,size_t len,unsigned addr){
    (void)dev;
    writes++;
    if(!installed || addr!=0x3c) return -EIO;
    if(len==2) live=data[1]==0xaf;
    return 0;
}
static int step(void){
    switch(waits++){
    case 0:assert(!writes && !strcmp(oled_state(),"OFF"));oled_disabled=0;oled_probe=1;break;
    case 1:assert(writes==2 && !strcmp(oled_state(),"ABSENT"));break;
    case 2:assert(writes==2);installed=oled_probe=1;break;
    case 3:assert(live && !strcmp(oled_state(),"ON") && !oled_error);oled_disabled=1;break;
    case 4:assert(!live && !oled_addr && !strcmp(oled_state(),"OFF"));return 1;
    default:assert(0);
    }
    return 0;
}
int main(void){
    oled_disabled=1;
    screen_char('E');
    screen_thread(NULL,NULL,NULL);
    assert(waits==5 && !button_count);
}
