/* LINK_UART.C - the bench wire: UART2 at 921600 (TX 33 -> chip 1, RX 32 <- chip 1). Build with -DLINK_USE_SPI=0. */
#include "link.h"
#if !LINK_USE_SPI
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"

#define LINK_UART   UART_NUM_2
#define PIN_TX      33
#define PIN_RX      32
#define LINK_BAUD   921600

static link_rx_fn on_rx;

void link_send(const uint8_t *b, size_t n, void *ctx) { (void)ctx; uart_write_bytes(LINK_UART, b, n); }

static void link_task(void *arg)
{
    (void)arg;
    uint8_t buf[256];
    for (;;) {
        int n = uart_read_bytes(LINK_UART, buf, sizeof buf, pdMS_TO_TICKS(20));
        if (n > 0 && on_rx) on_rx(buf, (size_t)n);
    }
}

void link_start(link_rx_fn rx)
{
    on_rx = rx;
    uart_config_t uc = { .baud_rate = LINK_BAUD, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE,
                         .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, .source_clk = UART_SCLK_DEFAULT };
    uart_driver_install(LINK_UART, 8192, 8192, 0, NULL, 0);
    uart_param_config(LINK_UART, &uc);
    uart_set_pin(LINK_UART, PIN_TX, PIN_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    xTaskCreatePinnedToCore(link_task, "wlink", 4 * 1024, NULL, 6, NULL, 0);
}
#endif
