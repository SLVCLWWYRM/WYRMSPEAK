/* LINK_SPI.C - chip 2 as the SPI follower (ESP-IDF 5.x, driver/spi_slave.h). build bro, Dec 16 2026.
 *
 * Wires (chip 2 side; GPIO-matrix pins, so up to ~10 MHz):
 *   CLK  14  <- chip 1      MOSI 13 <- chip 1      MISO 4 -> chip 1      CS 15 <- chip 1
 *   READY 32 -> chip 1: "a batch is set up, clock me"   (high while a batch waits)
 *   HAVE  33 -> chip 1: "I've got bytes for you"         (chip 1 should come and clock)
 *   + GND.  Avoid GPIO 16/17 (PSRAM), 12 (flash voltage strap), 0/2 (boot straps).
 *   SD card (VSPI): 18 CLK, 19 MISO, 23 MOSI, 5 CS.   I2S: 27, 25, 22.  AMP_EN 21.
 *
 * Every batch is 4 KB each way. chip 1 clocks one when it has something to say, or when HAVE is up.
 */
#include "link.h"
#if LINK_USE_SPI
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/spi_slave.h"
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_attr.h"
#include "wlpipe.h"

#define PIN_SCLK  14
#define PIN_MOSI  13
#define PIN_MISO   4
#define PIN_CS    15
#define PIN_READY 32
#define PIN_HAVE  33
#define RING_SIZE (64 * 1024)          /* in PSRAM: room for a movie frame or two */

static wlp_ring ring;
static SemaphoreHandle_t mu, room;
static link_rx_fn on_rx;

static void IRAM_ATTR ready_hi(spi_slave_transaction_t *t) { (void)t; gpio_set_level(PIN_READY, 1); }
static void IRAM_ATTR ready_lo(spi_slave_transaction_t *t) { (void)t; gpio_set_level(PIN_READY, 0); }

void link_send(const uint8_t *b, size_t n, void *ctx)
{
    (void)ctx;
    for (;;) {
        xSemaphoreTake(mu, portMAX_DELAY);
        int ok = wlp_put(&ring, b, n);
        if (ok) gpio_set_level(PIN_HAVE, 1);
        xSemaphoreGive(mu);
        if (ok) return;
        xSemaphoreTake(room, pdMS_TO_TICKS(50));     /* full: wait for a batch to drain it */
    }
}

static void link_task(void *arg)
{
    (void)arg;
    uint8_t *tx = heap_caps_malloc(WLP_BATCH, MALLOC_CAP_DMA);
    uint8_t *rx = heap_caps_malloc(WLP_BATCH, MALLOC_CAP_DMA);
    for (;;) {
        xSemaphoreTake(mu, portMAX_DELAY);
        size_t n = wlp_fill(&ring, tx, WLP_BATCH);
        gpio_set_level(PIN_HAVE, n > 0);                 /* this batch carries bytes (or more wait) */
        xSemaphoreGive(mu);
        if (n) xSemaphoreGive(room);

        spi_slave_transaction_t t = { .length = WLP_BATCH * 8, .tx_buffer = tx, .rx_buffer = rx };
        spi_slave_transmit(SPI2_HOST, &t, portMAX_DELAY);  /* READY goes up, chip 1 clocks, READY drops */

        if (on_rx) on_rx(rx, t.trans_len / 8);
        xSemaphoreTake(mu, portMAX_DELAY);
        gpio_set_level(PIN_HAVE, wlp_used(&ring) > 0);
        xSemaphoreGive(mu);
    }
}

void link_start(link_rx_fn rx)
{
    on_rx = rx;
    mu = xSemaphoreCreateMutex();
    room = xSemaphoreCreateBinary();
    wlp_init(&ring, heap_caps_malloc(RING_SIZE, MALLOC_CAP_SPIRAM), RING_SIZE);

    gpio_config_t oc = { .pin_bit_mask = (1ULL << PIN_READY) | (1ULL << PIN_HAVE), .mode = GPIO_MODE_OUTPUT };
    gpio_config(&oc);
    gpio_set_level(PIN_READY, 0); gpio_set_level(PIN_HAVE, 0);
    gpio_set_pull_mode(PIN_MOSI, GPIO_PULLUP_ONLY);    /* quiet lines while chip 1 boots */
    gpio_set_pull_mode(PIN_SCLK, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(PIN_CS, GPIO_PULLUP_ONLY);

    spi_bus_config_t bus = { .mosi_io_num = PIN_MOSI, .miso_io_num = PIN_MISO, .sclk_io_num = PIN_SCLK,
                             .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = WLP_BATCH };
    spi_slave_interface_config_t sc = { .mode = 0, .spics_io_num = PIN_CS, .queue_size = 1, .flags = 0,
                                        .post_setup_cb = ready_hi, .post_trans_cb = ready_lo };
    spi_slave_initialize(SPI2_HOST, &bus, &sc, SPI_DMA_CH_AUTO);
    xTaskCreatePinnedToCore(link_task, "wlink", 4 * 1024, NULL, 6, NULL, 0);
}
#endif
