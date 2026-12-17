/* WLPIPE.C - see wlpipe.h */
#include <string.h>
#include "wlpipe.h"

void wlp_init(wlp_ring *r, uint8_t *mem, size_t size) { r->buf = mem; r->size = size; r->head = r->tail = 0; }
size_t wlp_used(const wlp_ring *r) { return (r->head + r->size - r->tail) % r->size; }
size_t wlp_free(const wlp_ring *r) { return r->size - 1 - wlp_used(r); }

int wlp_put(wlp_ring *r, const uint8_t *b, size_t n)
{
    if (n > wlp_free(r)) return 0;
    size_t first = r->size - r->head; if (first > n) first = n;
    memcpy(r->buf + r->head, b, first);
    memcpy(r->buf, b + first, n - first);
    r->head = (r->head + n) % r->size;
    return 1;
}

size_t wlp_fill(wlp_ring *r, uint8_t *batch, size_t cap)
{
    size_t n = wlp_used(r); if (n > cap) n = cap;
    size_t first = r->size - r->tail; if (first > n) first = n;
    memcpy(batch, r->buf + r->tail, first);
    memcpy(batch + first, r->buf, n - first);
    r->tail = (r->tail + n) % r->size;
    memset(batch + n, 0, cap - n);
    return n;
}
