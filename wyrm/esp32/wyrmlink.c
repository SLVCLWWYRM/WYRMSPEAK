/* WYRMLINK.C - see WYRMLINK.H.  SilverClaw Gaming - WYRMSPEAK (GPLv3) */
#include <string.h>
#include "wyrmlink.h"

enum { S_SYNC, S_TYPE, S_LEN0, S_LEN1, S_DATA, S_CHK };

void wl_parser_init(wl_parser *p) { memset(p, 0, sizeof *p); p->state = S_SYNC; }

int wl_feed(wl_parser *p, uint8_t b)
{
    switch (p->state) {
    case S_SYNC: if (b == WL_SYNC) p->state = S_TYPE; return 0;
    case S_TYPE: p->f.type = b; p->chk = b; p->state = S_LEN0; return 0;
    case S_LEN0: p->f.len = b; p->chk ^= b; p->state = S_LEN1; return 0;
    case S_LEN1:
        p->f.len |= (uint16_t)b << 8; p->chk ^= b; p->got = 0;
        if (p->f.len > WL_MAX_PAYLOAD) { p->state = S_SYNC; return -1; }
        p->state = p->f.len ? S_DATA : S_CHK; return 0;
    case S_DATA:
        p->f.payload[p->got++] = b; p->chk ^= b;
        if (p->got == p->f.len) p->state = S_CHK;
        return 0;
    case S_CHK:
        p->state = S_SYNC;
        if (b != p->chk) return -1;
        p->f.payload[p->f.len] = 0;
        return 1;
    }
    p->state = S_SYNC; return -1;
}

size_t wl_build(uint8_t *out, uint8_t type, const void *payload, uint16_t len)
{
    uint8_t chk = type ^ (uint8_t)len ^ (uint8_t)(len >> 8);
    out[0] = WL_SYNC; out[1] = type; out[2] = (uint8_t)len; out[3] = (uint8_t)(len >> 8);
    for (uint16_t i = 0; i < len; i++) { out[4 + i] = ((const uint8_t *)payload)[i]; chk ^= out[4 + i]; }
    out[4 + len] = chk;
    return (size_t)len + 5;
}

size_t wl_build_id(uint8_t *out, uint8_t type, uint16_t id)
{
    uint8_t p[2] = { (uint8_t)id, (uint8_t)(id >> 8) };
    return wl_build(out, type, p, 2);
}
