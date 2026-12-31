#pragma once
#include <stdbool.h>
#include <string.h>

/* One positive, atomic shell request. Bits 24..26 select the operation. */
enum { TR_ON=1<<24, TR_OFF=2<<24, TR_LOCAL=3<<24, TR_REMOTE=4<<24 };
struct tr_profile { unsigned hz, wpm, volume; };

static inline int tr_request(int op, char **args)
{
    unsigned v[3]={0};
    for(unsigned i=0;i<3;i++) {
        const char *s=args[i];
        if(!*s) return 0;
        for(;*s;s++) {
            if(*s<'0' || *s>'9') return 0;
            v[i]=10*v[i]+(*s-'0');
            if(v[i]>1500) return 0;
        }
    }
    if(v[0]<200 || v[1]<5 || v[1]>60 || v[2]>100) return 0;
    return op | (int)(v[0]<<13 | v[1]<<7 | v[2]);
}

static inline struct tr_profile tr_unpack(int req)
{
    return (struct tr_profile){(req>>13)&2047,(req>>7)&63,req&127};
}
