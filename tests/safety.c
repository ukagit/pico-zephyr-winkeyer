#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <errno.h>
typedef int atomic_t;
#define atomic_get(x) (*(x))
#define atomic_clear(x) (*(x)=0)
#define atomic_inc(x) (++*(x))
static int atomic_set(int *x,int v){int old=*x;*x=v;return old;}
#define KEY_PIN 15
#define PTT_PIN 16
#define GPIO_OUTPUT_LOW 0
#define GPIO_INPUT 1
#define WDT_FLAG_RESET_SOC 2
#define SYS_INIT(a,b,c)
#define irq_lock() 0
#define irq_unlock(l) ((void)(l))
#define k_sem_give(x) ((void)0)
static int shell_letter,cmd_result;
struct device {int n;};
static const struct device dev={0};
#define DEVICE_DT_GET(x) (&dev)
#define device_is_ready(x) ((x)!=0)
#define pins (&dev)
struct wdt_timeout_cfg {struct {int min,max;} window;int flags;};
static int level[25],fail,feeds;
static uint32_t fake_now;
#define gpio_pin_get_raw(p,n) level[n]
#define gpio_pin_set_raw(p,n,v) (level[n]=(v))
#define gpio_pin_configure(p,n,f) ((f)?0:(level[n]=0))
#define k_uptime_get_32() fake_now
static int wdt_install_timeout(const struct device *d,const struct wdt_timeout_cfg *c){
    assert(d && c->window.max==2000 && !c->window.min && c->flags==2);
    return 0;
}
#define wdt_setup(d,o) (fail)
#define wdt_feed(d,c) (feeds++,fail)
static int training,tx_enabled,ready,ptt_down,br_valid_usb,br_lost,cancel,br_armed;
static int local_wpm,connected,first_contact,break_active,weighting,pitch,muted,swapped;
static struct decoder{int len;} decoder;
static struct host{int menu,minimum,span,weight,hz,mute,swap,count,tune,open,need,playing;} host;
#define sync_settings(x) ((void)0)
#include "../src/safety.inc"
int main(void){
    level[15]=level[16]=level[24]=1;
    assert(!outputs_init() && !level[15] && !level[16]);
    fail=-EIO;assert(safety_start()==-EIO);
    ready=1;toggle_tx();assert(!tx_enabled);
    fail=0;ready=0;assert(!safety_start());toggle_tx();assert(!tx_enabled);
    ready=1;fake_now=99;assert(!safety_poll() && !feeds);
    fake_now=100;assert(!safety_poll() && feeds==1);
    training=1;
    toggle_tx();assert(!tx_enabled);
    tx_enabled=1;
    safe_drive(15,true);safe_drive(16,true);
    assert(!level[15] && !level[16] && !ptt_down);
    tx_enabled=training=0;
    for(int i=0;i<3;i++){
        toggle_tx();safe_drive(15,true);safe_drive(16,true);
        assert(level[15] && level[16]);
        host.count=host.tune=host.open=host.need=1;
        br_valid_usb=br_armed=1;shell_letter='I';
        if(i==0){
            hamlab_usb_lost();
            assert(!level[15] && !level[16]);
            toggle_tx();safe_drive(15,true);safe_drive(16,true);
        } else if(i==1) level[24]=0;
        else {fail=-EIO;fake_now+=100;}
        assert(safety_poll());
        assert(!tx_enabled && !level[15] && !level[16] && !ptt_down);
        assert(cancel && !br_valid_usb && !br_armed && br_lost);
        assert(!host.count && !host.open && !host.need && !host.tune && !shell_letter);
        assert(!safety_poll());
    }
    assert(!wdt_ok && safety_events==3);
}
