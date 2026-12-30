#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
static inline bool oled_expired(int64_t elapsed, unsigned seconds)
{
    return seconds && elapsed >= (int64_t)seconds * 1000;
}
static inline char cmd_code(const char *arg)
{
    if (!arg || !arg[0] || arg[1]) return 0;
    char c=arg[0];
    if(c>='a' && c<='z') c-='a'-'A';
    return strchr("ABMFWVLRODH/SITCX?",c) ? c : 0;
}
enum { ADJUST_PAGE=3, TUNE_PAGE, QUERY_PAGE };
static inline int range_value(int v,int lo,int hi)
{
    return v<lo ? lo : v>hi ? hi : v;
}
static inline int setting_step(char cmd,int v,int dir)
{
    switch(cmd) {
    case 'F': return range_value(v+10*dir,200,1500);
    case 'V': return range_value(v+dir,0,30);
    case 'R': return range_value(v+dir,13,60);
    case 'L': return range_value(v+dir,10,90);
    case 'W': return range_value(v+dir,10,50);
    default: return v;
    }
}
static inline bool can_query(char c)
{
    return c && strchr("MFVLRWODI",c);
}
/* Two flags in the existing zero-initialized byte. Old settings remain valid. */
enum { NO_OLED=1, QUIET_AUDIO=2 };
struct saved_values {
    uint32_t magic,seq;
    uint16_t hz;
    uint8_t wpm,mode,weight,ratio,buzz,sine,route,edge,mute,verbose,swap,reserved;
    uint32_t check;
};
static inline uint32_t settings_check(const struct saved_values *s)
{
    const unsigned char *p=(const unsigned char *)s;
    uint32_t v=0;
    for(unsigned i=0;i<__builtin_offsetof(struct saved_values,check);i++)
        v=v*31U+p[i];
    return v;
}
static inline bool valid_settings(const struct saved_values *v)
{
    return v->magic==0x484b0701 && v->check==settings_check(v) &&
        v->hz<=4000 && v->wpm>=5 && v->wpm<=60 && v->mode<=1 &&
        v->weight>=10 && v->weight<=90 && v->ratio>=13 && v->ratio<=60 &&
        v->buzz<=100 && v->sine<=100 && v->route<=3 &&
        v->edge<=10 && v->mute<=1 && v->verbose<=1 && v->swap<=1;
}

/* Menu input and audible confirmations stay local. */
static inline bool key_level(bool down,bool enabled,bool menu,bool tune)
{
    return down && enabled && (!menu || tune);
}
