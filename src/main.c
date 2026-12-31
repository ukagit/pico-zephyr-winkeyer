#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/irq.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/shell/shell.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "morse.h"
#include "engine.h"
#include <zephyr/drivers/pwm.h>

static const struct device *const pins = DEVICE_DT_GET(DT_NODELABEL(gpio0));
static const struct device *const tone_dev = DEVICE_DT_GET(DT_INST(0, raspberrypi_pico_pwm));
static atomic_t pitch = ATOMIC_INIT(700);
static atomic_t pwm_error, mode_b, late;

static atomic_t swapped, muted, pot_mode, serial_echo, load_count;
static atomic_t weighting = ATOMIC_INIT(50);

static unsigned physical_keys(void)
{
    return (gpio_pin_get_raw(pins, 14) == 0 ? DIT : 0) |
           (gpio_pin_get_raw(pins, 13) == 0 ? DAH : 0);
}


static unsigned keys(void)
{
    unsigned k = physical_keys();
    if (atomic_get(&swapped) && (k == DIT || k == DAH)) k ^= DIT | DAH;
    return k;
}

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
static const struct device *const wk = DEVICE_DT_GET(DT_NODELABEL(wk));
static atomic_t speed = ATOMIC_INIT(18);
static atomic_t active, cancel, ready, received;
#include "wk.h"
#include "decode.h"
static struct decoder decoder;
static atomic_t paddle_enabled, paddle_chars, paddle_last;
static struct host host = { .minimum = 10, .span = 25, .weight = 50, .hz = 700 };
static atomic_t connected, lost;
#include "panel.h"
#include "local.h"
#define KEY_PIN 15
#define PTT_PIN 16
#include "bridge.h"
extern atomic_t br_valid_usb,br_lost;
static atomic_t key_line,ptt_line,br_lines,ptt_down,br_armed,br_timeouts;
static atomic_t verbose_code, tx_enabled, local_tone, notice, notice_start;
static atomic_t ratio10=ATOMIC_INIT(30);
static atomic_t save_result;
#include "monitor.h"
static atomic_t tuning, break_count, break_active;
static unsigned first_contact;
static int64_t first_deadline;
static bool tune_allowed(void)
{
    return !atomic_get(&active) && !physical_keys();
}
static bool echo_argument;
static atomic_t debugging, trace_lost, sent;
static const struct shell *monitor_shell;
K_MSGQ_DEFINE(events, sizeof(struct wk_event), 256, 4);

/* The CW thread only queues fixed-size snapshots. */
static void trace_byte(unsigned dir, uint8_t b)
{
    if (!atomic_get(&debugging)) return;
    struct wk_event e = {
        .ms = k_uptime_get_32(), .tx = dir, .byte = b,
        .cmd = host.cmd, .need = host.need, .opened = host.open,
        .full = host.count == sizeof(host.data)
    };
    if (k_msgq_put(&events, &e, K_NO_WAIT)) atomic_inc(&trace_lost);
}

static void trace_task(void *a, void *b, void *c)
{
    struct wk_event e;
    for (;;) {
        k_msgq_get(&events, &e, K_FOREVER);
        if (!atomic_get(&debugging)) continue;
        const char *dir = e.tx == 2 ? "!!" : (e.tx ? "TX" : "RX");
        char ch = e.byte >= 32 && e.byte <= 126 ? e.byte : '.';
        shell_print(monitor_shell, "%u %s %02X %c %s [%u]",
                    (unsigned)e.ms, dir, (unsigned)e.byte, ch, wk_label(&e),
                    (unsigned)e.byte);
    }
}
K_THREAD_DEFINE(wk_trace_tid, 3072, trace_task, NULL, NULL, NULL, 10, 0, 0);

static void trace_status(const struct shell *sh)
{
    shell_print(sh, "debug %s | WK RX=%d TX=%d | trace lost=%d",
                atomic_get(&debugging) ? "on" : "off", (int)atomic_get(&received),
                (int)atomic_get(&sent), (int)atomic_get(&trace_lost));
}

static void reply(uint8_t b)
{
    uart_poll_out(wk, b);
    atomic_inc(&sent);
    trace_byte(echo_argument ? 3 : (host.paddle_source && b < 128 ? 4 : 1), b);
}

static unsigned current_speed(void) { return atomic_get(&speed); }
static void set_speed(unsigned w) { atomic_set(&speed, w); }
/* Only the main thread sends WinKey bytes. Zero means no local update. */
static atomic_t local_wpm;
static void set_local_speed(unsigned w)
{
    if ((unsigned)atomic_set(&speed,w)!=w) atomic_set(&local_wpm,w);
}
static void set_mode(bool b) { atomic_set(&mode_b, b); }
static void sync_settings(const struct host *h)
{

    atomic_set(&paddle_enabled, h->paddle_echo);
    atomic_set(&swapped, h->swap);
    atomic_set(&serial_echo, h->echo);
    atomic_set(&pot_mode, h->pot);
    atomic_set(&weighting, h->weight);
    atomic_set(&load_count, h->loads);
    if (h->cmd == 1 || h->cmd == 15) atomic_set(&pitch, h->hz);
    if (h->cmd == 9 || h->cmd == 15) atomic_set(&muted, h->mute);
}

static atomic_t shell_letter;
K_SEM_DEFINE(cmd_ack,0,1);
static atomic_t cmd_result;
#include "trainer.h"
static atomic_t training;
static atomic_t tr_local=ATOMIC_INIT(TR_LOCAL | (700<<13) | (18<<7) | 70);
static atomic_t tr_remote=ATOMIC_INIT(TR_REMOTE | (850<<13) | (20<<7) | 60);
static bool tr_auto;
static unsigned tr_speed(bool remote)
{
    if(!atomic_get(&training) || host.menu) return current_speed();
    return tr_unpack(atomic_get(remote ? &tr_remote : &tr_local)).wpm;
}
#include "safety.inc"
// Only the main thread touches the parser, including during timed waits.
static void service_usb(void)
{
    if(safety_poll()) return;
    static int64_t last;
    unsigned char b;
    if(atomic_get(&key_line)) {
        /* Do not interpret text, serial probes or CAT data as WinKey. */
        for(int i=0;i<32 && !uart_poll_in(wk,&b);i++) atomic_inc(&received);
        return;
    }
    if (host.need && k_uptime_get() - last > 1000) {
        trace_byte(2, host.cmd);
        host.need = 0;
    }
    for (int i = 0; i < 32 && !uart_poll_in(wk, &b); i++) {
        last = k_uptime_get();
        atomic_inc(&received);
        trace_byte(0, b);
        echo_argument = host.need && host.cmd == 255;
        parse_byte(&host, b);
        echo_argument = false;
    }
    if (!host.need) {
        unsigned w=atomic_set(&local_wpm,0);
        if (w && w==current_speed()) wk_notify_speed(&host,w);
    }
    atomic_set(&connected, host.open);
    atomic_set(&lost, host.dropped);
}

struct message { char text[81]; };
K_MSGQ_DEFINE(queue, sizeof(struct message), 1, 1);

#include "audio.h"
#include <zephyr/irq.h>
#include <zephyr/sys/sys_io.h>
#include <hardware/platform_defs.h>
#include <hardware/regs/pwm.h>
#include <hardware/regs/addressmap.h>
#include <hardware/regs/timer.h>
#define SINE_IRQ_PRIO 0
static volatile struct sine_stats sine_stats;
static volatile bool measure_enabled;

/* GP12 PWM6A = buzzer, GP10 PWM5A = sine. Both slices are reserved.
 * GP13 and GP11 are not muxed to PWM. GP10 uses PWM-paced DMA. */
#define HAM_PWM DT_INST(0, raspberrypi_pico_pwm)
#define HAM_REG(reg) (DT_REG_ADDR(HAM_PWM) + PWM_##reg##_OFFSET)
static atomic_t quiet_audio;
static atomic_t audio_route = ATOMIC_INIT(OUT_BUZZ);
static atomic_t edge_ms = ATOMIC_INIT(5);
static atomic_t volume_pct = ATOMIC_INIT(100), sine_pct = ATOMIC_INIT(30);
static volatile uint32_t dds_step, ramp_step;
static volatile bool gate;
static struct oscillator sine_osc;
static volatile int sine_gain;
static int center10;
static bool buzz_ready;


static volatile bool dma_running;
#include "audio_switch.inc"
#include "sine_dma.inc"

static void buzzer(unsigned hz,unsigned pct)
{
    if (!hz || !pct) {
        sys_write32(0,HAM_REG(CH6_CC));
        return;
    }
    unsigned period=(1000000000U+hz/2)/hz;
    int rc=pwm_set(tone_dev,12,period,buzz_width(period,pct),PWM_POLARITY_NORMAL);
    if (rc) sys_write32(0,HAM_REG(CH6_CC));
    if(rc || center10) atomic_set(&pwm_error,rc);
}

static int start_audio(void)
{
    int rc=pwm_set(tone_dev,12,1000000000U/700U,0,PWM_POLARITY_NORMAL);
    if (rc) return rc;
    buzz_ready=true;
    rc=pwm_set(tone_dev,10,SINE_PWM_NS,0,PWM_POLARITY_NORMAL);
    if (rc) return rc;
    center10=(int)(sys_read32(HAM_REG(CH5_TOP))+1U)/2;
    if (center10<2) return -EIO;
    int dma_rc=init_sine_dma();
    if(dma_rc) { center10=0; atomic_set(&pwm_error,dma_rc); }
    else sys_write32(idle_level(effective_route(),center10),HAM_REG(CH5_CC));
    return 0;
}

#include "display.inc"
#include "json.inc"
#include "save.inc"
#include "flash_ops.inc"
#include "flash_shell.inc"

/* The counter must keep running until the last DMA transfer completes.
 * CC=0 suppresses all pin transitions without stopping the DREQ source. */
static int select_audio(unsigned route)
{
    if(!atomic_get(&ready) || ((route & OUT_SINE) && !center10)) return -ENODEV;
    unsigned int lock=irq_lock();
    atomic_set(&audio_route,route);
    route=effective_route();
    if(!(route & OUT_BUZZ)) sys_write32(0,HAM_REG(CH6_CC));
    if(!(route & OUT_SINE)) gate=false;
    if(center10 && !dma_running)
        sys_write32(idle_level(route,center10),HAM_REG(CH5_CC));
    irq_unlock(lock);
    return 0;
}

static void sine_output(bool sine,unsigned hz,unsigned pct)
{
    uint32_t step=sine ? phase_step(hz) : 0;
    uint32_t edge=edge_step(atomic_get(&edge_ms));
    int gain=center10*(int)pct/100;
    unsigned int lock=irq_lock();
    if (sine && (effective_route()&OUT_SINE)) {
        dds_step=step;
        ramp_step=edge;
        sine_gain=gain;
        gate=true;
        if(!dma_running) sine_start();
    } else {
        gate=false;
    }
    irq_unlock(lock);
}

static void key_output(bool on)
{
    if(on) atomic_set(&oled_activity,1);
    gpio_pin_set_dt(&led, on);
    if(atomic_set(&key_down,on)!=on) k_sem_give(&oled_change);
    safe_drive(KEY_PIN,key_level(on,atomic_get(&tx_enabled),
                                           host.menu,atomic_get(&local_tone)));
    if (!center10 && !buzz_ready) return;
    bool train=atomic_get(&training) && !host.menu;
    struct tr_profile profile=tr_unpack(atomic_get(tr_auto ? &tr_remote : &tr_local));
    unsigned hz = train ? profile.hz : (unsigned)atomic_get(&pitch);
    if (host.menu && !hz) hz=700;
    bool enable = on && hz && (train || host.menu || !atomic_get(&muted));
    unsigned route=effective_route();
    buzzer(enable && (route & OUT_BUZZ) ? hz : 0,train ? profile.volume : (unsigned)atomic_get(&volume_pct));
    if (!center10) return;
    unsigned pct=train ? profile.volume : (unsigned)atomic_get(&sine_pct);
    bool sine=enable && (route & OUT_SINE) && pct;
    sine_output(sine,hz,pct);
}

static void sine_test(void)
{
    /* Local audio only. Never call key_output(true) or arm TX here. */
    unsigned hz=atomic_get(&pitch), pct=atomic_get(&sine_pct);
    if(!hz || !pct || keys() || atomic_get(&cancel)) return;
    unsigned int lock=irq_lock();
    sine_stats=(struct sine_stats){0};
    measure_enabled=true;
    irq_unlock(lock);
    sine_output(true,hz,pct);
    int64_t end=k_uptime_get()+3000;
    while(k_uptime_get()<end && !atomic_get(&cancel) && !keys() &&
          (effective_route()&OUT_SINE)) {
        service_usb();
        k_msleep(1);
    }
    measure_enabled=false;
    sine_output(false,0,0);
    while(keys()) { service_usb(); k_msleep(1); }
}

static int tr_command(const struct shell *,size_t,char **);
static int command(const struct shell *sh, size_t argc, char **argv)
{
    const char *op = argv[1];
    if(!strcmp(op,"trainer")) return tr_command(sh,argc,argv);
    if(argc>3) return -EINVAL;
    if(atomic_get(&training) && (!strcmp(op,"interface") || !strcmp(op,"ptt") ||
       !strcmp(op,"factoryreset"))) return -EBUSY;
    if (!strcmp(op,"flash") || !strcmp(op,"factoryreset"))
        return flash_command(sh,argc,argv);
    if (strcmp(op,"status")) atomic_set(&oled_activity,1);
    if ((!strcmp(op,"interface") || !strcmp(op,"ptt")) && argc==3) {
        bool is_key=!strcmp(op,"interface");
        int value=line_id(argv[2],is_key);
        int key=is_key?value:atomic_get(&key_line);
        int ptt=is_key?0:value;
        if(!br_valid(key,ptt)) {
            shell_error(sh,"Use interface winkey/dtr/rts first. PTT must use the other line or off.");
            return -EINVAL;
        }
        if(!atomic_get(&ready) || atomic_get(&active)) return -EBUSY;
        int req=128+key+4*ptt;
        k_sem_reset(&cmd_ack);
        if(!atomic_cas(&shell_letter,0,req)) return -EBUSY;
        if(k_sem_take(&cmd_ack,K_MSEC(250))) {
            if(atomic_cas(&shell_letter,req,0)) return -EBUSY;
            if(k_sem_take(&cmd_ack,K_MSEC(50))) return -ETIMEDOUT;
        }
        if(atomic_get(&cmd_result)) return -EBUSY;
        shell_print(sh,"interface=%s ptt=%s TX OFF",line_name(key,true),line_name(ptt,false));
    } else if (!strcmp(op,"oled") && argc==3) {
        if(!strcmp(argv[2],"off") || !strcmp(argv[2],"on")) {
            bool off=!strcmp(argv[2],"off");
            atomic_set(&oled_disabled,off);
            if(!off) atomic_set(&oled_probe,1);
            k_sem_give(&oled_change);
            shell_print(sh,"OLED %s",off?"OFF":"ON (probe requested)");
            return 0;
        }
        char *end;
        long sec=strtol(argv[2],&end,10);
        if (!*argv[2] || *end || sec<0 || sec>86400) return -EINVAL;
        atomic_set(&oled_timeout,sec);
        shell_print(sh,"OLED timeout %ld s (0 = always on)",sec);
    } else if (!strcmp(op,"cmd") && argc==3) {
        char c=cmd_code(argv[2]);
        if (!c) return -EINVAL;
        if (!atomic_get(&ready)) return -ENODEV;
        if (c=='X') {
            if (atomic_get(&menu_page)) atomic_set(&cancel,1);
            return 0;
        }
        k_sem_reset(&cmd_ack);
        if (atomic_get(&active) || (atomic_get(&menu_page) &&
            atomic_get(&menu_page)!=QUERY_PAGE && atomic_get(&menu_page)!=COMMAND_PAGE)
            || !atomic_cas(&shell_letter,0,c)) {
            shell_error(sh,"Busy. Exit settings with cw cmd x");
            return -EBUSY;
        }
        if(k_sem_take(&cmd_ack,K_MSEC(250)) && atomic_cas(&shell_letter,c,0))
            return -EBUSY;
        if(atomic_get(&cmd_result)) {
            shell_error(sh,"Keyer busy or invalid query");
            return -EBUSY;
        }
    } else if (!strcmp(op,"help") || (!strcmp(op,"cmd") && argc==2)) {
        shell_print(sh,"cw flash | cw factoryreset [confirm] (erase settings only, TX OFF)");
        shell_print(sh,"cw interface winkey/dtr/rts | cw ptt off/dtr/rts | changes reset TX");
        shell_print(sh,"cw cmd <letter>  A/B mode M read W speed F Hz V volume L weight R ratio");
        shell_print(sh,"I TX toggle T tune page O audio master D verbose H reset L/R S save C clear");
        shell_print(sh,"/ overview ? query X exit | cw oled on/off/0..86400 (seconds)");
        shell_print(sh,"cw status [json] | sinetest | mode a/b | speed 5..60 | tone 0/200..1500 | output off/buzzer/sine/both | sine on/off");
        shell_print(sh,"cw volume/sinevol 0..100 | edge 0..10 | clear | send TEXT | stop | debug on/off/status | breakin");
    } else if (!strcmp(op, "clear")) {
        screen_char(0);
    } else if ((!strcmp(op, "wave") || !strcmp(op, "output")) && argc == 3) {
        if (!strcmp(argv[2],"off")) return select_audio(OUT_OFF);
        if (!strcmp(argv[2],"sine")) return select_audio(OUT_SINE);
        if (!strcmp(argv[2],"square") || !strcmp(argv[2],"buzzer"))
            return select_audio(OUT_BUZZ);
        if (!strcmp(argv[2],"both")) return select_audio(OUT_BOTH);
        return -EINVAL;
    } else if (!strcmp(op,"sine") && argc==3) {
        if(strcmp(argv[2],"on") && strcmp(argv[2],"off")) return -EINVAL;
        return select_audio(sine_route(atomic_get(&audio_route),!strcmp(argv[2],"on")));
    } else if ((!strcmp(op, "edge") || !strcmp(op, "volume") ||
                !strcmp(op, "sinevol")) && argc == 3) {
        bool edge = !strcmp(op, "edge");
        char *end;
        long value = strtol(argv[2], &end, 10);
        if (!*argv[2] || *end || value < 0 || value > (edge ? 10 : 100))
            return -EINVAL;
        if (edge) atomic_set(&edge_ms, value);
        else if (!strcmp(op, "sinevol")) atomic_set(&sine_pct, value);
        else atomic_set(&volume_pct, value);
    } else if (!strcmp(op, "breakin")) {
        shell_print(sh, "BreakIn K3NG | automatic release | no hold mode");
        if (argc != 2) return -EINVAL;
    } else if (!strcmp(op, "debug")) {
        if (argc == 3 && !strcmp(argv[2], "on")) {
            if (!atomic_get(&debugging)) {
                if (!monitor_shell) monitor_shell = sh;
                atomic_clear(&trace_lost);
                atomic_set(&debugging, 1);
            }
        } else if (argc == 3 && !strcmp(argv[2], "off")) {
            atomic_clear(&debugging);
            k_msgq_purge(&events);
        } else if (argc == 3 && strcmp(argv[2], "status")) {
            shell_error(sh, "cw debug on|off|status");
            return -EINVAL;
        }
        trace_status(sh);
    } else if (!strcmp(op, "status")) {
        if(argc==3) {
            if(strcmp(argv[2],"json")) return -EINVAL;
            char buf[448];
            int n=status_json(buf,sizeof(buf));
            if(n<0 || (size_t)n>=sizeof(buf)) return -ENOSPC;
            shell_print(sh,"%s",buf);
            return 0;
        }
        trace_status(sh);
        shell_print(sh,"WDT=%s VBUS=%d USB/safety events=%d",
            atomic_get(&wdt_ok)?"2000ms":"FAULT",(int)atomic_get(&vbus),
            (int)atomic_get(&safety_events));
        int lines=atomic_get(&br_lines);
        shell_print(sh,"interface=%s ptt=%s DTR=%d RTS=%d valid=%d armed=%d GP16=%d timeouts=%d",
            line_name(atomic_get(&key_line),true),line_name(atomic_get(&ptt_line),false),
            !!(lines&BR_DTR),!!(lines&BR_RTS),!!atomic_get(&br_valid_usb),
            !!atomic_get(&br_armed),!!atomic_get(&ptt_down),(int)atomic_get(&br_timeouts));
        if(!center10 || (!(effective_route()&OUT_SINE) && !dma_running))
            shell_print(sh,"GP10 carrier OFF");
        else shell_print(sh,"GP10 PWM=%u Hz DDS=%u Hz DMA=%u words/block",
                    (unsigned)HAMLAB_PWM_HZ,AUDIO_RATE,SINE_WORDS);
        shell_print(sh,"GP10 DMA prio=%d test blocks=%u max_us=%u over1536=%u restarts_total=%u",
                    SINE_IRQ_PRIO,(unsigned)sine_stats.blocks,(unsigned)sine_stats.max_us,
                    (unsigned)sine_stats.over1536,(unsigned)dma_restarts);
        shell_print(sh, "CMD TX=%d %s ratio=%d/10 verbose=%d flash=%d",
                    (int)atomic_get(&tx_enabled),"GP15",
                    (int)atomic_get(&ratio10),(int)atomic_get(&verbose_code),
                    (int)atomic_get(&save_result));
        shell_print(sh,"OLED mode=%s | Audio master=%s",
                    oled_state(),atomic_get(&quiet_audio)?"OFF":"ON");
        shell_print(sh,"OLED timeout=%d s asleep=%d",(int)atomic_get(&oled_timeout),(int)atomic_get(&oled_asleep));
        shell_print(sh, "OLED 128x64=0x%02x err=%d GP2=%d presses=%d page=%s",
                    (unsigned)atomic_get(&oled_addr),(int)atomic_get(&oled_error),
                    gpio_pin_get_raw(pins,2)==0,(int)atomic_get(&button_count),
                    atomic_get(&menu_page)==SPEED_PAGE ? "WPM" :
                    atomic_get(&menu_page) ? "CMD" : "RUN");
        shell_print(sh, "BreakIn=%d count=%d K3NG", (int)atomic_get(&break_active),
                    (int)atomic_get(&break_count));
        shell_print(sh, "PaddleEcho=%d chars=%d last=%c",
                    (int)atomic_get(&paddle_enabled), (int)atomic_get(&paddle_chars),
                    atomic_get(&paddle_last) ? (int)atomic_get(&paddle_last) : '-');
        unsigned route = atomic_get(&audio_route);
        shell_print(sh, "Audio %s | edge %d ms | GP12 direct %d%% | GP10 sine %d%%",
                    route_name(route),
                    (int)atomic_get(&edge_ms), (int)atomic_get(&volume_pct),
                    (int)atomic_get(&sine_pct));
        shell_print(sh, "Tune=%d (LED/Piezo)", (int)atomic_get(&tuning));
        unsigned w = atomic_get(&speed);
        shell_print(sh, "HamLab " HAMLAB_VERSION " | %u WPM | dit %u us | LED ready=%d busy=%d | WK RX=%d",
                    w, dit_us(w), (int)atomic_get(&ready), (int)atomic_get(&active),
                    (int)atomic_get(&received));
        shell_print(sh, "Iambic %s | max late %d ticks | %d ticks/s",
                    atomic_get(&mode_b) ? "B" : "A", (int)atomic_get(&late),
                    CONFIG_SYS_CLOCK_TICKS_PER_SEC);
        shell_print(sh, "WK open=%d dropped=%d", (int)atomic_get(&connected),
                    (int)atomic_get(&lost));
        if (atomic_get(&ready)) {
            shell_print(sh, "Defaults=%d | %s | Weight=%d%% | Swap=%d | Echo=%d | Mute=%d",
                        (int)atomic_get(&load_count), atomic_get(&pot_mode) ? "POT" : "WPM",
                        (int)atomic_get(&weighting), (int)atomic_get(&swapped),
                        (int)atomic_get(&serial_echo), (int)atomic_get(&muted));
            unsigned k = physical_keys();
            shell_print(sh, "GP14 DIT=%u GP13 DAH=%u GP12=%d Hz PWM err=%d",
                        k & DIT, (k & DAH) >> 1, (int)atomic_get(&pitch),
                        (int)atomic_get(&pwm_error));
        }
    } else if (!strcmp(op, "mode") && argc == 3) {
        if (!strcmp(argv[2], "a") || !strcmp(argv[2], "A")) atomic_clear(&mode_b);
        else if (!strcmp(argv[2], "b") || !strcmp(argv[2], "B")) atomic_set(&mode_b, 1);
        else return -EINVAL;
    } else if (!strcmp(op, "tone") && argc == 3) {
        char *end;
        long hz = strtol(argv[2], &end, 10);
        if (!*argv[2] || *end || (hz && (hz < 200 || hz > 1500))) return -EINVAL;
        atomic_set(&pitch, hz);
        atomic_set(&muted, !hz);
    } else if (!strcmp(op, "speed") && argc == 3) {
        char *end;
        long w = strtol(argv[2], &end, 10);
        if (*end || w < 5 || w > 60) return -EINVAL;
        set_local_speed(w);
    } else if (!strcmp(op, "stop")) {
        if(atomic_get(&key_line)) atomic_clear(&tx_enabled);
        atomic_clear(&shell_letter);
        atomic_set(&cancel, 1);
    } else if (!strcmp(op,"sinetest") && argc==2) {
        if(!atomic_get(&ready) || !center10) return -ENODEV;
        if(!(effective_route()&OUT_SINE)) {
            shell_error(sh,"GP10 offline. Check cw cmd o and cw sine on");
            return -EACCES;
        }
        if(!atomic_get(&pitch) || !atomic_get(&sine_pct)) return -EINVAL;
        if(atomic_get(&menu_page) || keys() || !atomic_cas(&active,0,1)) return -EBUSY;
        struct message test={0};
        atomic_clear(&cancel);
        int rc=k_msgq_put(&queue,&test,K_NO_WAIT);
        if(rc) atomic_clear(&active);
        return rc;
    } else if (!strcmp(op, "send") && argc == 3) {
        struct message m = {0};
        if (!atomic_get(&ready)) return -ENODEV;
        if (atomic_get(&menu_page)) return -EBUSY;
        if (!*argv[2] || strlen(argv[2]) >= sizeof(m.text)) return -EINVAL;
        for (char *p = argv[2]; *p; ++p)
            if (*p != ' ' && !pattern(*p)) return -EINVAL;
        if (!atomic_cas(&active, 0, 1)) return -EBUSY;
        atomic_clear(&cancel);
        strcpy(m.text, argv[2]);
        return k_msgq_put(&queue, &m, K_NO_WAIT);
    } else {
        shell_error(sh, "cw status [json] | clear | output off/buzzer/sine/both | sine on/off | edge 0..10 | volume/sinevol 0..100 | breakin | debug on/off/status [json] | mode a/b | tone 0/200..1500 | speed 5..60 | send \"CQ DL2DBG\" | stop");
        return -EINVAL;
    }
    return 0;
}
SHELL_CMD_ARG_REGISTER(cw, NULL, "trainer on/off/status/local/remote | help | flash | factoryreset [confirm] | interface winkey/dtr/rts | ptt off/dtr/rts | sinetest | cmd LETTER | oled on/off/SECONDS | status [json] | clear | output off/buzzer/sine/both | sine on/off | edge 0..10 | volume/sinevol 0..100 | breakin | debug on/off/status [json] | mode a/b | tone Hz | speed WPM | send \"TEXT\" | stop", command, 2, 4);

// Absolute deadlines for the complete sequence, including silent intervals.
static bool hold(struct timing *t, bool on, unsigned units, unsigned wpm,
                 struct memory *memory)
{
    if (atomic_get(&cancel)) return false;
    advance_units(t, units, wpm, CONFIG_SYS_CLOCK_TICKS_PER_SEC);
    if(on && units==3) t->end += ((int)atomic_get(&ratio10)-30) *
        (int64_t)CONFIG_SYS_CLOCK_TICKS_PER_SEC*6/(50*(int)wpm);
    int64_t deadline = t->end;
    if (on) deadline += weight_ticks(atomic_get(&weighting), wpm,
                                     CONFIG_SYS_CLOCK_TICKS_PER_SEC);
    int64_t start = k_uptime_ticks();
    key_output(on);
    for (;;) {
        service_usb();
        if (atomic_get(&cancel) || host.abort) return false;
        int64_t now = k_uptime_ticks();
        if (!memory) {
            unsigned k = keys();
            if (k) {
                key_output(false);
                first_contact = k;
                /* Preserve one inter-element gap, credit existing silence. */
                first_deadline = (on ? now : start) + k_us_to_ticks_ceil64(dit_us(wpm));
                atomic_inc(&break_count);
                atomic_set(&break_active, 1);
                set_takeover(&host, true);
                return false;
            }
        }
        if (now >= deadline) {
            if (now - deadline > atomic_get(&late))
                atomic_set(&late, (atomic_val_t)(now - deadline));
            return true;
        }
        if (memory) sample_contact(memory, keys());
        int64_t wake = now + k_ms_to_ticks_ceil64(1);
        k_sleep(K_TIMEOUT_ABS_TICKS(MIN(wake, deadline)));
    }
}

#include "commands.inc"
#include "bridge.inc"
#include "trainer.inc"

static void check_paddle_pause(void)
{
    if (atomic_get(&cancel)) {
        decoder = (struct decoder){0};
        return;
    }
    char c;
    char raw[7];
    memcpy(raw,decoder.code,sizeof(raw));
    unsigned len=decoder.len;
    while ((c = decode_due(&decoder, k_uptime_ticks())) != 0) {
        bool unknown=c=='?' && (len!=6 || strcmp(raw,"..--.."));
        if (host.menu) {
            if(unknown) atomic_set(&cmd_char,'!');
            else menu_letter(c);
            continue;
        }
        if(unknown && atomic_get(&verbose_code)) {
            screen_char('/');
            for(unsigned i=0;i<len && i<6;i++) screen_char(raw[i]);
            screen_char('/');
        } else screen_char(c);
        if (c != ' ') {
            atomic_inc(&paddle_chars);
            atomic_set(&paddle_last, c);
        }
        paddle_reply(&host, c);
    }
}

static void manual(unsigned k)
{
    unsigned mark = next_mark(k, 0), previous = 0;
    struct timing clock = { .end = k_uptime_ticks() };
    while (mark) {
        unsigned w = tr_speed(false);
        if (w != previous) clock.remainder = 0;
        previous = w;
        struct memory m = { .mark = mark, .mode_b = atomic_get(&mode_b) };
        sample_contact(&m, k);
        if (!hold(&clock, true, mark == DAH ? 3 : 1, w, &m)) break;
        add_mark(&decoder, mark == DAH, k_uptime_ticks(),
                     k_us_to_ticks_ceil64(dit_us(w)));
        if (!hold(&clock, false, 1, w, &m)) break;
        k = keys();
        mark = following(&m, k);
    }
}

/* Keep ownership through the first word pause. Input arriving from a
 * running PC macro is discarded during this time. */
static void finish_automatic(void)
{
    if (!first_contact) return;
    unsigned k = first_contact;
    first_contact = 0;
    while (k_uptime_ticks() < first_deadline && !atomic_get(&cancel)) {
        service_usb();
        k_msleep(1);
    }
    while (!atomic_get(&cancel)) {
        if(atomic_get(&key_line)) bridge_reset();
        manual(k);
        key_output(false);
        int64_t until = k_uptime_ticks() +
            k_us_to_ticks_ceil64(4 * dit_us(tr_speed(false)));
        do {
            service_usb();
            check_paddle_pause();
            k = keys();
            if (k || atomic_get(&cancel)) break;
            k_msleep(1);
        } while (k_uptime_ticks() < until);
        check_paddle_pause();
        if (!k) break;
    }
    while (atomic_get(&cancel) && keys()) {
        service_usb();
        k_msleep(1);
    }
    set_takeover(&host, false);
    atomic_clear(&break_active);
}

static void play(const char *text)
{
    unsigned w = tr_speed(true), gap = 0;
    struct timing clock = { .end = k_uptime_ticks() };
    for (; *text; ++text) {
        if (*text == ' ') {
            if (gap) { gap = 7; screen_char(32); }
            continue;
        }
        for (const char *p = pattern(*text); *p; ++p) {
            if (gap && !hold(&clock, false, gap, w, NULL)) return;
            if (!hold(&clock, true, *p == '-' ? 3 : 1, w, NULL)) return;
            gap = 1;
        }
        screen_char(*text);
        gap = 3;
    }
}

static void send_host(void)
{
    struct timing clock = { .end = k_uptime_ticks() };
    unsigned previous = 0;
    host.playing = true;
    while (host.count && !host.paused && !host.abort && !atomic_get(&cancel)) {
        unsigned w = tr_speed(true);
        if (w != previous) clock.remainder = 0;
        previous = w;
        char c = pop_host(&host);
        if (c == ' ') {
            if (!hold(&clock, false, 4, w, NULL)) break;
        } else {
            const char *p = pattern(c);
            for (; *p; ++p) {
                if (!hold(&clock, true, *p == '-' ? 3 : 1, w, NULL)) goto done;
                if (!hold(&clock, false, p[1] ? 1 : 3, w, NULL)) goto done;
            }
        }
        screen_char(c);
        host_echo(&host, c);
    }
done:
    key_output(false);
    if (atomic_get(&cancel)) host.count = 0;
    host.playing = host.abort = false;
    report(&host, false);
}

/* Only the CW thread owns the LED and PWM. */
static void run_tune(void)
{
    if (!atomic_cas(&active, 0, 1)) {
        host.tune = false;
        report(&host, false);
        return;
    }
    atomic_clear(&cancel);
    atomic_set(&tuning, 1);
    int64_t end = k_uptime_get() + 100000;
    key_output(true);
    while (host.tune && !atomic_get(&cancel) && !physical_keys() &&
           k_uptime_get() < end) {
        k_msleep(1);
        service_usb();
    }
    key_output(false);
    host.tune = false;
    atomic_clear(&tuning);
    report(&host, false);
    /* A paddle used for cancellation must not generate a stray element. */
    while (physical_keys()) {
        service_usb();
        k_msleep(1);
    }
    atomic_clear(&active);
}

int hamlab_usb_start(void);

int main(void)
{
    struct message m;
    atomic_clear(&tx_enabled);
    int rc=safety_start();
    if(rc) return rc;
    rc = hamlab_usb_start();
    if (rc) return rc;
    if (!gpio_is_ready_dt(&led) || gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE))
        return -ENODEV;
    if (!device_is_ready(pins) || !device_is_ready(tone_dev)) return -ENODEV;
    rc = gpio_pin_configure(pins, 14, GPIO_INPUT | GPIO_PULL_UP);
    if (rc) return rc;
    rc = gpio_pin_configure(pins, 13, GPIO_INPUT | GPIO_PULL_UP);
    if (rc) return rc;
    rc = gpio_pin_configure(pins,2,GPIO_INPUT | GPIO_PULL_UP);
    if (rc) return rc;
    atomic_set(&save_result,restore_settings());
    rc = start_audio();
    if (rc) {
        center10 = 0;
        atomic_set(&pwm_error, rc);
    }
    key_output(false);
    atomic_set(&ready, 1);
    for (;;) {
        service_usb();
        bridge_poll();
        panel_poll();
        if (atomic_get(&shell_letter)) {
            int request=atomic_set(&shell_letter,0);
            if(request>=TR_ON) {
                atomic_set(&cmd_result,tr_apply(request));
                k_sem_give(&cmd_ack);
                continue;
            }
            if(request==FLASH_INSPECT || request==FLASH_RESET) {
                int result=flash_execute(request);
                atomic_set(&cmd_result,result);
                k_sem_give(&cmd_ack);
                continue;
            }
            if(request>=128) {
                int rc_cfg=bridge_configure(request&3,(request>>2)&3);
                atomic_set(&cmd_result,rc_cfg);
                k_sem_give(&cmd_ack);
                continue;
            }
            char letter=(char)request;
            int page=atomic_get(&menu_page);
            if (letter && (page==OPERATE || page==COMMAND_PAGE ||
                (page==QUERY_PAGE && can_query(letter))) && !host.tune && !host.count && !keys() && !wait_release &&
                !decoder.len && atomic_cas(&active,0,1)) {
                atomic_clear(&cancel);
                if (!host.menu) change_page(COMMAND_PAGE);
                atomic_clear(&cmd_result);
                k_sem_give(&cmd_ack);
                menu_letter(letter);
                atomic_clear(&active);
                continue;
            }
            atomic_set(&cmd_result,1);
            k_sem_give(&cmd_ack);
        }
        if(wait_release) {
            if(!keys()) wait_release=false;
            k_msleep(2);
            continue;
        }
        check_paddle_pause();
        if (atomic_get(&menu_page)==SPEED_PAGE ||
            atomic_get(&menu_page)==ADJUST_PAGE || atomic_get(&menu_page)==TUNE_PAGE) {
            k_msleep(2);
            continue;
        }
        if (host.tune) {
            decoder = (struct decoder){0};
            run_tune();
            continue;
        }
        if (host.count && !host.paused && atomic_cas(&active, 0, 1)) {
            atomic_clear(&cancel);
            atomic_clear(&late);
            decoder = (struct decoder){0};
            atomic_clear(&notice);
            tr_auto=true;
            send_host();
            tr_auto=false;
            finish_automatic();
            atomic_clear(&active);
            continue;
        }
        if (k_msgq_get(&queue, &m, K_MSEC(1)) == 0) {
            if(atomic_get(&key_line)) bridge_reset();
            atomic_clear(&late);
            decoder = (struct decoder){0};
            atomic_clear(&notice);
            if(m.text[0]) {
                tr_auto=true;
                play(m.text);
                key_output(false);
                tr_auto=false;
            }
            else sine_test();
            finish_automatic();
            key_output(false);
            atomic_clear(&active);
            continue;
        }
        unsigned k = keys();
        if (!k || !atomic_cas(&active, 0, 1)) continue;
        atomic_clear(&cancel);
        atomic_clear(&late);
        int page_before=atomic_get(&menu_page);
        check_paddle_pause();
        if(page_before!=atomic_get(&menu_page) || wait_release) {
            atomic_clear(&active);
            continue;
        }
        if (host.menu) last_input=k_uptime_get();
        if(atomic_get(&key_line)) bridge_reset();
        manual(k);
        if (host.menu) last_input=k_uptime_get();
        key_output(false);
        while (atomic_get(&cancel) && keys()) { service_usb(); k_msleep(1); }
        atomic_clear(&active);
    }
}
