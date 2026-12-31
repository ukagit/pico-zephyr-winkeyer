#pragma once
#define HAMLAB_VERSION "1.0.1"
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
enum panel_mode { OPERATE, COMMAND_PAGE, SPEED_PAGE };
struct button_state { bool raw, stable, long_sent; int64_t change, press; };

static inline int button_event(struct button_state *b, bool down, int64_t now)
{
    if (b->raw != down) { b->raw=down; b->change=now; }
    if (b->stable != down && now-b->change >= 25) {
        b->stable=down;
        if (!down) {
            if (b->long_sent) return 0;
            /* Use the release edge even if debounce crosses the threshold. */
            return b->change-b->press >= 600 ? 2 : 1;
        }
        b->press=b->change;
        b->long_sent=false;
    }
    if (down && b->stable && !b->long_sent && now-b->press >= 600) {
        b->long_sent=true;
        return 2;
    }
    return 0;
}

static inline unsigned adjust_wpm(unsigned w, int delta)
{
    int next=(int)w+delta;
    return next<5 ? 5 : next>60 ? 60 : (unsigned)next;
}

static inline void append_text(char text[31], char ch)
{
    if (!ch) { text[0]=0; return; }
    if (ch>='a' && ch<='z') ch-='a'-'A';
    unsigned n=strlen(text);
    if (ch==' ' && (!n || text[n-1]==' ')) return;
    if (n==30) { memmove(text,text+1,29); n=29; }
    text[n]=ch; text[n+1]=0;
}

/* Five columns, least significant bit at top. */
static const uint8_t glyphs[][5]={
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {65,65,127,65,65},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
 {3,4,120,4,3},{97,81,73,69,67},
 {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
 {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
 {54,73,73,73,54},{6,73,73,41,30},
 {0,0,0,0,0},{8,8,8,8,8},{8,8,62,8,8},{32,16,8,4,2},
 {0,96,96,0,0},{0,80,48,0,0},{20,20,20,20,20},{2,1,81,9,6}
};
static inline void draw_line(uint8_t *dst, const char *s, unsigned scale)
{
    const char *abc="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -+/.,=?";
    unsigned x=scale==2?5:1;
    for (;*s && x+5*scale<=128;s++,x+=6*scale) {
        const char *q=strchr(abc,*s);
        const uint8_t *g=glyphs[q ? (unsigned)(q-abc) : 43];
        for(unsigned j=0;j<5*scale;j++)
            for(unsigned y=0;y<7*scale;y++)
                if(g[j/scale] & (1u<<(y/scale)))
                    dst[(y/8)*128+x+j] |= 1u<<(y%8);
    }
}

/* SSD1306 bottom two pages. 16 cells, 8 pixels wide, 14 pixels high. */
static inline void draw_ticker(uint8_t *dst, const char *s)
{
    size_t n=strlen(s);
    if(n>16) s+=n-16;
    for(unsigned i=0; s[i]; i++) {
        char symbol[2]={s[i],0};
        uint8_t row[128]={0};
        draw_line(row,symbol,1);
        for(unsigned x=1;x<=5;x++) {
            unsigned bits=0;
            for(unsigned y=0;y<7;y++)
                if(row[x] & (1u<<y)) bits |= 3u << (2*y);
            dst[8*i+x]=bits & 255;
            dst[128+8*i+x]=bits >> 8;
        }
    }
}

/* Centered 3x font, four pages. Six glyphs fit at this scale. */
static inline void draw_speed64(uint8_t *dst, const char *s)
{
    size_t n=strlen(s);
    if(n>6) n=6;
    unsigned left=(128-18*n)/2;
    for(unsigned i=0;i<n;i++) {
        char symbol[2]={s[i],0};
        uint8_t row[128]={0};
        draw_line(row,symbol,1);
        for(unsigned x=0;x<15;x++)
            for(unsigned y=0;y<21;y++)
                if(row[1+x/3] & (1u<<(y/3)))
                    dst[128*((y+5)/8)+left+1+18*i+x] |= 1u<<((y+5)%8);
    }
}

/* Keep 16 cells. Stretch the 5x7 font vertically and widen strokes. */
static inline void draw_text64(uint8_t *dst, const char *s)
{
    size_t n=strlen(s);
    if(n>16) s+=n-16;
    for(unsigned i=0;s[i];i++) {
        char symbol[2]={s[i],0};
        uint8_t row[128]={0};
        draw_line(row,symbol,1);
        for(unsigned x=1;x<=5;x++)
            for(unsigned y=0;y<21;y++)
                if(row[x] & (1u<<(y/3))) {
                    unsigned pos=128*((y+5)/8)+8*i+x;
                    dst[pos] |= 1u<<((y+5)%8);
                    dst[pos+1] |= 1u<<((y+5)%8);
                }
    }
}

static inline void draw_commands64(uint8_t *frame, const char *header)
{
    draw_ticker(frame,header);
    draw_ticker(frame+256,"A/B  IAMBIC");
    draw_ticker(frame+512,"W WPM    C CLEAR");
    draw_ticker(frame+768,"X EXIT");
}

/* Last 24 columns of the unused top page. */
static inline void draw_key_bar(uint8_t *frame, bool down, bool tx)
{
    uint8_t *bar=frame+104;
    unsigned fill=down ? (tx ? 22 : 11) : 0;
    bar[0]=bar[23]=0xff;
    for(unsigned i=1;i<=22;i++) bar[i]=i<=fill ? 0xff : 0x81;
}

/* A single pass in the lower half, independent of the CW text history. */
static inline bool boot_line(char line[17],int64_t elapsed)
{
    static const char message[]="HAMLAB WINKEYER  " HAMLAB_VERSION "   73 DE DL2DBG   ";
    const unsigned last=sizeof(message)-1-16;
    if(elapsed<0 || elapsed>=500+last*115+850) return false;
    unsigned skip=elapsed<=500 ? 0 : (unsigned)(elapsed-500)/115;
    if(skip>last) skip=last;
    memcpy(line,message+skip,16);
    line[16]=0;
    return true;
}
