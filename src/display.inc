/* Included by main.c after the shared atomic settings. All I2C runs here. */
#ifdef __ZEPHYR__
#include <zephyr/drivers/i2c.h>
#include <zephyr/sys/printk.h>
#endif
static const struct device *const bus0=DEVICE_DT_GET(DT_NODELABEL(i2c0));
static atomic_t oled_activity, oled_asleep, key_down;
K_SEM_DEFINE(oled_change,0,1);
static atomic_t oled_addr, oled_disabled, oled_probe, oled_missing;
static const char *oled_state(void)
{
    if(atomic_get(&oled_disabled)) return "OFF";
    if(atomic_get(&oled_missing)) return "ABSENT";
    return atomic_get(&oled_addr)?"ON":"PROBING";
}
static atomic_t oled_timeout=ATOMIC_INIT(60);
static atomic_t oled_error, menu_page, button_count, cmd_char;
K_MSGQ_DEFINE(screen_queue, 1, 96, 1);
static void screen_char(char c)
{
    atomic_set(&oled_activity,1);
    k_msgq_put(&screen_queue,&c,K_NO_WAIT);
}

static int screen_init(unsigned addr)
{
    static const uint8_t init[]={0,0xae,0x2e,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
        0x20,2,0xa1,0xc8,0xda,0x12,0x81,0x85,0xd9,0xf1,0xdb,0x40,0xa4,0xa6};
    return i2c_write(bus0,init,sizeof(init),addr);
}

#include "values.inc"
static void local_screen(uint8_t *frame,int page,int wpm,char mode)
{
    char line[32], value[12];
    int last=atomic_get(&cmd_char), msg=atomic_get(&notice);
    const char *tx=atomic_get(&tx_enabled)?"ON":"OFF";
    if(page==SPEED_PAGE || page==ADJUST_PAGE) {
        char c=page==SPEED_PAGE?'W':last;
        local_value(value,sizeof(value),c);
        draw_ticker(frame,"DIT -      DAH +");
        if(c=='W') snprintk(line,sizeof(line),"%d WPM",wpm);
        else snprintk(line,sizeof(line),"%c %s",c,value);
        draw_speed64(frame+384,line);
        draw_line(frame+896,"      CMD EXIT",1);
    } else if(page==COMMAND_PAGE || page==QUERY_PAGE) {
        snprintk(line,sizeof(line),"%s %c %d WPM %c",page==QUERY_PAGE?"QUERY":"CMD",
                 last=='!'?'?':' ',wpm,mode);
        draw_ticker(frame,line);
        if(page==QUERY_PAGE) {
            draw_ticker(frame+256,"I O V W F M");
            draw_ticker(frame+512,"L R");
            draw_ticker(frame+768,"X EXIT");
        } else {
            draw_ticker(frame+256,"I T O V X");
            draw_ticker(frame+512,"W F A B M L R");
            draw_ticker(frame+768,"S / ? H D C");
        }
    } else if(page==TUNE_PAGE) {
        draw_ticker(frame,"TUNE  5 SEC MAX");
        draw_ticker(frame+256,atomic_get(&local_tone)?"ON  DIT STOP":"OFF DAH START");
        draw_ticker(frame+512,"CMD EXIT");
        draw_ticker(frame+768,"GP15");
    } else if(msg=='/') {
        snprintk(line,sizeof(line),"%c W%d TX %s",mode,wpm,tx);
        draw_ticker(frame,line);
        snprintk(line,sizeof(line),"F%d V%d O%d D%d",local_number('F'),local_number('V'),
                 !atomic_get(&quiet_audio),(int)atomic_get(&verbose_code));
        draw_ticker(frame+256,line);
        local_value(value,sizeof(value),'R');
        snprintk(line,sizeof(line),"L%d R%s",local_number('L'),value);
        draw_ticker(frame+512,line);
        draw_ticker(frame+768,"GP15");
    } else {
        draw_ticker(frame+128,"CMD  DL2DBG");
        switch(msg) {
        case 'M':snprintk(line,sizeof(line),"IAMBIC %c",mode);break;
        case 'O':snprintk(line,sizeof(line),"TONE %s",atomic_get(&quiet_audio)?"OFF":"ON");break;
        case 'D':snprintk(line,sizeof(line),"VERBOSE %s",atomic_get(&verbose_code)?"ON":"OFF");break;
        case 'I':snprintk(line,sizeof(line),"TX %s %s",tx,"GP15");break;
        case 'S':snprintk(line,sizeof(line),"SAVE %s",atomic_get(&save_result)?"ERROR":"OK");break;
        case 'C':snprintk(line,sizeof(line),"CLEARED");break;
        case 'X':snprintk(line,sizeof(line),"EXIT");break;
        case 'H':snprintk(line,sizeof(line),"L 50  R 3.0");break;
        default:local_value(value,sizeof(value),msg);
                snprintk(line,sizeof(line),"%c %s",msg,value);break;
        }
        draw_text64(frame+512,line);
    }
}

static void screen_thread(void *a,void *b,void *c)
{
    (void)a; (void)b; (void)c;
    static uint8_t frame[1024], old[1024];
    char history[31]={0}, line[32], ch;
    unsigned addr=0;
    while (!atomic_get(&ready)) k_msleep(50);
    int64_t last=k_uptime_get();
    int64_t boot_start=last;
    bool intro=true;
    int last_speed=-1, last_link=-1;
    for (;;) {
        while (!k_msgq_get(&screen_queue,&ch,K_NO_WAIT)) append_text(history,ch);
        int rc=0;
        if(atomic_get(&oled_disabled)) {
            if(addr) {
                const uint8_t off[]={0,0xae};
                rc=i2c_write(bus0,off,sizeof(off),addr);
            }
            addr=0;
            atomic_clear(&oled_addr);
            atomic_clear(&oled_missing);
            atomic_set(&oled_error,rc);
            atomic_set(&oled_asleep,1);
            intro=false;
            k_sem_take(&oled_change,K_FOREVER);
            continue;
        }
        if(atomic_set(&oled_probe,0)) {
            atomic_clear(&oled_missing);
            if(!addr) intro=false;
        }
        if(atomic_get(&oled_missing)) {
            k_sem_take(&oled_change,K_FOREVER);
            continue;
        }
        bool first_frame=!addr;
        if (first_frame) {
            if (!device_is_ready(bus0)) rc=-ENODEV;
            else {
                addr=0x3c;
                rc=screen_init(addr);
                if(rc) { addr=0x3d; rc=screen_init(addr); }
            }
            if(rc) {
                addr=0;
                atomic_clear(&oled_addr);
                atomic_set(&oled_error,rc);
                atomic_set(&oled_missing,1);
                atomic_set(&oled_asleep,1);
                intro=false;
                continue;
            }
            if(intro) boot_start=k_uptime_get();
            atomic_clear(&oled_asleep);
            last=k_uptime_get();
        }
        memset(frame,0,sizeof(frame));
        int page=atomic_get(&menu_page);
        int wpm=atomic_get(&speed);
        int link=atomic_get(&connected);
        int64_t now=k_uptime_get();
        bool used=atomic_set(&oled_activity,0) || page || atomic_get(&active) ||
                  atomic_get(&notice) || gpio_pin_get_raw(pins,2)==0 || physical_keys();
        if(used) intro=false;
        if(used || last_speed!=wpm || last_link!=link) last=now;
        last_speed=wpm; last_link=link;
        bool sleep_now=oled_expired(now-last,atomic_get(&oled_timeout));
        if(sleep_now != !!atomic_get(&oled_asleep)) {
            uint8_t power[]={0,sleep_now?0xae:0xaf};
            rc=i2c_write(bus0,power,sizeof(power),addr);
            if(rc) {
                addr=0; atomic_clear(&oled_addr); atomic_set(&oled_error,rc);
                atomic_set(&oled_missing,1); atomic_set(&oled_asleep,1);
                continue;
            }
            atomic_set(&oled_asleep,sleep_now);
        }
        if(sleep_now) { k_sem_take(&oled_change,K_MSEC(80)); continue; }
        char mode=atomic_get(&mode_b)?'B':'A';
        if(page!=OPERATE || atomic_get(&notice)) {
            local_screen(frame,page,wpm,mode);
        } else {
            snprintk(line,sizeof(line),"%d WPM TX %s %s",wpm,
                     atomic_get(&tx_enabled)?"ON ":"OFF",atomic_get(&key_line)==BR_DTR?"DT":atomic_get(&key_line)==BR_RTS?"RT":link?"WK":"--");
            draw_key_bar(frame,atomic_get(&key_down),atomic_get(&tx_enabled));
            draw_ticker(frame+128,line);
            memset(frame+384,0x08,128);
            if(intro) intro=boot_line(line,now-boot_start);
            draw_text64(frame+512,intro ? line : history);
        }
        for(unsigned i=0;i<sizeof(frame);i+=128) {
            if(!first_frame && !memcmp(old+i,frame+i,128)) continue;
            /* A key transition alone needs only 24 bytes on I2C. */
            unsigned x=(!first_frame && i==0 && !memcmp(old,frame,104)) ? 104 : 0;
            uint8_t pos[]={0,0xb0+i/128,x&15,0x10|(x>>4)};
            uint8_t data[129]={0x40};
            memcpy(data+1,frame+i+x,128-x);
            rc=i2c_write(bus0,pos,sizeof(pos),addr);
            if(!rc) rc=i2c_write(bus0,data,sizeof(data)-x,addr);
            if(rc) { addr=0; break; }
            memcpy(old+i,frame+i,128);
        }
        /* Keep the panel blank until all eight pages have arrived. */
        if(first_frame && !rc) {
            const uint8_t on[]={0,0xaf};
            rc=i2c_write(bus0,on,sizeof(on),addr);
            if(rc) addr=0;
            else if(intro) boot_start=k_uptime_get();
        }
        atomic_set(&oled_addr,addr);
        atomic_set(&oled_error,rc);
        if(rc) { atomic_set(&oled_missing,1); atomic_set(&oled_asleep,1); }
        else k_sem_take(&oled_change,K_MSEC(80));
    }
}
K_THREAD_DEFINE(oled_tid,3072,screen_thread,NULL,NULL,NULL,11,0,0);
