/* SEAMTEST.C - WYRMSPEAK seam test: engine -> BYTE's sink -> Sound Blaster
 * SilverClaw Gaming - WYRMSPEAK (fork of eSpeak NG, GPLv3)
 *
 * Runs the real path the resident service will use:
 *   wyrmsnd_start(); wspk_speak(text, wyrmsnd_sink, 0);
 * A  a full line plays at real speed (DMA + IRQ pace the engine, no drops)
 * B  HUSH 1 s into a long line stops the engine and the card at once
 * C  the next line after the hush plays clean (barge-in)
 * Usage: SEAMTEST   (needs DATA\ from the WYRMSPEAK kit, a Sound Blaster, BLASTER set)
 * Tested 2026-12-13 in DOSBox Staging, SB16 A220 I5/I10 D1 H5: all pass.
 */
#include <stdio.h>
#include <time.h>
#include "wyrmspk.h"
#include "wyrmsnd.h"
static clock_t t0; static double hush_after; static int hushed; static clock_t th;
static long fed;
static double now(void){ return (double)(clock()-t0)/CLOCKS_PER_SEC; }
static int my_sink(const short *s, int n, void *c){
    if (hush_after > 0 && !hushed && now() >= hush_after){ wyrmsnd_hush(); hushed = 1; th = clock(); }
    fed += n;
    return wyrmsnd_sink(s, n, c);
}
int main(void){
    const char *l1 = "Hello hero. Welcome to the WYRM 486 M. This is WYRMSPEAK.";
    const char *l2 = "Becca plays the Ember card into the second lane. The Black Dragon wakes, and every clan feels the heat of the flame. Your turn, hero.";
    int r; double t;
    if (wspk_init("DATA") != 22050){ printf("engine fail\n"); return 1; }
    if (wyrmsnd_init()){ printf("snd fail: %s\n", wyrmsnd_err()); return 1; }
    printf("A: speak line 1 through the SB16 (expect ~4.4 s + drain)\n");
    t0 = clock(); fed = 0; hush_after = 0; hushed = 0;
    wyrmsnd_start(); r = wspk_speak(l1, my_sink, 0);
    t = now(); while (wyrmsnd_busy() && now() < 15) ;
    printf("   speak returned %d after %.2f s, audio drained at %.2f s, fed %ld samples (%.2f s)\n", r, t, now(), fed, fed/22050.0);
    printf("B: long line, HUSH at 1.0 s\n");
    t0 = clock(); fed = 0; hush_after = 1.0; hushed = 0;
    wyrmsnd_start(); r = wspk_speak(l2, my_sink, 0);
    printf("   speak returned %d (1=hushed) at %.2f s; hushed at %.2f s; busy after hush=%d\n", r, now(), (double)(th-t0)/CLOCKS_PER_SEC, wyrmsnd_busy());
    printf("C: next line after hush (barge-in)\n");
    t0 = clock(); fed = 0; hush_after = 0; hushed = 0;
    wyrmsnd_start(); r = wspk_speak(l1, my_sink, 0);
    t = now(); while (wyrmsnd_busy() && now() < 15) ;
    printf("   speak returned %d after %.2f s, drained at %.2f s, fed %ld\n", r, t, now(), fed);
    wyrmsnd_close(); wspk_shutdown();
    printf("done\n"); return 0;
}
