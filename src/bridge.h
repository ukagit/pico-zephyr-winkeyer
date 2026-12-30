#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum { BR_NONE=0, BR_DTR=1, BR_RTS=2 };
static inline const char *line_name(int line, bool key)
{
    return line==BR_DTR?"dtr":line==BR_RTS?"rts":key?"winkey":"off";
}
static inline int line_id(const char *arg,bool key)
{
    for(int i=0;i<=2;i++) if(!strcmp(arg,line_name(i,key))) return i;
    return -1;
}
static inline bool br_valid(int key,int ptt)
{
    return key>=0 && key<=2 && ptt>=0 && ptt<=2 && (!ptt || (key && key!=ptt));
}
struct br_guard {
    bool armed,prev_tx,waiting,down,ptt;
    uint32_t idle_at,key_at,ptt_at;
};
/* Wait for both assigned inputs to rest for 100 ms before accepting edges.
 * The envelope is monitored even in practice mode. Time is modulo 2^32. */
static inline bool br_step(struct br_guard *s,uint32_t now,int key,int ptt,
                           unsigned lines,bool tx,bool valid)
{
    if(!valid || !key || !br_valid(key,ptt) || tx!=s->prev_tx)
        *s=(struct br_guard){.prev_tx=tx};
    if(!valid || !key || !br_valid(key,ptt)) return true;
    if(!s->armed) {
        if(lines & (key|ptt)) s->waiting=false;
        else if(!s->waiting) {s->waiting=true;s->idle_at=now;}
        else if(now-s->idle_at>=100U) s->armed=true;
        return true;
    }
    bool k=(lines&key)!=0, p=(lines&ptt)!=0;
    if(k && !s->down) s->key_at=now;
    if(p && !s->ptt) s->ptt_at=now;
    if((k && now-s->key_at>=5000U) || (p && now-s->ptt_at>=60000U)) {
        *s=(struct br_guard){0};
        return false;
    }
    s->down=k;
    s->ptt=p && tx;
    if(!tx) s->ptt_at=now;
    return true;
}
