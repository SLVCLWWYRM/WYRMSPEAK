/* LINK_SPI_MASTER.C - chip 1's end of the FLAMEMOTE link: chip 1 is the SPI boss (ESP-IDF 5.x).
 * REFERENCE for the chip 1 firmware (screen / knob / flame / Bluetooth) - not built in this project.
 * build bro, Dec 16 2026.  Pairs with main/link_spi.c on chip 2.
 *
 * How a batch happens:
 *   1. chip 1 has frames to send, or chip 2 raises HAVE ("come get it")
 *   2. chip 1 waits for READY (chip 2 has a batch set up)
 *   3. chip 1 clocks 4 KB both ways at 10 MHz (~3.3 ms); both sides feed what they got to wl_feed()
 * Chip 1's pins are NOT picked yet - set them when the chip 1 pin map is done.
 * Avoid 16/17 (PSRAM), 12 (flash strap), 0/2 (boot), and the panel pins 26/13/33. The LCD has its own SPI host.
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_attr.h"
#include "wlpipe.h"
#include "wyrmlink.h"

#ifndef C1_PIN_SCLK
#error "Pick chip 1's link pins: C1_PIN_SCLK, C1_PIN_MOSI, C1_PIN_MISO, C1_PIN_CS, C1_PIN_READY, C1_PIN_HAVE"
#endif
#define LINK_HZ   (10 * 1000 * 1000)
#define LINK_HOST SPI2_HOST                    /* the LCD uses SPI3 */
#define RING_SIZE (16 * 1024)

typedef void (*c1_rx_fn)(const uint8_t *b, size_t n);
static spi_device_handle_t dev;
static wlp_ring ring;
static SemaphoreHandle_t mu, poke;
static c1_rx_fn on_rx;

static void IRAM_ATTR line_isr(void *arg) { (void)arg; BaseType_t w = pdFALSE; xSemaphoreGiveFromISR(poke, &w); if (w) portYIELD_FROM_ISR(); }

/* queue one whole frame for chip 2 (returns 0 if the ring is full - try again) */
int c1_link_send(const uint8_t *b, size_t n)
{
    xSemaphoreTake(mu, portMAX_DELAY);
    int ok = wlp_put(&ring, b, n);
    xSemaphoreGive(mu);
    if (ok) xSemaphoreGive(poke);
    return ok;
}

static void link_task(void *arg)
{
    (void)arg;
    uint8_t *tx = heap_caps_malloc(WLP_BATCH, MALLOC_CAP_DMA);
    uint8_t *rx = heap_caps_malloc(WLP_BATCH, MALLOC_CAP_DMA);
    for (;;) {
        xSemaphoreTake(mu, portMAX_DELAY);
        int mine = wlp_used(&ring) > 0;
        xSemaphoreGive(mu);
        if (!mine && !gpio_get_level(C1_PIN_HAVE)) { xSemaphoreTake(poke, pdMS_TO_TICKS(100)); continue; }
        while (!gpio_get_level(C1_PIN_READY)) xSemaphoreTake(poke, pdMS_TO_TICKS(2));   /* chip 2 setting up */

        xSemaphoreTake(mu, portMAX_DELAY);
        wlp_fill(&ring, tx, WLP_BATCH);
        xSemaphoreGive(mu);
        spi_transaction_t t = { .length = WLP_BATCH * 8, .tx_buffer = tx, .rx_buffer = rx };
        spi_device_transmit(dev, &t);
        if (on_rx) on_rx(rx, WLP_BATCH);
    }
}

void c1_link_start(c1_rx_fn rx)
{
    on_rx = rx;
    mu = xSemaphoreCreateMutex();
    poke = xSemaphoreCreateBinary();
    wlp_init(&ring, heap_caps_malloc(RING_SIZE, MALLOC_CAP_DEFAULT), RING_SIZE);

    gpio_config_t ic = { .pin_bit_mask = (1ULL << C1_PIN_READY) | (1ULL << C1_PIN_HAVE), .mode = GPIO_MODE_INPUT,
                         .pull_down_en = GPIO_PULLDOWN_ENABLE, .intr_type = GPIO_INTR_POSEDGE };
    gpio_config(&ic);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(C1_PIN_READY, line_isr, NULL);
    gpio_isr_handler_add(C1_PIN_HAVE, line_isr, NULL);

    spi_bus_config_t bus = { .mosi_io_num = C1_PIN_MOSI, .miso_io_num = C1_PIN_MISO, .sclk_io_num = C1_PIN_SCLK,
                             .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = WLP_BATCH };
    spi_device_interface_config_t dc = { .clock_speed_hz = LINK_HZ, .mode = 0, .spics_io_num = C1_PIN_CS,
                                         .queue_size = 1, .cs_ena_pretrans = 2, .cs_ena_posttrans = 2 };
    spi_bus_initialize(LINK_HOST, &bus, SPI_DMA_CH_AUTO);
    spi_bus_add_device(LINK_HOST, &dc, &dev);
    xTaskCreatePinnedToCore(link_task, "c1link", 4 * 1024, NULL, 7, NULL, 0);
}
