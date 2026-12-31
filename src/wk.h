#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "morse.h"

struct host {
    bool menu, paused;
    bool takeover, interrupted_pc;
    bool tune, paddle_echo, paddle_source;
    bool open, echo, playing, abort;
    uint8_t cmd, need, status, head, count;
    char data[96];
    unsigned dropped, hz, weight, loads;
    bool swap, pot, mute;
    uint8_t params[15];
    uint8_t minimum, span, pending_min, pending_span;
};
static bool tune_allowed(void);
static void reply(uint8_t b);
static inline void host_echo(const struct host *h, uint8_t c)
{
    /* WinKey serial echo excludes word spaces. */
    if (h->echo && c != 0x20) reply(c);
}
static unsigned current_speed(void);
static void set_speed(unsigned w);
static void set_mode(bool b);
static void sync_settings(const struct host *h);

static inline uint8_t wk_pot_byte(const struct host *h,unsigned w)
{
    unsigned offset=w>h->minimum ? w-h->minimum : 0;
    if(offset>h->span) offset=h->span;
    return 0x80 | (offset>63 ? 63 : offset);
}

static inline void wk_notify_speed(const struct host *h,unsigned w)
{
    if(h->open && w>=h->minimum && w-h->minimum<=h->span && w-h->minimum<=63)
        reply(wk_pot_byte(h,w));
}

static void wk_mode(struct host *h, unsigned b)
{
    h->paddle_echo = (b & 64) != 0;
    h->echo = (b & 4) != 0;
    h->swap = (b & 8) != 0;
    if (!(b & 32)) set_mode(!(b & 16));
}

static void wk_speed(struct host *h, unsigned b)
{
    if (!b) {
        h->pot = true;
        unsigned w = current_speed();
        unsigned hi = h->minimum + h->span;
        if (w < h->minimum) w = h->minimum;
        if (w > hi) w = hi;
        if (w >= 5 && w <= 60) set_speed(w);
    } else if (b >= 5 && b <= 60) {
        h->pot = false;
        set_speed(b);
    }
}

static void wk_tone(struct host *h, unsigned b)
{
    unsigned divider = b & 15;
    if (divider >= 1 && divider <= 10)
        h->hz = (4000 + divider / 2) / divider;
}

static void wk_weight(struct host *h, unsigned b)
{
    if (b >= 10 && b <= 90) h->weight = b;
}

static void wk_defaults(struct host *h)
{
    const uint8_t *d = h->params;
    wk_mode(h, d[0]);
    h->minimum = d[6];
    h->span = d[7];
    wk_speed(h, d[1]);
    wk_tone(h, d[2]);
    wk_weight(h, d[3]);
    h->mute = !(d[13] & 2);
    h->loads++;
    sync_settings(h);
}

static void report(struct host *h, bool force)
{
    uint8_t s = 0xc0 | ((h->paddle_source || h->takeover) ? 2 : 0) | (h->tune ? 8 : 0) | ((h->interrupted_pc || h->count || h->playing) ? 4 : 0) | (h->count > 64);
    if (h->open && (force || h->status != s)) reply(s);
    h->status = s;
}
static inline void set_takeover(struct host *h, bool enabled)
{
    if (enabled) {
        h->interrupted_pc = h->open && (h->playing || h->count);
        h->paused = false;
        h->count = 0;
        h->playing = false;
    } else {
        /* K3NG-style end of an interrupted USB message: C6 then C0.
         * Force the final C6 even when the previous status was identical. */
        if (h->interrupted_pc && h->takeover) report(h, true);
        h->interrupted_pc = false;
    }
    h->takeover = enabled;
    report(h, false);
}

static inline void paddle_reply(struct host *h, char c)
{
    if (!h->open || !h->paddle_echo || !c) return;
    h->paddle_source = true;
    report(h, false);
    reply(c);
    h->paddle_source = false;
    report(h, false);
}

static void flush_host(struct host *h)
{
    h->tune = false;
    h->count = 0;
    h->paused = false;
    h->abort = h->playing;
    report(h, false);
}
static void parse_byte(struct host *h, uint8_t b)
{
    if (h->need) {
        if (h->cmd == 15) h->params[15 - h->need] = b;
        if (h->cmd == 5) {
            if (h->need == 3) h->pending_min = b;
            if (h->need == 2) h->pending_span = b;
            if (h->need == 1) {
                /* Commit only after the unused compatibility byte. */
                h->minimum = h->pending_min;
                h->span = h->pending_span;
            }
        }
        if (--h->need) return;
        switch (h->cmd) {
        case 0:
            if (b == 4) { h->cmd = 0xff; h->need = 1; }
            if (b == 2) {
                h->tune = false;
                h->interrupted_pc = false;
                h->paused = false;
                h->open = true;
                h->echo = false;
                h->status = 0xc0;
                reply(23); /* simulated protocol revision */
            }
            if (b == 3) { h->open = false; h->interrupted_pc = false; flush_host(h); }
            if (b == 2 || b == 3) { h->echo = h->paddle_echo = false; sync_settings(h); }
            break;
        case 0xff: reply(b); break;
        case 1: wk_tone(h, b); break;
        case 2: wk_speed(h, b); break;
        case 3: wk_weight(h, b); break;
        case 6: h->paused = b == 1; return;
        case 9: h->mute = !(b & 2); break;
        case 11:
            if (!b) h->tune = false;
            if (b == 1 && !h->menu && !h->takeover && !h->count && !h->playing && tune_allowed())
                h->tune = true;
            report(h, false);
            return;
        case 14: wk_mode(h, b); break;
        case 15: wk_defaults(h); return;
        default: return;
        }
        sync_settings(h);
        return;
    }
    if (!b) { h->cmd = 0; h->need = 1; return; }
    if (!h->open) return;
    if (b == 7) {
        reply(wk_pot_byte(h,current_speed()));
        return;
    }
    if (b == 10) { flush_host(h); return; }
    if (b == 21) { report(h, true); return; }
    if (b < 32) {
        /* WK1 argument lengths. Ignore unsupported settings as a unit. */
        static const uint8_t args[32] = {
            0,1,1,1,2,3,1,0,0,1,0,1,1,1,1,15,
            1,1,1,0,1,0,1,1,1,1,1,2,1,1,1,0
        };
        h->cmd = b;
        h->need = args[b];
        return;
    }
    if (b == ' ' || pattern(b)) {
        if (h->menu || h->tune || h->takeover) { h->dropped++; return; }
        if (h->count == sizeof(h->data)) { h->dropped++; return; }
        h->data[(h->head + h->count++) % sizeof(h->data)] = b;
        report(h, false);
    }
}
static char pop_host(struct host *h)
{
    char c = h->data[h->head];
    h->head = (h->head + 1) % sizeof(h->data);
    h->count--;
    report(h, false);
    return c;
}
