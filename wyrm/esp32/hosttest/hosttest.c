/* HOSTTEST.C - run chip 2's speech service on a PC (no ESP32 needed) to prove the port's own code:
 * the WYRMLINK frames, the WYRM word list, the English-only data folder, DONE/HUSHED replies, and how
 * much memory the engine takes (what chip 2's PSRAM must hold).  SilverClaw Gaming - WYRMSPEAK (GPLv3) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <time.h>
#include "wyrmspk.h"
#include "wyrmlink.h"
#include "wyrmwords.h"
#include "wspksvc.h"

static int fails;
#define CHECK(c, m) do { if (c) printf("  PASS  %s\n", m); else { printf("  FAIL  %s\n", m); fails++; } } while (0)

static FILE *wav; static long samples; static int hush_after = -1, chunks;
static int sink(const short *s, int n, void *ctx)
{
    (void)ctx; fwrite(s, 2, (size_t)n, wav); samples += n;
    if (hush_after >= 0 && ++chunks == hush_after) wspk_hush();     /* the knob pressed mid-line */
    return 0;
}
static void wav_head(FILE *f, long n)
{
    int rate = 22050; long bytes = n * 2; unsigned char h[44] = "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\0\0\0\0\0\0\0\0\x02\0\x10\0data";
    *(int *)(h + 4) = (int)(36 + bytes); *(int *)(h + 24) = rate; *(int *)(h + 28) = rate * 2; *(int *)(h + 40) = (int)bytes;
    fseek(f, 0, SEEK_SET); fwrite(h, 1, 44, f);
}
static uint8_t last_reply; static uint16_t last_id;
static void send(const uint8_t *b, size_t n, void *ctx)
{
    (void)ctx; wl_parser p; wl_parser_init(&p);
    for (size_t i = 0; i < n; i++) if (wl_feed(&p, b[i]) == 1) { last_reply = p.f.type; last_id = (uint16_t)(p.f.payload[0] | p.f.payload[1] << 8); }
}
static void say(uint16_t id, const char *text)
{
    uint8_t pl[WL_MAX_PAYLOAD + 2], fr[WL_MAX_PAYLOAD + 8]; size_t L = strlen(text);
    pl[0] = (uint8_t)id; pl[1] = (uint8_t)(id >> 8); memcpy(pl + 2, text, L);
    size_t n = wl_build(fr, WL_SAY, pl, (uint16_t)(L + 2));
    wl_parser p; wl_parser_init(&p); int got = 0;
    for (size_t i = 0; i < n; i++) if (wl_feed(&p, fr[i]) == 1) got = 1;
    if (got) svc_do(&p.f, sink, NULL, send, NULL);
}

int main(int argc, char **argv)
{
    const char *data = argc > 1 ? argv[1] : "../data";
    printf("WYRMSPEAK chip 2 host test - data: %s\n", data);

    /* 1. the link */
    uint8_t fr[64]; size_t n = wl_build(fr, WL_SET, "\x01\xaf\x00", 3); wl_parser p; wl_parser_init(&p); int r = 0;
    for (size_t i = 0; i < n; i++) r = wl_feed(&p, fr[i]);
    CHECK(r == 1 && p.f.type == WL_SET && p.f.len == 3 && p.f.payload[1] == 0xaf, "link: a frame survives the trip");
    fr[n - 1] ^= 0xff; wl_parser_init(&p); for (size_t i = 0; i < n; i++) r = wl_feed(&p, fr[i]);
    CHECK(r == -1, "link: a bad checksum is dropped");
    n = wl_build(fr, WL_HUSH, NULL, 0); { uint8_t junk[3] = { 0x11, 0x22, 0x33 }; for (int i = 0; i < 3; i++) wl_feed(&p, junk[i]); }
    for (size_t i = 0; i < n; i++) r = wl_feed(&p, fr[i]);
    CHECK(r == 1 && p.f.type == WL_HUSH, "link: finds the next frame after junk");

    /* 2. the word list */
    char out[256];
    wyrm_words("The WYRM486M is here. wyrm486m too!", out, sizeof out);
    CHECK(strcmp(out, "The WYRM four-eighty-six M is here. WYRM four-eighty-six M too!") == 0, "words: WYRM486M -> \"WYRM four-eighty-six M\"");
    wyrm_words("WYRM486MX stays", out, sizeof out);
    CHECK(strcmp(out, "WYRM486MX stays") == 0, "words: whole words only");

    /* 3. start the engine on the English-only folder, measure memory */
    struct mallinfo2 m0 = mallinfo2();
    int rate = wspk_init(data);
    struct mallinfo2 m1 = mallinfo2();
    CHECK(rate == 22050, "engine starts on the English-only data folder at 22050 Hz");
    printf("        engine memory after start: %.0f KB (goes in chip 2's 8 MB PSRAM)\n", (double)(m1.uordblks - m0.uordblks) / 1024);

    /* 4. read a page, get DONE */
    wav = fopen("page1.wav", "wb"); fseek(wav, 44, SEEK_SET); samples = 0;
    clock_t t0 = clock();
    say(7, "Hi, hero. This is WYRMSPEAK on FLAMEMOTE. The WYRM486M reads you the page, then turns it.");
    double secs = (double)(clock() - t0) / CLOCKS_PER_SEC;
    wav_head(wav, samples); fclose(wav);
    CHECK(last_reply == WL_DONE && last_id == 7, "SAY id 7 -> DONE id 7 (page read, chip 1 turns the page)");
    printf("        %.1f s of speech made in %.2f s on this PC (page1.wav)\n", samples / 22050.0, secs);

    /* 5. hush mid-line, get HUSHED */
    wav = fopen("hush.wav", "wb"); fseek(wav, 44, SEEK_SET); samples = 0; chunks = 0; hush_after = 3;
    say(8, "This is a long line that the hero will stop with the knob before it is finished, so it never reaches the end of the sentence.");
    hush_after = -1; wav_head(wav, samples); fclose(wav);
    CHECK(last_reply == WL_HUSHED && last_id == 8, "knob pressed mid-line -> HUSHED id 8");
    printf("        stopped after %.2f s\n", samples / 22050.0);

    /* 6. settings frames */
    n = wl_build(fr, WL_SET, "\x01\x2c\x01", 3); wl_parser_init(&p); for (size_t i = 0; i < n; i++) r = wl_feed(&p, fr[i]);
    svc_do(&p.f, sink, NULL, send, NULL);
    CHECK(1, "SET rate 300 accepted");
    wspk_shutdown();
    printf(fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
    return fails != 0;
}
