/* Included after save.inc. Only the CW thread touches sector[] or flash.
 * The shell reads this snapshot after cmd_ack, never during a transaction. */
enum { FLASH_INSPECT=201, FLASH_RESET=202 };
enum slot_state { SLOT_UNKNOWN, SLOT_EMPTY, SLOT_VALID, SLOT_FOREIGN, SLOT_ERROR };
struct slot_info { enum slot_state state; int error; uint32_t seq; };
static struct slot_info slots[2];

static int flash_request(size_t argc,const char *op,const char *arg)
{
    if(argc==2 && !strcmp(op,"flash")) return FLASH_INSPECT;
    if(argc==3 && !strcmp(op,"factoryreset") && arg && !strcmp(arg,"confirm"))
        return FLASH_RESET;
    return -EINVAL;
}

static int inspect_settings(void)
{
    memset(slots,0,sizeof(slots));
    if(!device_is_ready(store_dev) ||
       DT_REG_SIZE(DT_CHOSEN(zephyr_flash))!=SAVE_BASE+2*sizeof(sector))
        return -ENODEV;
    int error=0;
    for(int i=0;i<2;i++) {
        struct slot_info *s=&slots[i];
        struct saved_values v;
        int rc=flash_read(store_dev,SAVE_BASE+i*sizeof(sector),sector,sizeof(sector));
        if(rc) {
            s->state=SLOT_ERROR;
            s->error=rc;
            error=rc;
            continue;
        }
        memcpy(&v,sector,sizeof(v));
        bool valid=valid_settings(&v);
        size_t j=valid?sizeof(v):0;
        while(j<sizeof(sector) && sector[j]==0xff) j++;
        if(j!=sizeof(sector)) s->state=SLOT_FOREIGN;
        else if(valid) { s->state=SLOT_VALID; s->seq=v.seq; }
        else s->state=SLOT_EMPTY;
    }
    return error;
}

static int reset_settings(void)
{
    /* Preflight BOTH reads. Keep the latest valid copy until last. */
    int rc=inspect_settings();
    if(rc) return rc;
    int first=newest==0?1:0;
    for(int n=0;n<2;n++) {
        int i=first^n;
        if(slots[i].state==SLOT_EMPTY) continue;
        off_t offset=SAVE_BASE+i*sizeof(sector);
        rc=flash_erase(store_dev,offset,sizeof(sector));
        if(rc) return rc;
        rc=flash_read(store_dev,offset,sector,sizeof(sector));
        if(rc) return rc;
        for(size_t j=0;j<sizeof(sector);j++)
            if(sector[j]!=0xff) return -EIO;
        slots[i]=(struct slot_info){.state=SLOT_EMPTY};
    }
    newest=-1;
    save_seq=0;
    occupied[0]=occupied[1]=false;
    return 0;
}
