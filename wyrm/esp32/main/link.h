/* LINK.H - chip 2's end of the wire to chip 1. Pick the wire with LINK_USE_SPI (default 1).
 *   SPI  (the real build): chip 1 is the SPI boss; chip 2 answers. ~1 MB/s - books, game loads, movie frames.
 *   UART (bench only):     921600 baud, ~0.09 MB/s - handy to watch with a USB-serial adapter.
 * The messages (WYRMLINK frames) are the same on both.
 */
#ifndef LINK_H
#define LINK_H
#include <stdint.h>
#include <stddef.h>
#ifndef LINK_USE_SPI
#define LINK_USE_SPI 1
#endif
typedef void (*link_rx_fn)(const uint8_t *b, size_t n);   /* bytes from chip 1, in order */
void link_start(link_rx_fn rx);                            /* starts the link task */
void link_send(const uint8_t *b, size_t n, void *ctx);     /* queue one whole frame for chip 1 (waits if full) */
#endif
