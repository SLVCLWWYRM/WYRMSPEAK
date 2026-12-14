/* WYRMSPK.H - the WYRMSPEAK engine API (step 2)
 * SilverClaw Gaming - WYRMSPEAK (fork of eSpeak NG, GPLv3)
 *
 * This is what BYTE's resident WYRMSPEAK service calls. Games never
 * call this directly: they use BYTE's INT 2Fh call, and the service
 * (GPL, its own program) calls these functions. That keeps the GPL
 * inside WYRMSPEAK and lets closed / paid games stay closed.
 *
 * Sound: the engine never touches a sound card. It hands 16-bit mono
 * samples (22050 Hz) to a SINK function. BYTE's Sound Blaster layer is
 * the sink (it fills the DMA play buffer; HUSH flushes the DMA).
 */
#ifndef WYRMSPK_H
#define WYRMSPK_H

#ifdef __cplusplus
extern "C" {
#endif

/* Results of wspk_speak() */
#define WSPK_DONE     0    /* the whole line was spoken            */
#define WSPK_HUSHED   1    /* stopped early: hush or sink said stop */
#define WSPK_ERROR   -1    /* engine not started, or bad input      */

/* The sink gets each chunk of samples (up to ~60 ms worth).
 * Return 0 to keep going, non-zero to stop this line right now. */
typedef int (*WSPK_SINK)(const short *samples, int count, void *ctx);

/* Start the engine. datadir = the folder holding EN_DICT, PHONDATA...
 * Returns the sample rate (22050), or 0 if it could not start. */
int  wspk_init(const char *datadir);

/* Speak one line (plain text, UTF-8 or ASCII). Runs until the line is
 * done or hushed. Each new line starts fresh (barge-in friendly). */
int  wspk_speak(const char *text, WSPK_SINK sink, void *ctx);

/* Stop the current line as soon as possible. Only sets a flag, so it
 * is safe to call from a keyboard / knob interrupt. The engine stops
 * producing samples at the next chunk (within ~60 ms of audio); BYTE's
 * HUSH also flushes the DMA so the hero hears silence at once. */
void wspk_hush(void);

/* 1 while a line is being spoken (SPEAKING? in BYTE's call). */
int  wspk_busy(void);

/* Settings (saved in the one CFG by BYTE's side). 0 = ok. */
int  wspk_set_rate(int wpm);          /* 80..450, normal 175   */
int  wspk_set_pitch(int pitch);       /* 0..100,  normal 50    */
int  wspk_set_volume(int volume);     /* 0..200,  normal 100   */
int  wspk_set_voice(const char *name);/* "en" to start         */

void wspk_shutdown(void);

#ifdef __cplusplus
}
#endif
#endif
