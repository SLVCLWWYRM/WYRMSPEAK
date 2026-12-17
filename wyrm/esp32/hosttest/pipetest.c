/* PIPETEST.C - proves frames survive the SPI batching: random frames (with A5 and 00 bytes inside),
 * cut into 4 KB batches padded with 00, fed to the parser on the other side - every frame must come out whole. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wyrmlink.h"
#include "wlpipe.h"

int main(void)
{
    static uint8_t mem[64 * 1024], batch[WLP_BATCH], fr[WL_MAX_PAYLOAD + 8], pl[WL_MAX_PAYLOAD];
    static uint8_t sentlen[5000]; static uint8_t senttype[5000]; static uint32_t sentsum[5000];
    wlp_ring r; wlp_init(&r, mem, sizeof mem);
    wl_parser p; wl_parser_init(&p);
    srand(486);
    int nsent = 0, nrecv = 0, bad = 0, batches = 0, full = 0; long bytes = 0;
    while (nsent < 3000 || wlp_used(&r)) {
        /* sender: push frames until the ring is full */
        while (nsent < 3000) {
            uint16_t len = (rand() % 5 == 0) ? rand() % WL_MAX_PAYLOAD : rand() % 120;
            uint32_t sum = 0;
            for (int i = 0; i < len; i++) { int k = rand() % 10; pl[i] = k == 0 ? 0xA5 : k == 1 ? 0 : rand(); sum += pl[i] * (i + 1); }
            uint8_t type = (uint8_t)(1 + rand() % 4);
            size_t n = wl_build(fr, type, pl, len);
            if (!wlp_put(&r, fr, n)) { full++; break; }
            senttype[nsent % 5000] = type; sentlen[nsent % 5000] = (uint8_t)len; sentsum[nsent % 5000] = sum; nsent++;
            bytes += n;
        }
        /* the wire: one 4 KB batch */
        wlp_fill(&r, batch, WLP_BATCH); batches++;
        /* receiver */
        for (int i = 0; i < WLP_BATCH; i++) {
            int got = wl_feed(&p, batch[i]);
            if (got == -1) bad++;
            if (got == 1) {
                uint32_t sum = 0; for (int k = 0; k < p.f.len; k++) sum += p.f.payload[k] * (k + 1);
                if (p.f.type != senttype[nrecv % 5000] || (uint8_t)p.f.len != sentlen[nrecv % 5000] || sum != sentsum[nrecv % 5000]) bad++;
                nrecv++;
            }
        }
    }
    printf("pipe: %d frames sent, %d came out whole and in order, %d bad, %d batches of 4 KB, %ld bytes (%.0f%% of the wire used)\n",
           nsent, nrecv, bad, batches, bytes, 100.0 * bytes / ((double)batches * WLP_BATCH));
    printf("      at 10 MHz a 4 KB batch takes %.1f ms -> about %.0f KB/s each way when full\n",
           WLP_BATCH * 8 / 10000.0, WLP_BATCH / (WLP_BATCH * 8 / 10e6) / 1024 * 0.8);
    puts(nrecv == nsent && bad == 0 ? "PIPE PASSED" : "PIPE FAILED");
    return !(nrecv == nsent && bad == 0);
}
