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
static struct { int menu,hz,mute,weight,swap,tune,count,open; } host;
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
static int read_fail=-1,erase_fail=-1,stuck=-1,erases;
static int mock_read(size_t offset,void *buf,size_t len)
{
    assert(offset+len<=sizeof(flash));
    if((int)offset==read_fail) return -EIO;
    memcpy(buf,flash+offset,len);
    return 0;
}
static int mock_erase(size_t offset,size_t len)
{
    assert((offset==0 || offset==4096) && len==4096);
    erases++;
    if((int)offset==erase_fail) return -EIO;
    memset(flash+offset,255,len);
    if((int)offset==stuck) flash[offset+4095]=0;
    return 0;
}
#define flash_read(d,a,b,n) mock_read((a)-SAVE_BASE,b,n)
#define flash_write(d,a,b,n) (memcpy(flash+((a)-SAVE_BASE),b,n),0)
#define flash_erase(d,a,n) mock_erase((a)-SAVE_BASE,n)
static int quiet_audio,oled_disabled;
static void apply_quiet(bool off){quiet_audio=off;}
#include "../src/save.inc"
#include "../src/flash_ops.inc"
static int key_down,ptt_down,dma_running,key_line,safety_pending,ready=1;
static int shell_letter,cmd_result;
#define atomic_cas(p,a,b) (*(p)==(a)?(*(p)=(b),1):0)
struct shell {int id;};
#define shell_print(sh,...) do{(void)(sh);printf(__VA_ARGS__);puts("");}while(0)
#define shell_error shell_print
#define k_sem_reset(x) ((void)0)
static int mock_take(void);
#define k_sem_take(x,t) mock_take()
#include "../src/flash_shell.inc"
static int mock_take(void)
{
    int req=shell_letter;
    shell_letter=0;
    cmd_result=flash_execute(req);
    return 0;
}
static void test_reset(void)
{
    char *args[]={"cw","factoryreset","confirm"};
    erases=0;
    assert(flash_command(NULL,2,args)==-EINVAL);
    assert(flash_request(3,"factoryreset","CONFIRM")==-EINVAL);
    assert(flash_request(3,"flash","confirm")==-EINVAL);
    assert(flash_execute(FLASH_INSPECT)==0);
    assert(slots[0].state==SLOT_FOREIGN && slots[1].state==SLOT_VALID);
    assert(!erases && save_result==-EEXIST);
    int *locks[]={&host.menu,&host.tune,&host.count,&host.open,&contact,&key_down,
        &ptt_down,&dma_running,&key_line,&safety_pending,&tx_enabled,&active};
    for(size_t i=0;i<sizeof(locks)/sizeof(*locks);i++){
        *locks[i]=1;assert(flash_command(NULL,3,args)==-EBUSY);*locks[i]=0;
    }
    read_fail=4096;
    assert(flash_command(NULL,3,args)==-EIO && !erases);
    read_fail=-1;stuck=0;
    assert(flash_command(NULL,3,args)==-EIO && erases==1);
    assert(save_current()==-EIO);
    stuck=-1;erase_fail=4096;
    assert(flash_command(NULL,3,args)==-EIO);
    assert(!inspect_settings() && slots[0].state==SLOT_EMPTY && slots[1].state==SLOT_VALID);
    erase_fail=-1;
    assert(!flash_command(NULL,3,args) && !save_result && newest==-1 && !save_seq);
    for(size_t j=0;j<sizeof(flash);j++) assert(flash[j]==255);
    erases=0;
    assert(!flash_command(NULL,3,args) && !erases);
    args[1]="flash";assert(!flash_command(NULL,2,args) && !erases);
    speed=18;assert(!save_current());speed=36;
    assert(!restore_settings() && speed==18 && newest==0 && save_seq==1);
}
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
    flash[0]=0;save_result=restore_settings();assert(save_result==-EEXIST && speed==21);
    assert(save_current()==-EEXIST);
    test_reset();
}
