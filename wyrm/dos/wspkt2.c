/* WSPKT2.C - WYRMSPEAK step 2 test: the "stop talking now" hook
 * SilverClaw Gaming - WYRMSPEAK (fork of eSpeak NG, GPLv3)
 *
 * Usage: WSPKT2 [datadir]
 * Checks:
 *  1  a full line speaks (writes LINE1.WAV)
 *  2  hush half a second into a long line stops it at once
 *     (like a hero pressing a key) and no samples arrive after
 *  3  the next line after a hush is clean: same length and shape as
 *     line 1, nothing left over from the hushed line (AFTER.WAV)
 *  4  the sink itself can say stop (BYTE's SB layer can cut a line)
 *  5  rate change works (faster = fewer samples)
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "wyrmspk.h"

#define MAXS (22050L * 20)
static short buf[2][MAXS];
static long  got[2];
static int   which;
static long  hush_at, after_hush, stop_at;
static int   hushed_yet;

static int sink(const short *s, int n, void *ctx)
{
    long i;
    (void)ctx;
    if (hushed_yet) after_hush += n;
    for (i = 0; i < n && got[which] < MAXS; i++) buf[which][got[which]++] = s[i];
    if (hush_at && !hushed_yet && got[which] >= hush_at) { wspk_hush(); hushed_yet = 1; }
    if (stop_at && got[which] >= stop_at) return 1;
    return 0;
}

static void reset(int w) { which = w; got[w] = 0; hush_at = after_hush = stop_at = 0; hushed_yet = 0; }

static void put16(FILE *f, int v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }
static void put32(FILE *f, long v) { put16(f, (int)(v & 0xFFFF)); put16(f, (int)((v >> 16) & 0xFFFF)); }
static void save(const char *name, short *s, long n)
{
    long i; FILE *f = fopen(name, "wb");
    if (!f) return;
    fwrite("RIFF", 1, 4, f); put32(f, 36 + n * 2); fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16); put16(f, 1); put16(f, 1); put32(f, 22050); put32(f, 44100L);
    put16(f, 2); put16(f, 16); fwrite("data", 1, 4, f); put32(f, n * 2);
    for (i = 0; i < n; i++) put16(f, s[i]);
    fclose(f);
}

/* loudness shape match (10 ms frames), 1.0 = same. eSpeak lines drift a
 * sample or two each time even with no hush, so we compare the shape,
 * not exact samples. */
static double shape_match(const short *a, long na, const short *b, long nb)
{
    static double ea[2000], eb[2000];
    long m = (na < nb ? na : nb) / 220, f, i;
    double ma = 0, mb = 0, sab = 0, saa = 0, sbb = 0;
    if (m > 2000) m = 2000;
    for (f = 0; f < m; f++) {
        double x = 0, y = 0;
        for (i = 0; i < 220; i++) {
            x += (double)a[f * 220 + i] * a[f * 220 + i];
            y += (double)b[f * 220 + i] * b[f * 220 + i];
        }
        ea[f] = sqrt(x / 220); eb[f] = sqrt(y / 220); ma += ea[f]; mb += eb[f];
    }
    ma /= m; mb /= m;
    for (f = 0; f < m; f++) {
        sab += (ea[f] - ma) * (eb[f] - mb);
        saa += (ea[f] - ma) * (ea[f] - ma); sbb += (eb[f] - mb) * (eb[f] - mb);
    }
    return sab / sqrt(saa * sbb);
}

static int fails;
static void check(int ok, const char *what)
{
    printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) fails++;
}

int main(int argc, char **argv)
{
    const char *data = argc > 1 ? argv[1] : "DATA";
    const char *line1 = "Your turn, hero. The wheel lands on RAM.";
    const char *line2 = "Becca plays the Ember card into the second lane. "
                        "The Black Dragon wakes, and every clan feels the heat of the flame.";
    long full1, n;
    int r;

    printf("WYRMSPEAK step 2 test - the stop talking now hook\n");
    if (wspk_init(data) != 22050) { printf("FAIL engine did not start\n"); return 1; }

    reset(0); r = wspk_speak(line1, sink, NULL); full1 = got[0];
    save("LINE1.WAV", buf[0], got[0]);
    printf("      line 1: %ld samples (%ld ms)\n", full1, full1 * 1000 / 22050);
    check(r == WSPK_DONE && full1 > 22050, "1 full line spoken");

    reset(1); hush_at = 11025;            /* key pressed 0.5 s in */
    r = wspk_speak(line2, sink, NULL);
    printf("      hushed at %ld ms, samples after hush: %ld\n", got[1] * 1000 / 22050, after_hush);
    check(r == WSPK_HUSHED && after_hush == 0 && got[1] < 22050, "2 hush stops the line at once");

    reset(1); r = wspk_speak(line1, sink, NULL);
    save("AFTER.WAV", buf[1], got[1]);
    {
        double sm = shape_match(buf[0], full1, buf[1], got[1]);
        double head = shape_match(buf[0], 2200, buf[1], 2200);   /* first 100 ms */
        printf("      after hush: %ld samples, shape match %.4f, first 100 ms %.4f\n", got[1], sm, head);
        check(r == WSPK_DONE && labs(got[1] - full1) < full1 / 200 && sm > 0.99 && head > 0.98,
              "3 next line after hush is clean (same length + shape, no leftover)");
    }

    reset(1); stop_at = 22050;            /* SB layer says stop at 1 s */
    r = wspk_speak(line2, sink, NULL);
    check(r == WSPK_HUSHED && got[1] < 22050 + 2000, "4 the sink can stop a line");

    wspk_set_rate(260);
    reset(1); r = wspk_speak(line1, sink, NULL); n = got[1];
    printf("      line 1 at 260 wpm: %ld ms\n", n * 1000 / 22050);
    check(r == WSPK_DONE && n < full1 * 85 / 100, "5 faster rate = shorter line");
    wspk_set_rate(175);

    wspk_shutdown();
    printf(fails ? "\n%d CHECK(S) FAILED\n" : "\nALL 5 CHECKS PASSED\n", fails);
    return fails;
}
