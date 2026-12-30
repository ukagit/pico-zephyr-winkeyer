/* Run on the main CW thread. Do not block a live CW or DMA transfer. */
static int flash_execute(int request)
{
    if(request!=FLASH_INSPECT && request!=FLASH_RESET) return -EINVAL;
    if(host.menu || host.tune || host.count || host.open || keys() ||
       atomic_get(&key_down) || atomic_get(&ptt_down) || dma_running ||
       atomic_get(&key_line) || atomic_get(&safety_pending) ||
       (request==FLASH_RESET && atomic_get(&tx_enabled)) ||
       !atomic_cas(&active,0,1)) return -EBUSY;
    int rc;
    if(request==FLASH_RESET) {
        rc=reset_settings();
        atomic_set(&save_result,rc);
    } else rc=inspect_settings();
    atomic_clear(&active);
    return rc;
}

static int flash_command(const struct shell *sh,size_t argc,char **argv)
{
    int req=flash_request(argc,argv[1],argc==3?argv[2]:NULL);
    if(req<0) {
        shell_print(sh,"cw flash reads only. cw factoryreset confirm permanently erases");
        shell_print(sh,"0x1FE000..0x1FFFFF including unknown data. TX OFF required.");
        return -EINVAL;
    }
    if(!atomic_get(&ready) || atomic_get(&active) || atomic_get(&key_line))
        goto busy;
    k_sem_reset(&cmd_ack);
    if(!atomic_cas(&shell_letter,0,req)) goto busy;
    if(k_sem_take(&cmd_ack,K_MSEC(500))) {
        if(atomic_cas(&shell_letter,req,0)) goto busy;
        /* Once claimed, wait for the real result. No late erase after a timeout. */
        k_sem_take(&cmd_ack,K_FOREVER);
    }
    int rc=atomic_get(&cmd_result);
    if(rc==1 || rc==-EBUSY) goto busy;
    if(req==FLASH_INSPECT && rc!=-ENODEV) {
        static const char *const names[]={"UNKNOWN","EMPTY","VALID","FOREIGN","ERROR"};
        for(int i=0;i<2;i++) {
            const struct slot_info *s=&slots[i];
            shell_print(sh,"%c 0x%06X %s seq=%u err=%d",'A'+i,
                (unsigned)(SAVE_BASE+i*sizeof(sector)),names[s->state],
                (unsigned)s->seq,s->error);
        }
        shell_print(sh,"flash=%d",(int)atomic_get(&save_result));
        if(slots[0].state==SLOT_FOREIGN || slots[1].state==SLOT_FOREIGN)
            shell_print(sh,"FOREIGN: unknown or damaged data. Check before erasing.");
    }
    if(rc) {
        shell_error(sh,"Flash operation failed (%d). Check cw flash before retrying.",rc);
        return rc;
    }
    if(req==FLASH_RESET)
        shell_print(sh,"Settings erased and verified. Restart before saving to use defaults.");
    return 0;
busy:
    shell_error(sh,"Use idle WinKey mode, close host, release paddles. Reset requires TX OFF.");
    return -EBUSY;
}
