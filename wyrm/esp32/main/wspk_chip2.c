/* WSPK_CHIP2.C - WYRMSPEAK on FLAMEMOTE chip 2 (the sound ESP32).  ESP-IDF 5.x.
 * SilverClaw Gaming - WYRMSPEAK (fork of eSpeak NG, GPLv3) - wyrm-esp32 branch.  build bro, Dec 16 2026.
 *
 *   chip 1 --SPI (WYRMLINK frames, link_spi.c)--> on_link_bytes --queue--> speech task --> wspk_speak() --> I2S --> 2 x MAX98357A
 *                                          |  HUSH / new SAY: wspk_hush() at once (stops within ~60 ms)
 *   replies (READY / DONE / HUSHED / ERROR) go back to chip 1 on the same link.
 *   Bench option: build with -DLINK_USE_SPI=0 to use the UART wire instead (link_uart.c).
 *
 * The voice data lives in the read-only "wspkdata" FAT partition (made from ../data by the build).
 * Mono 22050 Hz from the engine is copied to both channels; each MAX98357A picks its side with its
 * SD_MODE resistor. The amps are switched off through AMP_EN when nothing has been said for 2 s.
 * PINS ARE BENCH NUMBERS - confirm on the real board (avoid GPIO 16/17: the WROVER's PSRAM uses them).
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include "esp_vfs_fat.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "wyrmspk.h"
#include "wyrmlink.h"
#include "wspksvc.h"
#include "link.h"

#define PIN_I2S_BCLK   27
#define PIN_I2S_WS     25
#define PIN_I2S_DOUT   22
#define PIN_AMP_EN     21          /* to both amps' SD_MODE through their channel-pick resistors */
#define AMP_IDLE_MS    2000
#define BENCH_HELLO    1           /* 1 = say a test line at power-on, so chip 2 can be heard with no chip 1 yet */

static const char *TAG = "wyrmspeak";
static i2s_chan_handle_t tx;
static QueueHandle_t q;            /* wl_frame* (in PSRAM) for SAY / SET / VOICE */
static volatile TickType_t last_sound;

/* the engine's sink: mono -> stereo -> I2S. i2s_channel_write blocks, which paces the engine at real time. */
static int i2s_sink(const short *s, int count, void *ctx)
{
    (void)ctx;
    static int16_t st[2 * 1400];   /* 60 ms at 22050 Hz = 1323 samples */
    int n = count > 1400 ? 1400 : count;
    for (int i = 0; i < n; i++) st[2 * i] = st[2 * i + 1] = s[i];
    if (!gpio_get_level(PIN_AMP_EN)) gpio_set_level(PIN_AMP_EN, 1);
    size_t wrote;
    i2s_channel_write(tx, st, (size_t)n * 4, &wrote, portMAX_DELAY);
    last_sound = xTaskGetTickCount();
    return 0;                      /* wspk_hush() is checked inside the engine glue */
}

static void speech_task(void *arg)
{
    (void)arg;
    wl_frame *f;
    for (;;) {
        if (xQueueReceive(q, &f, pdMS_TO_TICKS(250)) == pdTRUE) {
            svc_do(f, i2s_sink, NULL, link_send, NULL);
            heap_caps_free(f);
        } else if (gpio_get_level(PIN_AMP_EN) && xTaskGetTickCount() - last_sound > pdMS_TO_TICKS(AMP_IDLE_MS)) {
            gpio_set_level(PIN_AMP_EN, 0);   /* quiet: amps off (saves battery, no hiss) */
        }
    }
}

/* bytes from chip 1, in order, whatever the wire (runs in the link task) */
static void on_link_bytes(const uint8_t *buf, size_t n)
{
    static wl_parser p;
    static int ready;
    if (!ready) { wl_parser_init(&p); ready = 1; }
    for (size_t i = 0; i < n; i++) {
        if (wl_feed(&p, buf[i]) != 1) continue;
        if (p.f.type == WL_HUSH || p.f.type == WL_SAY) wspk_hush();    /* stop now; a new SAY replaces the old line */
        if (p.f.type == WL_HUSH) { i2s_channel_disable(tx); i2s_channel_enable(tx); continue; }  /* drop queued sound */
        wl_frame *c = heap_caps_malloc(sizeof(wl_frame), MALLOC_CAP_SPIRAM);
        if (!c) continue;
        memcpy(c, &p.f, sizeof(wl_frame));
        if (p.f.type == WL_SAY) {                                       /* barge-in: only the newest line */
            wl_frame *old;
            while (xQueueReceive(q, &old, 0) == pdTRUE) heap_caps_free(old);
        }
        xQueueSend(q, &c, 0);
    }
}

void app_main(void)
{
    gpio_reset_pin(PIN_AMP_EN); gpio_set_direction(PIN_AMP_EN, GPIO_MODE_OUTPUT); gpio_set_level(PIN_AMP_EN, 0);


    i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    i2s_new_channel(&cc, &tx, NULL);
    i2s_std_config_t sc = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(22050),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = { .mclk = I2S_GPIO_UNUSED, .bclk = PIN_I2S_BCLK, .ws = PIN_I2S_WS, .dout = PIN_I2S_DOUT, .din = I2S_GPIO_UNUSED },
    };
    i2s_channel_init_std_mode(tx, &sc);
    i2s_channel_enable(tx);

    esp_vfs_fat_mount_config_t mc = { .max_files = 6, .format_if_mount_failed = false };
    if (esp_vfs_fat_spiflash_mount_ro("/wspk", "wspkdata", &mc) != ESP_OK) { ESP_LOGE(TAG, "no voice data partition"); return; }

    q = xQueueCreate(4, sizeof(wl_frame *));
    link_start(on_link_bytes);                       /* the wire to chip 1 (SPI unless built for UART) */

    size_t before = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    int rate = wspk_init("/wspk");
    ESP_LOGI(TAG, "engine %s, rate %d, PSRAM used %u bytes", rate ? "up" : "FAILED", rate,
             (unsigned)(before - heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
    uint8_t b[8]; size_t n = wl_build_id(b, rate ? WL_READY : WL_ERROR, (uint16_t)rate);
    link_send(b, n, NULL);
    if (!rate) return;
    xTaskCreatePinnedToCore(speech_task, "wspk", 32 * 1024, NULL, 5, NULL, 1);   /* the engine likes a big stack */
#if BENCH_HELLO
    static const char hello[] = "WYRMSPEAK on FLAMEMOTE chip two is ready. The WYRM486M says hello, hero.";
    wl_frame *h = heap_caps_calloc(1, sizeof(wl_frame), MALLOC_CAP_SPIRAM);   /* straight into the queue, */
    if (h) {                                                                 /* as if chip 1 had sent SAY id 1 */
        h->type = WL_SAY; h->len = (uint16_t)(sizeof hello + 1);
        h->payload[0] = 1; memcpy(h->payload + 2, hello, sizeof hello);
        xQueueSend(q, &h, 0);
    }
#endif
}
