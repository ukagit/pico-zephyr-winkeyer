/* Original RP2040 Pico, single core. Only the CW thread may assert a pin.
 * USB notification may preempt it to drop both pins. */
static atomic_t safety_pending, safety_events, wdt_ok, vbus;
static const struct device *const watchdog_dev=DEVICE_DT_GET(DT_NODELABEL(wdt0));
static int watchdog_channel;
static uint32_t last_feed;
static int output_result=-ENODEV;

static int outputs_init(void)
{
    if(!device_is_ready(pins)) return -ENODEV;
    int a=gpio_pin_configure(pins,KEY_PIN,GPIO_OUTPUT_LOW);
    int b=gpio_pin_configure(pins,PTT_PIN,GPIO_OUTPUT_LOW);
    output_result=a?a:b;
    return output_result;
}
SYS_INIT(outputs_init,POST_KERNEL,CONFIG_KERNEL_INIT_PRIORITY_DEFAULT);

static int safety_start(void)
{
    if(output_result && outputs_init()) return output_result;
    int rc=gpio_pin_configure(pins,24,GPIO_INPUT);
    if(rc) return rc;
    atomic_set(&vbus,gpio_pin_get_raw(pins,24)>0);
    if(!device_is_ready(watchdog_dev)) return -ENODEV;
    const struct wdt_timeout_cfg cfg={
        .window={.min=0,.max=2000},.flags=WDT_FLAG_RESET_SOC
    };
    watchdog_channel=wdt_install_timeout(watchdog_dev,&cfg);
    if(watchdog_channel<0) return watchdog_channel;
    rc=wdt_setup(watchdog_dev,0);
    if(rc) return rc;
    last_feed=k_uptime_get_32();
    atomic_set(&wdt_ok,1);
    return 0;
}

void hamlab_usb_lost(void);
void hamlab_usb_lost(void)
{
    unsigned lock=irq_lock();
    atomic_set(&safety_pending,1);
    atomic_clear(&tx_enabled);
    gpio_pin_set_raw(pins,KEY_PIN,0);
    gpio_pin_set_raw(pins,PTT_PIN,0);
    atomic_clear(&ptt_down);
    atomic_clear(&br_armed);
    atomic_clear(&br_valid_usb);
    atomic_set(&br_lost,1);
    atomic_set(&cancel,1);
    atomic_inc(&safety_events);
    irq_unlock(lock);
}

static void safe_drive(unsigned pin,bool high)
{
    unsigned lock=irq_lock();
    high=high && !atomic_get(&training) && atomic_get(&wdt_ok) && atomic_get(&ready) &&
         atomic_get(&tx_enabled) && !atomic_get(&safety_pending);
    gpio_pin_set_raw(pins,pin,high);
    if(pin==PTT_PIN) atomic_set(&ptt_down,high);
    irq_unlock(lock);
}

static void toggle_tx(void)
{
    unsigned lock=irq_lock();
    atomic_set(&tx_enabled,!atomic_get(&training) && atomic_get(&wdt_ok) && atomic_get(&ready) &&
        !atomic_get(&safety_pending) && !atomic_get(&tx_enabled));
    irq_unlock(lock);
}

static bool safety_poll(void)
{
    uint32_t now=k_uptime_get_32();
    if(now-last_feed>=100 && atomic_get(&wdt_ok)) {
        if(wdt_feed(watchdog_dev,watchdog_channel)) {
            atomic_clear(&wdt_ok);
            hamlab_usb_lost();
        } else last_feed=now;
    }
    int present=gpio_pin_get_raw(pins,24)>0;
    if(atomic_set(&vbus,present) && !present) hamlab_usb_lost();
    if(!atomic_set(&safety_pending,0)) return false;
    atomic_clear(&tx_enabled);
    atomic_set(&cancel,1);
    atomic_clear(&local_wpm);
    atomic_clear(&connected);
    if(atomic_set(&shell_letter,0)) {
        atomic_set(&cmd_result,1);
        k_sem_give(&cmd_ack);
    }
    decoder=(struct decoder){0};
    first_contact=0;
    atomic_clear(&break_active);
    host=(struct host){.menu=host.menu,.minimum=10,.span=25,
        .weight=atomic_get(&weighting),.hz=atomic_get(&pitch),
        .mute=atomic_get(&muted),.swap=atomic_get(&swapped)};
    sync_settings(&host);
    return true;
}
