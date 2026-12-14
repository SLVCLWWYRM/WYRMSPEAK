/* WYRMSPK.C - the WYRMSPEAK engine API (step 2)
 * SilverClaw Gaming - WYRMSPEAK (fork of eSpeak NG, GPLv3)
 *
 * A thin layer over eSpeak NG's synchronous mode. See WYRMSPK.H.
 * The "stop talking now" hook: eSpeak NG stops a line cleanly when the
 * sample callback returns non-zero (it runs SpeakNextClause(2) and
 * resets), so hush is just a flag the callback checks on every chunk.
 */
#include <string.h>
#include <espeak-ng/speak_lib.h>
#include "wyrmspk.h"

#define WSPK_BUFFER_MS 60          /* chunk size = eSpeak NG minimum */

static volatile int hush_flag;     /* set by wspk_hush(), maybe from an ISR */
static volatile int busy_flag;
static int stopped;                /* this line was cut short */
static int started;
static WSPK_SINK cur_sink;
static void *cur_ctx;

static int on_samples(short *samples, int count, espeak_EVENT *events)
{
    (void)events;
    if (hush_flag) { stopped = 1; return 1; }  /* stop now */
    if (samples == NULL || count <= 0) return 0;
    if (cur_sink && cur_sink(samples, count, cur_ctx)) { stopped = 1; return 1; }
    if (hush_flag) { stopped = 1; return 1; }
    return 0;
}

int wspk_init(const char *datadir)
{
    int rate = espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, WSPK_BUFFER_MS, datadir, 0);
    if (rate <= 0) return 0;
    espeak_SetSynthCallback(on_samples);
    if (espeak_SetVoiceByName("en") != EE_OK) return 0;
    started = 1;
    return rate;
}

int wspk_speak(const char *text, WSPK_SINK sink, void *ctx)
{
    espeak_ERROR r;
    if (!started || text == NULL) return WSPK_ERROR;
    hush_flag = 0;                 /* a new line replaces any old one */
    stopped = 0;
    cur_sink = sink;
    cur_ctx = ctx;
    busy_flag = 1;
    r = espeak_Synth(text, strlen(text) + 1, 0, POS_CHARACTER, 0,
                     espeakCHARS_AUTO, NULL, NULL);
    busy_flag = 0;
    cur_sink = NULL;
    hush_flag = 0;
    if (stopped) return WSPK_HUSHED;
    return (r == EE_OK) ? WSPK_DONE : WSPK_ERROR;
}

void wspk_hush(void)   { hush_flag = 1; }
int  wspk_busy(void)   { return busy_flag; }

int wspk_set_rate(int wpm)    { return espeak_SetParameter(espeakRATE, wpm, 0) == EE_OK ? 0 : -1; }
int wspk_set_pitch(int p)     { return espeak_SetParameter(espeakPITCH, p, 0) == EE_OK ? 0 : -1; }
int wspk_set_volume(int v)    { return espeak_SetParameter(espeakVOLUME, v, 0) == EE_OK ? 0 : -1; }
int wspk_set_voice(const char *name) { return espeak_SetVoiceByName(name) == EE_OK ? 0 : -1; }

void wspk_shutdown(void)
{
    if (started) espeak_Terminate();
    started = 0;
}
