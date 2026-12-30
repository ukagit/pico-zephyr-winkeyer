/* Two alternating 4 KiB sectors at the end of the original 2 MiB Pico.
 * Normal saves never erase unrecognized sectors. No writes on boot or host commands. */
#ifdef __ZEPHYR__
#include <zephyr/drivers/flash.h>
#endif
#define SAVE_BASE 0x1fe000

static uint32_t save_seq;
static int newest=-1;
static bool occupied[2];
#if DT_HAS_CHOSEN(zephyr_flash_controller)
#define WK_STORAGE DT_CHOSEN(zephyr_flash_controller)
#else
#define WK_STORAGE DT_PARENT(DT_CHOSEN(zephyr_flash))
#endif
static const struct device *const store_dev=DEVICE_DT_GET(WK_STORAGE);
static uint8_t sector[4096] __aligned(4);
static int read_slot(int slot,struct saved_values *v)
{
    int rc=flash_read(store_dev,SAVE_BASE+slot*4096,sector,sizeof(sector));
    if(rc) return rc;
    memcpy(v,sector,sizeof(*v));
    occupied[slot]=valid_settings(v);
    for(unsigned i=occupied[slot]?sizeof(*v):0;i<sizeof(sector);i++)
        if(sector[i]!=0xff) return -EEXIST;
    return 0;
}
static int restore_settings(void)
{
    if(!device_is_ready(store_dev) || DT_REG_SIZE(DT_CHOSEN(zephyr_flash))!=0x200000)
        return -ENODEV;
    int error=0;
    newest=-1; save_seq=0;
    struct saved_values v[2];
    for(int i=0;i<2;i++) {
        int rc=read_slot(i,&v[i]);
        if(rc) { error=rc; continue; }
        if(occupied[i] && (newest<0 || v[i].seq>save_seq)) {
            newest=i; save_seq=v[i].seq;
        }
    }
    if(newest<0) return error;
    const struct saved_values *s=&v[newest];
    atomic_set(&oled_disabled,!!(s->reserved & NO_OLED));
    atomic_set(&quiet_audio,!!(s->reserved & QUIET_AUDIO));
    set_speed(s->wpm); set_mode(s->mode);
    atomic_set(&pitch,s->hz); atomic_set(&muted,s->mute);
    atomic_set(&weighting,s->weight); atomic_set(&ratio10,s->ratio);
    atomic_set(&verbose_code,s->verbose); atomic_set(&swapped,s->swap);
    atomic_set(&audio_route,s->route); atomic_set(&edge_ms,s->edge);
    atomic_set(&volume_pct,s->buzz); atomic_set(&sine_pct,s->sine);
    host.hz=s->hz;host.mute=s->mute;host.weight=s->weight;host.swap=s->swap;
    return error;
}
static int save_current(void)
{
    if(atomic_get(&save_result)<0) return atomic_get(&save_result);
    struct saved_values v={
        .reserved=(atomic_get(&oled_disabled)?NO_OLED:0) |
                  (atomic_get(&quiet_audio)?QUIET_AUDIO:0),
        .magic=0x484b0701,.seq=save_seq+1,.hz=atomic_get(&pitch),
        .wpm=current_speed(),.mode=atomic_get(&mode_b),.weight=atomic_get(&weighting),
        .ratio=atomic_get(&ratio10),.buzz=atomic_get(&volume_pct),.sine=atomic_get(&sine_pct),
        .route=atomic_get(&audio_route),.edge=atomic_get(&edge_ms),.mute=atomic_get(&muted),
        .verbose=atomic_get(&verbose_code),.swap=atomic_get(&swapped)
    }, verify;
    v.check=settings_check(&v);
    if(!valid_settings(&v)) return -EINVAL;
    int slot=newest==0?1:0;
    int rc=read_slot(slot,&verify);
    if(rc) return rc;
    off_t offset=SAVE_BASE+slot*4096;
    if(occupied[slot]) {
        rc=flash_erase(store_dev,offset,4096);
        if(rc) return rc;
    }
    memset(sector,0xff,256);
    memcpy(sector,&v,sizeof(v));
    rc=flash_write(store_dev,offset,sector,256);
    if(rc) return rc;
    rc=read_slot(slot,&verify);
    if(rc || !occupied[slot] || verify.seq!=v.seq) return -EIO;
    newest=slot;save_seq=v.seq;
    return 0;
}
