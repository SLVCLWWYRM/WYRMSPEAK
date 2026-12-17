/* WSPKSVC.H - chip 2's speech service: turns WYRMLINK frames into speech.
 * SilverClaw Gaming - WYRMSPEAK (GPLv3).  Portable - the ESP32 app and the host test both use it.
 * HUSH is NOT handled here: it must cut in while a line is speaking, so the link reader calls
 * wspk_hush() itself the moment a HUSH frame (or a new SAY) arrives. */
#ifndef WSPKSVC_H
#define WSPKSVC_H
#include "wyrmlink.h"
#include "../dos/wyrmspk.h"
typedef void (*svc_send_fn)(const uint8_t *bytes, size_t n, void *ctx);
/* Handle one SAY / SET / VOICE frame (SAY blocks until the line is done or hushed). */
void svc_do(const wl_frame *f, WSPK_SINK sink, void *sink_ctx, svc_send_fn send, void *send_ctx);
#endif
