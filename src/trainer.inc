/* Only the CW thread changes profiles, at idle. The shell reads atomic snapshots. */
static int tr_apply(int req)
{
    if(host.menu || host.tune || host.count || host.playing || keys() ||
       decoder.len || wait_release || atomic_get(&active) || atomic_get(&key_down) ||
       atomic_get(&key_line) || atomic_get(&ptt_down)) return -EBUSY;
    if(req==TR_ON || req==TR_OFF) {
        atomic_clear(&tx_enabled);
        safe_drive(KEY_PIN,false);
        safe_drive(PTT_PIN,false);
        atomic_set(&training,req==TR_ON);
        return 0;
    }
    if(!atomic_get(&training)) return -EINVAL;
    atomic_set((req>>24)==3 ? &tr_local : &tr_remote,req);
    return 0;
}

static int tr_command(const struct shell *sh,size_t argc,char **argv)
{
    int req=0;
    if(argc==3 && !strcmp(argv[2],"status")) {
        /* status is also printed after each successful change */
    } else {
        if(argc==3 && !strcmp(argv[2],"on")) req=TR_ON;
        if(argc==3 && !strcmp(argv[2],"off")) req=TR_OFF;
        if(argc==6 && !strcmp(argv[2],"local")) req=tr_request(TR_LOCAL,argv+3);
        if(argc==6 && !strcmp(argv[2],"remote")) req=tr_request(TR_REMOTE,argv+3);
        if(!req) {
            shell_error(sh,"cw trainer on|off|status OR local|remote Hz WPM volume");
            return -EINVAL;
        }
        if(!atomic_get(&ready) || atomic_get(&active)) goto busy;
        k_sem_reset(&cmd_ack);
        if(!atomic_cas(&shell_letter,0,req)) goto busy;
        if(k_sem_take(&cmd_ack,K_MSEC(250))) {
            if(atomic_cas(&shell_letter,req,0)) goto busy;
            if(k_sem_take(&cmd_ack,K_MSEC(50))) return -ETIMEDOUT;
        }
        if(atomic_get(&cmd_result)) goto busy;
    }
    struct tr_profile l=tr_unpack(atomic_get(&tr_local));
    struct tr_profile r=tr_unpack(atomic_get(&tr_remote));
    shell_print(sh,"trainer=%s local=%u,%u,%u remote=%u,%u,%u TX=%d PTT=%d",
        atomic_get(&training)?"on":"off",l.hz,l.wpm,l.volume,r.hz,r.wpm,r.volume,
        (int)atomic_get(&tx_enabled),(int)atomic_get(&ptt_down));
    return 0;
busy:
    shell_error(sh,"Trainer unchanged. Check idle, interface winkey and trainer on");
    return -EBUSY;
}
