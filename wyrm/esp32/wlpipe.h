/* WLPIPE.H - turns WYRMLINK frames into a byte pipe that any wire can carry (SPI batches or UART).
 * SilverClaw Gaming - WYRMSPEAK (GPLv3) - wyrm-esp32 branch.  Portable C (host-tested).
 *
 * SPI moves fixed 4 KB batches both ways at once. Outgoing frames wait in a ring; each batch takes
 * as many bytes as fit and pads the rest with 00. The receiver feeds every byte to wl_feed():
 * padding outside a frame is skipped (the parser waits for A5), and a frame cut at the end of one
 * batch carries on in the next. So frames don't care how the wire chops them.
 */
#ifndef WLPIPE_H
#define WLPIPE_H
#include <stdint.h>
#include <stddef.h>

#define WLP_BATCH 4096           /* one SPI batch, both directions (multiple of 4 for the ESP32 DMA) */

typedef struct {
    uint8_t *buf;
    size_t size, head, tail;     /* head = write, tail = read; one slot kept empty */
} wlp_ring;

void   wlp_init(wlp_ring *r, uint8_t *mem, size_t size);
size_t wlp_used(const wlp_ring *r);
size_t wlp_free(const wlp_ring *r);
/* Whole frames only: returns 1 if all n bytes went in, 0 if there wasn't room (nothing written). */
int    wlp_put(wlp_ring *r, const uint8_t *b, size_t n);
/* Fill one batch: up to cap bytes from the ring, the rest 00. Returns how many real bytes went in. */
size_t wlp_fill(wlp_ring *r, uint8_t *batch, size_t cap);
#endif
