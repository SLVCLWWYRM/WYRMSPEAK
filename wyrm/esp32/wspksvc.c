/* WSPKSVC.C - see WSPKSVC.H.  SilverClaw Gaming - WYRMSPEAK (GPLv3) */
#include <stdlib.h>
#include "wspksvc.h"
#include "wyrmwords.h"

static void reply(uint8_t type, uint16_t id, svc_send_fn send, void *ctx)
{
    uint8_t buf[8]; size_t n = wl_build_id(buf, type, id);
    if (send) send(buf, n, ctx);
}

void svc_do(const wl_frame *f, WSPK_SINK sink, void *sink_ctx, svc_send_fn send, void *send_ctx)
{
    if (f->type == WL_SAY && f->len >= 2) {
        uint16_t id = (uint16_t)(f->payload[0] | (f->payload[1] << 8));
        static char said[WL_MAX_PAYLOAD * 2];          /* room for the word list to grow the text */
        wyrm_words((const char *)f->payload + 2, said, sizeof said);
        int r = wspk_speak(said, sink, sink_ctx);
        reply(r == WSPK_DONE ? WL_DONE : r == WSPK_HUSHED ? WL_HUSHED : WL_ERROR, id, send, send_ctx);
    } else if (f->type == WL_SET && f->len == 3) {
        int v = (int16_t)(f->payload[1] | (f->payload[2] << 8));
        if (f->payload[0] == WL_SET_RATE) wspk_set_rate(v);
        else if (f->payload[0] == WL_SET_PITCH) wspk_set_pitch(v);
        else if (f->payload[0] == WL_SET_VOLUME) wspk_set_volume(v);
    } else if (f->type == WL_VOICE && f->len > 0) {
        wspk_set_voice((const char *)f->payload);
    }
}
