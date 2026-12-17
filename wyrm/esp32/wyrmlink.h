/* WYRMLINK.H - the little wire between FLAMEMOTE's two ESP32s (chip 1 -> chip 2 speech)
 * SilverClaw Gaming - WYRMSPEAK (fork of eSpeak NG, GPLv3) - wyrm-esp32 branch
 *
 * Chip 1 (screen, knob, flame, Bluetooth) asks; chip 2 (sound) speaks.
 * Portable C - no ESP-IDF in here, so the same file runs in the host test.
 *
 * Frame:  A5 | TYPE | LEN lo | LEN hi | PAYLOAD (LEN bytes) | CHK
 *         CHK = XOR of TYPE, both LEN bytes and every payload byte.
 *
 * chip 1 -> chip 2                         chip 2 -> chip 1
 *   01 SAY    id(2) + UTF-8 text             81 DONE    id(2)   whole line spoken
 *   02 HUSH   (no payload) - stop now        82 HUSHED  id(2)   cut short (hush / new SAY)
 *   03 SET    what(1) + value(2, signed)     83 ERROR   id(2)
 *             what: 1 rate 2 pitch 3 volume  84 READY   rate(2) engine up (22050)
 *   04 VOICE  name (text)
 * A book is read one page per SAY; when DONE comes back, chip 1 turns the page and sends the next.
 */
#ifndef WYRMLINK_H
#define WYRMLINK_H
#include <stdint.h>
#include <stddef.h>

#define WL_SYNC     0xA5
#define WL_SAY      0x01
#define WL_HUSH     0x02
#define WL_SET      0x03
#define WL_VOICE    0x04
#define WL_DONE     0x81
#define WL_HUSHED   0x82
#define WL_ERROR    0x83
#define WL_READY    0x84
#define WL_SET_RATE 1
#define WL_SET_PITCH 2
#define WL_SET_VOLUME 3

#define WL_MAX_PAYLOAD 2048        /* one page of a book fits easily */

typedef struct {
    uint8_t type;
    uint16_t len;
    uint8_t payload[WL_MAX_PAYLOAD + 1];   /* +1 so text payloads can be NUL-ended */
} wl_frame;

typedef struct {
    int state;
    uint8_t chk;
    uint16_t got;
    wl_frame f;
} wl_parser;

void wl_parser_init(wl_parser *p);
/* Feed one byte. Returns 1 when a whole, good frame is in p->f (text payloads are NUL-ended),
 * 0 while still reading, -1 if a frame was bad (dropped; the parser re-syncs on the next A5). */
int  wl_feed(wl_parser *p, uint8_t byte);

/* Build a frame into out (needs len + 5 bytes). Returns the frame size. */
size_t wl_build(uint8_t *out, uint8_t type, const void *payload, uint16_t len);
size_t wl_build_id(uint8_t *out, uint8_t type, uint16_t id);   /* DONE / HUSHED / ERROR / READY */
#endif
