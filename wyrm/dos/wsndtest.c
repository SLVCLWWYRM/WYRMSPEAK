/* ============================================================================
 * WSNDTEST.C - prove WYRMSND on the iron   (BYTE lane, Step 2 test)
 * SilverClaw Gaming - WYRM486M - 2026-12-13
 *
 * Plays HELLO.WAV (bro's step-1 output: 22050 Hz, mono, 16-bit) through the
 * Sound Blaster using WYRMSND - and if you press a key while it's talking,
 * it calls wyrmsnd_hush() so you can HEAR the instant cut-off. That's the
 * whole accessibility test: speech must die the moment a key moves.
 *
 * Build: WMAKE   (Open Watcom + DOS/4GW)
 * Run on the AST:  WSNDTEST HELLO.WAV
 * ==========================================================================*/
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include "wyrmsnd.h"

int main(int argc, char **argv){
    const char *path = (argc>1)? argv[1] : "HELLO.WAV";
    FILE *f; long n; s16 *buf; unsigned i, chunk;

    f = fopen(path,"rb");
    if (!f){ printf("cannot open %s\n", path); return 1; }
    fseek(f,0,SEEK_END); n = ftell(f); fseek(f,44,SEEK_SET);   /* skip WAV hdr */
    n = (n-44)/2;                                              /* 16-bit samps */
    buf = (s16*)malloc((long)n*sizeof(s16));
    if (!buf){ printf("no mem\n"); fclose(f); return 1; }
    fread(buf,sizeof(s16),n,f); fclose(f);
    printf("loaded %ld samples (%.2f s)\n", n, (double)n/WSND_RATE);

    if (wyrmsnd_init()){ printf("WYRMSND init failed: %s\n", wyrmsnd_err()); free(buf); return 1; }
    printf("Sound Blaster up. Playing - PRESS ANY KEY to test instant hush...\n");

    wyrmsnd_start();
    i = 0; chunk = 1024;
    while (i < (unsigned)n){
        unsigned room, c;
        if (kbhit()){
            getch();
            wyrmsnd_hush();
            printf(">>> HUSHED. Did it cut off instantly?\n");
            goto done;
        }
        room = wyrmsnd_room();                 /* wait for room: real-time, no drops */
        if (room == 0) continue;
        c = (unsigned)n - i;
        if (c > chunk) c = chunk;
        if (c > room)  c = room;
        wyrmsnd_feed(buf+i, c);
        i += c;
    }
    /* let the tail drain */
    while (wyrmsnd_busy()){
        if (kbhit()){ getch(); wyrmsnd_hush(); printf(">>> HUSHED mid-tail.\n"); goto done; }
    }
    printf("spoke to the end (no key pressed).\n");
done:
    wyrmsnd_close();
    free(buf);
    printf("done.\n");
    return 0;
}
