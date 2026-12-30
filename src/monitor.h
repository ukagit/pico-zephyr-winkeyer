#pragma once
#include <stdint.h>
struct wk_event {
    uint32_t ms;
    uint8_t tx, byte, cmd, need, opened, full;
};

/* Snapshot before the parser consumes a byte. Never read live parser state
 * from the output thread. */
static inline const char *wk_label(const struct wk_event *e)
{
    unsigned b = e->byte;
    if (e->tx == 2) return "TIMEOUT missing parameter";
    if (e->tx) {
        if (e->tx == 4) return b == 32 ? "PADDLE SPACE" : "PADDLE ECHO";
        if (b == 0xc2 && e->tx != 3) return "PADDLE SOURCE";
        if (e->tx == 3) return "ECHO TEST";
        if ((b & 0xc0) == 0x80) return "POT OFFSET";
        if (b == 23) return "REV 23";
        if (b == 0xc8) return "TUNE ACTIVE";
        if (b == 0xc0) return "READY";
        if (b == 0xc6) return "BUSY BREAKIN";
        if (b == 0xc4) return "BUSY";
        if (b == 0xc5) return "BUSY XOFF";
        return "CHAR ECHO";
    }
    if (e->need) {
        switch (e->cmd) {
        case 0:
            switch (b) {
            case 2: return "HOST OPEN";
            case 3: return "HOST CLOSE";
            case 4: return "ECHO TEST";
            default: return "ADMIN ignored";
            }
        case 255: return "ECHO DATA";
        case 15: {
            static const char *const fields[] = {
                "MODE", "SPEED", "TONE DIV", "WEIGHT", "LEAD ignored", "TAIL ignored",
                "POT MIN", "POT RANGE", "EXT ignored", "COMP ignored", "FARN ignored",
                "SAMPLE ignored", "RATIO fixed", "PINCFG tone", "RESERVED"
            };
            if (e->need == 14 && !b) return "SPEED POT";
            return e->need <= 15 ? fields[15 - e->need] : "INVALID";
        }
        case 1: return "TONE DIV";
        case 3: return "WEIGHT";
        case 9: return "PINCFG tone";
        case 2: if (!b) return "SPEED POT";
                return b >= 5 && b <= 60 ? "WPM" : "WPM ignored";
        case 5: return e->need == 3 ? "POT MIN" :
                       e->need == 2 ? "POT RANGE" : "POT RESERVED";
        case 6: return b == 1 ? "PAUSE ON" : "PAUSE OFF";
        case 11: return b == 1 ? "TUNE ON request" : b ? "INVALID" : "TUNE OFF";
        case 14: return "MODE bits";
        default: return "ARG ignored";
        }
    }
    if (!b) return "ADMIN";
    if (!e->opened) return "CLOSED ignored";
    switch (b) {
    case 1: return "SIDETONE";
    case 3: return "WEIGHTING";
    case 9: return "PINCFG";
    case 2: return "SPEED";
    case 5: return "SETUP POT";
    case 6: return "PAUSE";
    case 7: return "GET POT";
    case 10: return "CLEAR";
    case 11: return "KEY IMMEDIATE";
    case 14: return "MODE";
    case 15: return "LOAD DEFAULTS";
    case 21: return "STATUS";
    }
    if (b < 32) return "CMD ignored";
    if (b == 32 || b == 45 || b == 46 || b == 44 || b == 47 || b == 63 || b == 61 || b == 43 || (b >= '0' && b <= '9') || (b >= 'A' && b <= 'Z') ||
        (b >= 'a' && b <= 'z')) return e->full ? "FULL dropped" : "TEXT";
    return "BYTE ignored";
}
