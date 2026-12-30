#include <assert.h>
#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include "../src/local.h"
#include "../src/panel.h"
#include "../src/paddle.h"
#include "../src/audio.h"
#include "../src/decode.h"
#define atomic_get(x) (*(x))
#define atomic_set(x,y) (*(x)=(y))
#define atomic_clear(x) (*(x)=0)
#define atomic_inc(x) (++*(x))
#define snprintk snprintf
static int speed=18,mode_b,pitch=700,muted,verbose_code,weighting=50,ratio10=30;
static int swapped,audio_route=OUT_BUZZ,volume_pct=70,sine_pct=30,edge_ms=5;
static int menu_page,notice,notice_start,cmd_char,tx_enabled,local_tone,save_result;
static int button_count,cancel,active,contact,output,cleared;
static struct decoder decoder;
static struct { int menu,hz,mute,weight,swap,tune,count; } host;
static int64_t fake_now;
#define k_uptime_get() fake_now
#define k_uptime_get_32() ((uint32_t)fake_now)
#define k_msleep(x) (fake_now+=(x))
#define current_speed() speed
#define set_local_speed(x) (speed=(x))
#define set_speed(x) (speed=(x))
#define set_mode(x) (mode_b=(x))
#define keys() contact
static int released=1;
#define gpio_pin_get_raw(x,y) released
#define service_usb() ((void)0)
#define key_output(x) (output=(x))
#define screen_char(x) (cleared=!(x))
#define DT_HAS_CHOSEN(x) 1
#define DEVICE_DT_GET(x) NULL
#define DT_REG_SIZE(x) 0x200000
#define device_is_ready(x) ((x)==NULL)
#define __aligned(x) __attribute__((aligned(x)))
static unsigned char flash[8192];
#define flash_read(d,a,b,n) (memcpy(b,flash+((a)-SAVE_BASE),n),0)
#define flash_write(d,a,b,n) (memcpy(flash+((a)-SAVE_BASE),b,n),0)
#define flash_erase(d,a,n) (memset(flash+((a)-SAVE_BASE),255,n),0)
static int quiet_audio,oled_disabled;
static void apply_quiet(bool off){quiet_audio=off;}
#include "../src/save.inc"
#include "../src/values.inc"
static void toggle_tx(void){tx_enabled=!tx_enabled;}
#include "../src/commands.inc"
static void cmd(char c) { change_page(COMMAND_PAGE);menu_letter(c); }
static void press(int ms)
{
    released=0;panel_poll();fake_now+=26;panel_poll();
    fake_now+=ms-26;released=1;panel_poll();fake_now+=26;panel_poll();
}
int main(void)
{
    assert(!oled_expired(59999,60) && oled_expired(60000,60));
    assert(!oled_expired(100000000,0));
    assert(cmd_code("i")=='I' && cmd_code("T")=='T' && !cmd_code("TX"));
    press(100);assert(menu_page==SPEED_PAGE && cmd_char=='W');
    press(100);assert(!host.menu);
    press(599);assert(menu_page==SPEED_PAGE);
    press(100);assert(!host.menu);
    released=0;panel_poll();fake_now+=26;panel_poll();
    fake_now+=573;panel_poll();assert(!host.menu);
    fake_now++;panel_poll();assert(menu_page==COMMAND_PAGE);
    fake_now+=800;panel_poll();assert(menu_page==COMMAND_PAGE);
    released=1;panel_poll();fake_now+=26;panel_poll();
    assert(menu_page==COMMAND_PAGE);
    press(100);assert(!host.menu);
    memset(flash,255,sizeof flash);
    assert(!restore_settings());
    cmd('B');assert(mode_b && !host.menu);
    cmd('A');assert(!mode_b);
    cmd('M');assert(notice=='M');
    for(const char *p="WFVLR";*p;p++) {
        cmd(*p);int v=local_number(*p);
        contact=DIT;panel_poll();assert(local_number(*p)<v);
        contact=0;panel_poll();contact=DAH;panel_poll();assert(local_number(*p)==v);
        contact=0;fake_now+=10001;panel_poll();assert(!host.menu && !output);
    }
    for(const char *p="MFVLRWODI";*p;p++) {
        cmd('?');menu_letter(*p);assert(notice==*p && !host.menu);
    }
    assert(!muted && !tx_enabled && !verbose_code);
    cmd('O');cmd('D');assert(muted && verbose_code && quiet_audio);
    cmd('O');assert(!muted && !quiet_audio);
    cmd('O');assert(quiet_audio);
    oled_disabled=1;
    ratio10=40;weighting=42;cmd('H');assert(ratio10==30 && weighting==50);
    cmd('/');assert(notice=='/');
    cmd('C');assert(cleared);cmd('X');assert(!host.menu);
    cmd('T');assert(!host.menu);
    cmd('I');cmd('T');assert(menu_page==TUNE_PAGE);
    contact=DAH;panel_poll();assert(output);
    contact=DIT;panel_poll();assert(!output);
    contact=0;panel_poll();contact=DAH;panel_poll();
    fake_now+=5001;panel_poll();assert(!output && !host.menu && wait_release);
    contact=0;
    cmd('S');speed=21;cmd('S');speed=25;cmd('S');
    quiet_audio=oled_disabled=0;speed=20;tx_enabled=0;assert(!restore_settings() && speed==25 && !tx_enabled);
    assert(quiet_audio && oled_disabled);
    flash[0]=0;assert(restore_settings()==-EEXIST && speed==21);
    assert(save_current()==-EEXIST);
}
