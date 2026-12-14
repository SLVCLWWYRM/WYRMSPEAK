/* ============================================================================
 * WYRMSND - WYRMSPEAK Sound Blaster output + INSTANT HUSH   (BYTE lane)
 * SilverClaw Gaming - WYRM486M - 2026-12-13
 *
 * Step 2 of WYRMSPEAK: take 22050 Hz mono samples (the ones bro's engine
 * produces) and play them on the Sound Blaster via auto-init DMA, with a
 * HUSH that FLUSHES the DMA buffer instantly (not drain) - the core
 * accessibility move from the contract.
 *
 * This is the "card side" the contract assigns to BYTE. bro's engine feeds
 * samples; this plays them and can cut them dead the moment a key moves.
 *
 * FIRST DRAFT FOR THE IRON: built to the SB16/Vibra (the AST's CT4170).
 * Build with Open Watcom + DOS/4GW (same as bro's step 1) and test on the
 * real card. Points marked [VERIFY] are the ones to watch on hardware.
 * ==========================================================================*/
#ifndef WYRMSND_H
#define WYRMSND_H

typedef short  s16;     /* one 16-bit signed mono sample */
typedef unsigned char u8;

/* return 0 = ok, non-zero = error (see wyrmsnd_err) */
int  wyrmsnd_init(void);          /* read BLASTER env, reset DSP, hook IRQ   */
void wyrmsnd_close(void);         /* unhook IRQ, free DMA buffer, DSP reset  */

/* Streaming model (how the resident service will drive it):
 *   wyrmsnd_start()   - begin playback (silence until fed)
 *   wyrmsnd_feed()    - hand it the next block of speech samples
 *   wyrmsnd_busy()    - non-zero while samples remain to play
 *   wyrmsnd_hush()    - STOP NOW: flush DMA, drop queued samples, go silent
 */
void wyrmsnd_start(void);
void wyrmsnd_feed(const s16 *samples, unsigned count);
unsigned wyrmsnd_room(void);      /* free sample slots in the speech queue   */
int  wyrmsnd_busy(void);
void wyrmsnd_hush(void);          /* the instant-hush / DMA-flush            */

/* THE SEAM to bro's engine.  Matches his WSPK_SINK typedef exactly:
 *   typedef int (*WSPK_SINK)(const short *samples, int count, void *ctx);
 * The resident service calls  wspk_speak(text, wyrmsnd_sink, 0);  and the
 * engine hands each ~60 ms chunk straight to this.  It copies into the DMA
 * queue, BLOCKS (paces the engine to real time) when the queue is full, and
 * returns non-zero the instant a HUSH is requested so the engine stops. */
int  wyrmsnd_sink(const short *samples, int count, void *ctx);

const char *wyrmsnd_err(void);    /* last error text, or "" */

/* build flags */
#define WSND_RATE   22050         /* contract rate; matches HELLO.WAV        */
#define WSND_FORCE8 0             /* 8-bit path for old SB/Pro cards.         */
                                  /* NOT WIRED YET: the 16->8-bit unsigned   */
                                  /* convert in refill is still TODO, so this */
                                  /* would play noise. Needs an 8-bit card to */
                                  /* test. Leave 0 on the AST SB16. (bro #6)  */

#endif
