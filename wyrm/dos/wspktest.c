/* WSPKTEST.C - WYRMSPEAK engine test, step 1
 * SilverClaw Gaming - WYRMSPEAK (fork of eSpeak NG, GPLv3)
 *
 * Proves the eSpeak NG engine runs on its own: no sound card yet.
 * It speaks a line of text into a .WAV file using the engine's
 * synchronous mode (the engine hands us raw 16-bit samples and we
 * write them out). Step 2 swaps the file for the Sound Blaster.
 *
 * Usage:  WSPKTEST [datadir] [out.wav] ["text to speak"]
 * Default: WSPKTEST DATA HELLO.WAV "Hello hero. Welcome to the WYRM 486 M."
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <espeak-ng/speak_lib.h>

static FILE *wav;
static long nbytes;
static int rate;

static void put32(FILE *f, long v)
{
    fputc((int)(v & 255), f); fputc((int)((v >> 8) & 255), f);
    fputc((int)((v >> 16) & 255), f); fputc((int)((v >> 24) & 255), f);
}
static void put16(FILE *f, int v)
{
    fputc(v & 255, f); fputc((v >> 8) & 255, f);
}

static void wav_header(FILE *f, long data)
{
    fwrite("RIFF", 1, 4, f); put32(f, 36 + data);
    fwrite("WAVEfmt ", 1, 8, f); put32(f, 16);
    put16(f, 1);            /* PCM */
    put16(f, 1);            /* mono */
    put32(f, rate);
    put32(f, (long)rate * 2);
    put16(f, 2);            /* block align */
    put16(f, 16);           /* bits */
    fwrite("data", 1, 4, f); put32(f, data);
}

/* The engine calls this with each chunk of samples. Return 0 = keep going. */
static int on_samples(short *samples, int count, espeak_EVENT *events)
{
    int i;
    (void)events;
    if (samples == NULL) return 0;
    for (i = 0; i < count; i++) put16(wav, samples[i]);
    nbytes += (long)count * 2;
    return 0;
}

int main(int argc, char **argv)
{
    const char *data = argc > 1 ? argv[1] : "DATA";
    const char *out  = argc > 2 ? argv[2] : "HELLO.WAV";
    const char *text = argc > 3 ? argv[3] :
        "Hello hero. Welcome to the WYRM 486 M. This is WYRMSPEAK.";

    printf("WYRMSPEAK test - eSpeak NG engine, synchronous mode\n");
    printf("data: %s   out: %s\n", data, out);

    rate = espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 500, data, 0);
    if (rate <= 0) {
        printf("ERROR: engine did not start (check the data folder)\n");
        return 1;
    }
    printf("engine up, sample rate %d Hz\n", rate);

    if (espeak_SetVoiceByName("en") != EE_OK) {
        printf("ERROR: English voice not found in data folder\n");
        return 2;
    }

    wav = fopen(out, "wb");
    if (!wav) { printf("ERROR: cannot write %s\n", out); return 3; }
    wav_header(wav, 0);                 /* placeholder, fixed below */

    espeak_SetSynthCallback(on_samples);
    espeak_Synth(text, strlen(text) + 1, 0, POS_CHARACTER, 0,
                 espeakCHARS_AUTO, NULL, NULL);
    espeak_Synchronize();

    fseek(wav, 0L, SEEK_SET);
    wav_header(wav, nbytes);            /* real sizes */
    fclose(wav);
    espeak_Terminate();

    printf("done: %ld samples (%ld.%02ld s) written to %s\n",
           nbytes / 2, nbytes / 2 / rate, (nbytes / 2 % rate) * 100 / rate, out);
    return 0;
}
