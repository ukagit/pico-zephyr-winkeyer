#include <assert.h>
#include <errno.h>
#include "../src/trainer.h"
struct shell { int dummy; };
static struct { int tune,menu,count,playing; } host;
static struct { int len; } decoder;
static int training,tr_local,tr_remote,wait_release,active,key_down,key_line,ptt_down;
static int tx_enabled,ready=1,shell_letter,cmd_result;
#define KEY_PIN 15
#define PTT_PIN 16
#define keys() 0
#define atomic_get(x) (*(x))
#define atomic_set(x,y) (*(x)=(y))
#define atomic_clear(x) (*(x)=0)
#define atomic_cas(x,a,b) (*(x)==(a)?(*(x)=(b),1):0)
#define safe_drive(pin,on) assert(!(on))
#define k_sem_reset(x) ((void)0)
static int service(void);
#define k_sem_take(x,t) service()
#include <stdio.h>
#define shell_print(s,...) ((void)(s),printf(__VA_ARGS__))
#define shell_error(s,...) ((void)(s))
#include "../src/trainer.inc"
static int service(void)
{
    cmd_result=tr_apply(shell_letter);
    shell_letter=0;
    return 0;
}
#define CMD(...) tr_command(NULL,sizeof((char*[]){"cw","trainer",__VA_ARGS__})/sizeof(char*),(char*[]){"cw","trainer",__VA_ARGS__})
int main(void)
{
    tx_enabled=1;
    key_line=1;assert(CMD("on")==-EBUSY);
    key_line=0;assert(!CMD("on") && training && !tx_enabled);
    assert(!CMD("local","700","18","70"));
    assert(!CMD("remote","850","20","60"));
    int saved=tr_remote;
    host.playing=1;assert(CMD("remote","580","17","40")==-EBUSY);
    host.playing=0;assert(saved==tr_remote);
    assert(CMD("remote","850","61","60")==-EINVAL);
    assert(CMD("local","200","5","101")==-EINVAL);
    assert(CMD("local","700x","5","0")==-EINVAL);
    assert(!CMD("remote","580","17","40"));
    struct tr_profile r=tr_unpack(tr_remote),l=tr_unpack(tr_local);
    assert(r.hz==580 && r.wpm==17 && r.volume==40);
    assert(l.hz==700 && l.wpm==18 && l.volume==70);
    assert(!CMD("off") && !training && !tx_enabled);
    puts("");
}
