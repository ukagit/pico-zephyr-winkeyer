static struct button_state button;
static int64_t last_input, preview_end, carrier_end;
static unsigned held_key;
static bool local_carrier, wait_release;
static int selected_volume(void)
{
    return atomic_get(&audio_route)==OUT_SINE ? atomic_get(&sine_pct) : atomic_get(&volume_pct);
}

static void change_page(int page)
{
    if (preview_end || local_carrier) key_output(false);
    preview_end=0; local_carrier=false;
    decoder=(struct decoder){0};
    host.menu=page!=OPERATE;
    held_key=keys();
    wait_release=page==OPERATE && held_key;
    last_input=k_uptime_get();
    atomic_clear(&cmd_char);
    atomic_set(&menu_page,page);
    atomic_clear(&local_tone);
    atomic_clear(&notice);
}

/* Morse confirmations are local only. Do not feed the USB text parser. */
static void confirmation(const char *text)
{
    if(!text || atomic_get(&quiet_audio)) return;
    bool prev=host.menu;
    host.menu=true;
    unsigned unit=1200/current_speed();
    for(;*text;text++) {
        const char *p=*text=='.'?".-.-.-":pattern(*text);
        if(!p) continue;
        for(;*p;p++) {
            for(int on=1;on>=0;on--) {
                key_output(on);
                int64_t until=k_uptime_get()+unit*(on?(*p=='-'?3:1):(p[1]?1:3));
                while(k_uptime_get()<until) {
                    service_usb();
                    if(keys() || !gpio_pin_get_raw(pins,2) || atomic_get(&cancel)) goto done;
                    k_msleep(1);
                }
            }
        }
    }
done:
    key_output(false);
    host.menu=prev;
}
static void finish_cmd(int label,const char *answer)
{
    confirmation(answer);
    change_page(OPERATE);
    atomic_set(&notice,label);
    atomic_set(&notice_start,k_uptime_get_32());
}

static void menu_letter(char c)
{
    if(c==' ') return;
    last_input=k_uptime_get();
    bool query=atomic_get(&menu_page)==QUERY_PAGE;
    char ans[16];
    if(c=='X') { finish_cmd('X',NULL); return; }
    if(c=='?') { change_page(QUERY_PAGE);return; }
    if(query && !can_query(c)) { atomic_set(&cmd_char,'!'); return; }
    if(strchr("WFVLR",c)) {
        if(!query) {
            change_page(c=='W'?SPEED_PAGE:ADJUST_PAGE);
            atomic_set(&cmd_char,c);
            return;
        }
        local_value(ans,sizeof(ans),c);
        finish_cmd(c,ans);
        return;
    }
    switch(c) {
    case 'A': case 'B': case 'M':
        if(c!='M') set_mode(c=='B');
        finish_cmd('M',atomic_get(&mode_b)?"B":"A");break;
    case 'O':
        if(!query) {
            host.mute=!atomic_get(&quiet_audio);
            apply_quiet(host.mute);
            if(!atomic_get(&pitch)) { host.hz=700; atomic_set(&pitch,700); }
            atomic_set(&muted,host.mute);
        }
        finish_cmd('O',atomic_get(&quiet_audio)?"OFF":"ON");break;
    case 'D':
        if(!query) atomic_set(&verbose_code,!atomic_get(&verbose_code));
        finish_cmd('D',atomic_get(&verbose_code)?"ON":"OFF");break;
    case 'H':
        host.weight=50;atomic_set(&weighting,50);atomic_set(&ratio10,30);
        finish_cmd('H',"OK");break;
    case 'S': {
        key_output(false); k_msleep(12);
        int rc=save_current();
        atomic_set(&save_result,rc);
        finish_cmd('S',rc?"ERR":"OK");break;
    }
    case 'I':
        if(!query) toggle_tx();
        finish_cmd('I',atomic_get(&tx_enabled)?"ON":"OFF");break;
    case 'T':
        if(atomic_get(&tx_enabled)) change_page(TUNE_PAGE);
        else finish_cmd('I',"OFF");
        break;
    case '/': finish_cmd('/',NULL);break;
    case 'C': screen_char(0);finish_cmd('C',NULL);break;
    default: atomic_set(&cmd_char,'!');break;
    }
}

static void adjust_local(char c,int dir,int64_t now)
{
    int v=setting_step(c,local_number(c),dir);
    switch(c) {
    case 'F': host.hz=v;atomic_set(&pitch,v);break;
    case 'V': {
        int pct=(v*100+15)/30;
        if(atomic_get(&audio_route)!=OUT_SINE) atomic_set(&volume_pct,pct);
        if(atomic_get(&audio_route)&OUT_SINE) atomic_set(&sine_pct,pct);
        break;
    }
    case 'W':set_local_speed(v);break;
    case 'R':atomic_set(&ratio10,v);break;
    case 'L':host.weight=v;atomic_set(&weighting,v);break;
    }
    key_output(true);
    int ms=1200/current_speed();
    if(c=='F'||c=='V') ms=120;
    if((c=='L'||c=='R') && dir>0) ms=ms*atomic_get(&ratio10)/10;
    preview_end=now+ms;
}

static void panel_poll(void)
{
    int64_t now=k_uptime_get();
    bool down=gpio_pin_get_raw(pins,2)==0;
    int event=button_event(&button,down,now);
    unsigned k=keys();
    if(preview_end && now>=preview_end) { key_output(false);preview_end=0; }
    if(host.menu && (atomic_get(&cancel) || now-last_input>=10000 ||
                    (local_carrier && now>=carrier_end))) {
        change_page(OPERATE); return;
    }
    if(event) {
        atomic_inc(&button_count);
        if(host.menu) { change_page(OPERATE); return; }
        if(!atomic_get(&active) && !host.tune && !host.count && !k) {
            atomic_clear(&cancel);
            change_page(event==1?SPEED_PAGE:COMMAND_PAGE);
            if(event==1) atomic_set(&cmd_char,'W');
        }
    }
    if(!host.menu) {
        if(k || (uint32_t)now-(uint32_t)atomic_get(&notice_start)>5000) atomic_clear(&notice);
        return;
    }
    if(k) last_input=now;
    int page=atomic_get(&menu_page);
    if(page==TUNE_PAGE) {
        if(down || (k&DIT)) {
            local_carrier=false;atomic_clear(&local_tone);key_output(false);
        } else if(k==DAH && !held_key && !local_carrier) {
            local_carrier=true;carrier_end=now+5000;
            atomic_set(&local_tone,1);key_output(true);
        }
    } else if(page==SPEED_PAGE || page==ADJUST_PAGE) {
        if(!held_key && (k==DIT || k==DAH))
            adjust_local(atomic_get(&cmd_char),k==DIT?-1:1,now);
    }
    held_key=k;
}
