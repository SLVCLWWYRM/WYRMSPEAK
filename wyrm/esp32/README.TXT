WYRMSPEAK FOR ESP32  -  FLAMEMOTE chip 2 (read-aloud for books, alerts and menus, no PC needed)
SilverClaw Gaming - Neil, Buffalo, NY.  WYRMSPEAK is our fork of eSpeak NG (GPLv3, same as upstream).

BRANCH
  Make a branch "wyrm-esp32" off "wyrm-dos" in the same WYRMSPEAK repo (no new fork).
  It reuses wyrm/dos/wyrmspk.c/.h (the small speak API) and the engine patches already on wyrm-dos.
  Apply from home:  git checkout wyrm-dos && git checkout -b wyrm-esp32 && git apply WYRMSPEAK_wyrm-esp32.patch

WHAT'S HERE
  wyrmlink.c/.h     the messages between chip 1 and chip 2: A5 TYPE LENlo LENhi PAYLOAD CHK(xor)
                      chip1->2: 01 SAY(id,text) 02 HUSH 03 SET(what,val: 1 rate 2 pitch 3 volume) 04 VOICE(name)
                      chip2->1: 81 DONE(id) 82 HUSHED(id) 83 ERROR 84 READY
  wyrmwords.c/.h    the WYRM word list (WYRM486M -> "WYRM four-eighty-six M"), whole words only
  wlpipe.c/.h       turns frames into a byte pipe for the wire: 4 KB SPI batches padded with 00
  main/link_spi.c   chip 2's end of the SPI link (chip 1 is the SPI boss) - the real build
  main/link_uart.c  bench-only UART wire (build with -DLINK_USE_SPI=0)
  chip1_ref/link_spi_master.c   chip 1's end of the link, for the chip 1 firmware (its pins not picked yet)
  wspksvc.c/.h      runs one frame: SAY -> word list -> speak -> DONE / HUSHED / ERROR
  main/wspk_chip2.c the ESP-IDF 5 app: UART2 link in, I2S out to both MAX98357A amps, amps sleep after 2 s
  components/wyrmspeak/   builds the engine as an IDF component (config.h: no async, no pcaudio)
  partitions.csv    16 MB: app 3 MB, wspkdata 1.5 MB (speech data), music 9 MB (FAT)
  mkdata.sh         copies the English-only data into data/ (1.3 MB) - run before building
  hosttest/         runs the same service code on a Linux PC - proves the link, word list, data and replies

TONIGHT WITH ONE ESP32 (no chip 1 yet)
  Just flash it: BENCH_HELLO (in main/wspk_chip2.c) makes chip 2 say a test line at power-on,
  "WYRMSPEAK on FLAMEMOTE chip two is ready. The WYRM486M says hello, hero."
  You hear it through the amps; the log shows the PSRAM used. No chip 1 or link needed for that.
  Set BENCH_HELLO to 0 for the real build.
  To feed it lines by hand over a USB-serial adapter instead: in main/link.h change
  LINK_USE_SPI to 0 (UART on 32/33).  To test the SPI link: a second ESP32 runs chip1_ref as the boss.

BUILD (at home, ESP-IDF 5.3 or newer - 6.x is fine; EIM installs 6.1.1 by default)
  ./mkdata.sh
  idf.py set-target esp32 && idf.py build && idf.py -p COMx flash monitor
  FLAMEMOTE powered OFF before flashing an ESP32 over its own USB.
  Expect "READY" on the link and a log line with the PSRAM used.

THE LINK (Dec 16: switched from serial to fast SPI - wire it once)
  chip 1 is the SPI boss, chip 2 answers. 4 KB batches both ways at 10 MHz, about 1 MB/s
  (serial was ~0.09 MB/s). Fast enough for book pages, game loads and WYRMDECK movie frames.
  Same WYRMLINK messages on any wire.

CHIP 2 PINS (bench numbers - confirm on the board)
  Link:  CLK 14 <- chip 1, MOSI 13 <- chip 1, MISO 4 -> chip 1, CS 15 <- chip 1,
         READY 32 -> chip 1 ("batch set up, clock me"), HAVE 33 -> chip 1 ("I've got bytes for you"), + GND
  Sound: I2S BCLK 27, WS 25, DOUT 22, AMP_EN 21 (both amps' SD pins)
  SD card (VSPI): CLK 18, MISO 19, MOSI 23, CS 5
  Avoid: 16/17 (PSRAM on WROVER), 12 (flash-voltage strap), 0 and 2 (boot straps)
  Bench UART instead of SPI (-DLINK_USE_SPI=0): TX 33 -> chip 1, RX 32 <- chip 1, 921600

HOST TEST RESULT (2026-12-16, Linux PC, English-only data)
  pipetest: 3000 frames through 4 KB batches, all whole and in order;
  hosttest: all 10 checks passed; engine memory after start about 914 KB (fits easily in the 8 MB PSRAM);
  hush stopped speech in 0.18 s.  Speed on the ESP32 itself is still to be measured.

NOT DONE YET
  Not compiled for the ESP32 yet - there is no ESP-IDF toolchain on the build machine here.
  First compile at home may need small fixes (warnings are off for the engine sources).
