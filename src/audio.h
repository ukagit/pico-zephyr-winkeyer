#pragma once
#include <stdint.h>
#include <stdbool.h>

/* One DDS sample per PWM wrap. Q15 carrier and half-Hann lookup. */
#define AUDIO_RATE 31250U
struct oscillator {
    uint32_t phase, ramp;
};
static const int16_t sine_lut[256] = {
    0, 804, 1608, 2410, 3212, 4011, 4808, 5602,
    6393, 7179, 7962, 8739, 9512, 10278, 11039, 11793,
    12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
    18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
    23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
    27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
    30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971,
    32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757,
    32767, 32757, 32728, 32678, 32609, 32521, 32412, 32285,
    32137, 31971, 31785, 31580, 31356, 31113, 30852, 30571,
    30273, 29956, 29621, 29268, 28898, 28510, 28105, 27683,
    27245, 26790, 26319, 25832, 25329, 24811, 24279, 23731,
    23170, 22594, 22005, 21403, 20787, 20159, 19519, 18868,
    18204, 17530, 16846, 16151, 15446, 14732, 14010, 13279,
    12539, 11793, 11039, 10278, 9512, 8739, 7962, 7179,
    6393, 5602, 4808, 4011, 3212, 2410, 1608, 804,
    0, -804, -1608, -2410, -3212, -4011, -4808, -5602,
    -6393, -7179, -7962, -8739, -9512, -10278, -11039, -11793,
    -12539, -13279, -14010, -14732, -15446, -16151, -16846, -17530,
    -18204, -18868, -19519, -20159, -20787, -21403, -22005, -22594,
    -23170, -23731, -24279, -24811, -25329, -25832, -26319, -26790,
    -27245, -27683, -28105, -28510, -28898, -29268, -29621, -29956,
    -30273, -30571, -30852, -31113, -31356, -31580, -31785, -31971,
    -32137, -32285, -32412, -32521, -32609, -32678, -32728, -32757,
    -32767, -32757, -32728, -32678, -32609, -32521, -32412, -32285,
    -32137, -31971, -31785, -31580, -31356, -31113, -30852, -30571,
    -30273, -29956, -29621, -29268, -28898, -28510, -28105, -27683,
    -27245, -26790, -26319, -25832, -25329, -24811, -24279, -23731,
    -23170, -22594, -22005, -21403, -20787, -20159, -19519, -18868,
    -18204, -17530, -16846, -16151, -15446, -14732, -14010, -13279,
    -12539, -11793, -11039, -10278, -9512, -8739, -7962, -7179,
    -6393, -5602, -4808, -4011, -3212, -2410, -1608, -804,
};
static const uint16_t rise_lut[129] = {
    0, 5, 20, 44, 79, 123, 177, 241,
    315, 398, 491, 593, 705, 827, 958, 1098,
    1247, 1406, 1573, 1749, 1935, 2128, 2331, 2542,
    2761, 2989, 3224, 3468, 3719, 3978, 4244, 4518,
    4799, 5087, 5381, 5682, 5990, 6304, 6624, 6950,
    7282, 7619, 7961, 8308, 8661, 9018, 9379, 9745,
    10114, 10487, 10864, 11245, 11628, 12014, 12403, 12794,
    13188, 13583, 13980, 14378, 14778, 15179, 15580, 15982,
    16384, 16786, 17188, 17589, 17990, 18390, 18788, 19185,
    19580, 19974, 20365, 20754, 21140, 21523, 21904, 22281,
    22654, 23023, 23389, 23750, 24107, 24460, 24807, 25149,
    25486, 25818, 26144, 26464, 26778, 27086, 27387, 27681,
    27969, 28250, 28524, 28790, 29049, 29300, 29544, 29779,
    30007, 30226, 30437, 30640, 30833, 31019, 31195, 31362,
    31521, 31670, 31810, 31941, 32063, 32175, 32277, 32370,
    32453, 32527, 32591, 32645, 32689, 32724, 32748, 32763,
    32768,
};
static inline uint32_t edge_step(unsigned ms)
{
    if (!ms) return 65536;
    unsigned samples = (ms * AUDIO_RATE + 500) / 1000;
    return (65536 + samples - 1) / samples;
}

static inline uint32_t phase_step(unsigned hz)
{
    return (uint32_t)((((uint64_t)hz << 32) + AUDIO_RATE/2) / AUDIO_RATE);
}

/* Signed Q15 sample, no floating point or division in the ISR. */
static inline int audio_sample(struct oscillator *o, bool down, uint32_t step,
                               uint32_t edge, bool square)
{
    if (down) {
        o->ramp += edge;
        if (o->ramp > 65536) o->ramp = 65536;
    } else {
        o->ramp = o->ramp > edge ? o->ramp - edge : 0;
    }
    if (!o->ramp) {
        o->phase = 0;
        return 0;
    }
    int v = square ? ((o->phase >> 31) ? -32767 : 32767) : sine_lut[o->phase >> 24];
    o->phase += step;
    return v * (int)rise_lut[o->ramp >> 9] / 32768;
}

enum audio_route { OUT_OFF = 0, OUT_BUZZ = 1, OUT_SINE = 2, OUT_BOTH = 3 };

/* One pulse per audio cycle. No high-frequency carrier on GP12. */
static inline unsigned buzz_width(unsigned period,unsigned pct)
{
    return (period*pct+100U)/200U;
}

#ifndef HAMLAB_PWM_HZ
#define HAMLAB_PWM_HZ 125000U
#endif
#if HAMLAB_PWM_HZ != 31250 && HAMLAB_PWM_HZ != 62500 && HAMLAB_PWM_HZ != 125000
#error "Unsupported GP10 PWM rate"
#endif
#define SINE_PWM_NS (1000000000U/HAMLAB_PWM_HZ)
#define SINE_REPEAT (HAMLAB_PWM_HZ/AUDIO_RATE)
#define SINE_BLOCK 32U
#define SINE_WORDS (SINE_BLOCK*SINE_REPEAT)
#define SINE_BLOCK_US (SINE_BLOCK * 1000000U / AUDIO_RATE)

static inline void render_sine(uint32_t *dst, struct oscillator *osc, bool on,
                               uint32_t step,uint32_t edge,int gain,int center)
{
    for(unsigned i=0;i<SINE_BLOCK;i++) {
        int sample=audio_sample(osc,on,step,edge,false);
        uint32_t level=(uint32_t)(center+sample*gain/32768);
        for(unsigned j=0;j<SINE_REPEAT;j++) dst[i*SINE_REPEAT+j]=level;
    }
}

struct sine_stats {
    uint32_t previous, blocks, max_us, over1536;
};
static inline void measure_sine(volatile struct sine_stats *s,uint32_t now)
{
    if (s->blocks) {
        uint32_t gap=now-s->previous;
        if (gap>s->max_us) s->max_us=gap;
        if (gap>SINE_BLOCK_US*3/2) s->over1536++;
    }
    s->previous=now;
    s->blocks++;
}

static inline const char *route_name(unsigned route)
{
    switch(route) {
    case OUT_SINE: return "sine";
    case OUT_BUZZ: return "buzzer";
    case OUT_BOTH: return "both";
    default: return "off";
    }
}
static inline unsigned sine_route(unsigned route,bool on)
{
    return on ? route | OUT_SINE : route & OUT_BUZZ;
}
static inline unsigned idle_level(unsigned route,unsigned center)
{
    return (route & OUT_SINE) ? center : 0;
}
