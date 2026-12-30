/* Only the CW thread changes the mapping and drives the two outputs. */
static struct br_guard guard;
static void bridge_reset(void)
{
    guard=(struct br_guard){0};
    atomic_clear(&br_armed);
    gpio_pin_set_raw(pins,PTT_PIN,0);
    atomic_clear(&ptt_down);
}

static int bridge_configure(int key,int ptt)
{
    if(!br_valid(key,ptt)) return -EINVAL;
    if(host.menu || host.count || host.tune || keys() || atomic_get(&active))
        return -EBUSY;
    atomic_clear(&tx_enabled);
    bridge_reset();
    key_output(false);
    host=(struct host){.minimum=10,.span=25,.weight=atomic_get(&weighting),
        .hz=atomic_get(&pitch),.mute=atomic_get(&muted),.swap=atomic_get(&swapped)};
    sync_settings(&host);
    atomic_clear(&connected);
    atomic_clear(&local_wpm);
    atomic_clear(&br_lines);
    atomic_set(&ptt_line,ptt);
    atomic_set(&key_line,key);
    return 0;
}

static void bridge_poll(void)
{
    int key=atomic_get(&key_line), ptt=atomic_get(&ptt_line);
    if(!key) return;
    bool owned=false;
    for(;;) {
        bool lost=atomic_set(&br_lost,0);
        bool valid=atomic_get(&br_valid_usb);
        bool blocked=host.menu || keys() || gpio_pin_get_raw(pins,2)==0 ||
            atomic_get(&shell_letter) || wait_release ||
            (!owned && atomic_get(&active));
        uint32_t dtr=0,rts=0;
        if(valid && (uart_line_ctrl_get(wk,UART_LINE_CTRL_DTR,&dtr) ||
                     uart_line_ctrl_get(wk,UART_LINE_CTRL_RTS,&rts))) {
            lost=true;valid=false;
        }
        unsigned lines=(dtr?BR_DTR:0)|(rts?BR_RTS:0);
        atomic_set(&br_lines,lines);
        if(lost || blocked || !valid || atomic_get(&cancel)) {
            if(lost || (owned && !valid)) atomic_clear(&tx_enabled);
            if(owned) key_output(false);
            bridge_reset();
            if(!host.menu && !atomic_get(&active)) atomic_clear(&cancel);
            break;
        }
        if(!br_step(&guard,k_uptime_get_32(),key,ptt,lines,atomic_get(&tx_enabled),true)){
            atomic_inc(&br_timeouts);
            atomic_clear(&tx_enabled);
            if(owned) key_output(false);
            bridge_reset();
            break;
        }
        atomic_set(&br_armed,guard.armed);
        if(!owned && !guard.down && !guard.ptt) return;
        if(!owned) {
            if(!atomic_cas(&active,0,1)) { bridge_reset();return; }
            owned=true;
            atomic_clear(&notice);
            decoder=(struct decoder){0};
        }
        if(guard.ptt && !atomic_get(&ptt_down)) {
            safe_drive(PTT_PIN,true);
        }
        if(guard.down!=!!atomic_get(&key_down)) key_output(guard.down);
        if(!guard.ptt && atomic_get(&ptt_down)) {
            gpio_pin_set_raw(pins,PTT_PIN,0);atomic_clear(&ptt_down);
        }
        if(!guard.down && !guard.ptt) break;
        k_msleep(1);
        service_usb();
    }
    if(owned) atomic_clear(&active);
}
